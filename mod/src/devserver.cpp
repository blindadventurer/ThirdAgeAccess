// The dev server (debug only: runs while access\dev.on exists). 127.0.0.1:27150, never another interface.
// Protocol: one command line in; the reply's lines, then a line with a single "." (tools\tdev.py).
#include "devserver.h"
#include "collnav.h"
#include "common.h"
#include "game.h"
#include "nav.h"
#include "speech.h"

#include <atomic>
#include <condition_variable>
#include <deque>
#include <future>
#include <map>
#include <mutex>
#include <sstream>
#include <thread>

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

namespace acc
{
    namespace
    {
        constexpr int kPort = 27150;
        std::thread *server = nullptr; // never destroyed at process exit (a joinable std::thread would terminate the game)
        std::atomic<bool> stopping{false};
        SOCKET listener = INVALID_SOCKET;

        struct Job
        {
            std::string line;
            std::promise<std::string> reply;
        };
        std::mutex jobsMutex;
        std::deque<Job *> jobs;

        std::string hex32(uint32_t v)
        {
            char b[16];
            std::snprintf(b, sizeof(b), "%08x", v);
            return b;
        }

        uint32_t num(const std::string &s) { return static_cast<uint32_t>(std::stoul(s, nullptr, 0)); }

        uint16_t buttonBits(const std::string &names)
        {
            static const std::map<std::string, uint16_t> bits = {
                {"SELECT", 1u << 0}, {"L3", 1u << 1}, {"R3", 1u << 2}, {"START", 1u << 3}, {"UP", 1u << 4},
                {"RIGHT", 1u << 5}, {"DOWN", 1u << 6}, {"LEFT", 1u << 7}, {"L2", 1u << 8}, {"R2", 1u << 9},
                {"L1", 1u << 10}, {"R1", 1u << 11}, {"TRIANGLE", 1u << 12}, {"CIRCLE", 1u << 13}, {"CROSS", 1u << 14},
                {"SQUARE", 1u << 15}};
            uint16_t out = 0;
            std::stringstream in(names);
            for (std::string n; std::getline(in, n, '+');)
            {
                for (auto &c : n)
                    c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
                const auto it = bits.find(n);
                if (it == bits.end())
                    throw std::runtime_error("unknown button " + n);
                out |= it->second;
            }
            return out;
        }

        // On the game thread.
        std::string run(const std::string &line)
        {
            std::istringstream in(line);
            std::string cmd;
            in >> cmd;
            std::vector<std::string> a;
            for (std::string w; in >> w;)
                a.push_back(w);
            std::ostringstream out;
            if (cmd == "ping")
                out << "pong frame " << gameFrame();
            else if (cmd == "state")
            {
                const Vec3 p = heroPos();
                out << "frame " << gameFrame() << " state " << r32(addr::kGameState) << " party " << r32(addr::kParty + 8)
                    << " hero " << hex32(heroActor()) << " pos " << p.x << " " << p.y << " " << p.z << " pad reads " << padReads << " last buttons "
                    << hex32(lastPad.buttons) << " lx " << int(lastPad.lx) << " ly " << int(lastPad.ly);
            }
            else if (cmd == "r32" && !a.empty())
            {
                const uint32_t at = num(a[0]), n = a.size() > 1 ? num(a[1]) : 1;
                for (uint32_t i = 0; i < n && i < 256; ++i)
                    out << (i % 8 == 0 ? (i ? "\n" : "") + hex32(at + i * 4) + ":" : "") << " " << hex32(r32(at + i * 4));
            }
            else if (cmd == "rf" && !a.empty())
            {
                const uint32_t at = num(a[0]), n = a.size() > 1 ? num(a[1]) : 1;
                for (uint32_t i = 0; i < n && i < 64; ++i)
                    out << rf(at + i * 4) << " ";
            }
            else if (cmd == "str" && !a.empty())
                out << str(num(a[0]));
            else if (cmd == "strings")
            {
                for (const auto &s : recentStrings(a.empty() ? 30 : num(a[0])))
                    out << s << "\n";
            }
            else if (cmd == "log")
            {
                for (const auto &s : recentLog(a.empty() ? 30 : num(a[0])))
                    out << s << "\n";
            }
            else if (cmd == "say")
            {
                const size_t at = line.find(' ');
                speak(at == std::string::npos ? "" : line.substr(at + 1), true);
                out << "ok";
            }
            else if (cmd == "pad" && a.size() >= 2) // pad CROSS 6  /  pad UP+CROSS 10
            {
                holdPad(buttonBits(a[0]), -1, -1, num(a[1]));
                out << "ok";
            }
            else if (cmd == "stick" && a.size() >= 3) // stick LX LY FRAMES (0..255, 128 centre)
            {
                holdPad(0, static_cast<int>(num(a[0])), static_cast<int>(num(a[1])), num(a[2]));
                out << "ok";
            }
            else if (cmd == "call" && !a.empty()) // call ADDR [a0 ..]: queued as the main loop's next call; "callres"
            {
                std::vector<uint32_t> args;
                for (size_t i = 1; i < a.size(); ++i)
                    args.push_back(num(a[i]));
                if (!canRequestCall())
                    out << "this loader has no request_call (restart the game with the new tta.exe)";
                else
                    out << (host->request_call(num(a[0]), args.data(), static_cast<int>(args.size())) ? "queued" : "busy");
            }
            else if (cmd == "callres")
            {
                uint32_t v0 = 0;
                const int s = canRequestCall() ? host->call_state(&v0) : -1;
                out << "state " << s << (s == 3 ? " v0 " + hex32(v0) : "");
            }
            else if (cmd == "key" && !a.empty()) // the mod's key actions: next prev repeat cat_next cat_prev walk tele back
            {
                navKey(a[0]);
                out << "ok";
            }
            else if (cmd == "head" && a.size() >= 2) // head DEGREES FRAMES: walk toward a world heading (atan2(x, z))
            {
                navHead(std::stof(a[0]), num(a[1]));
                out << "ok";
            }
            else if (cmd == "fullmap" && !a.empty()) // fullmap 0|1: plans over the level file's whole collision
            {
                collSetFullMap(a[0] != "0");
                out << (collFullMap() ? "on" : "off");
            }
            else if (cmd == "reach" && a.size() >= 3) // reach X Y Z [X Y Z ..]: 1 / 0 / -1 per place (collReach)
            {
                std::vector<Vec3> pts;
                std::vector<float> above;
                for (size_t k = 0; k + 2 < a.size(); k += 3)
                    pts.push_back({std::stof(a[k]), std::stof(a[k + 1]), std::stof(a[k + 2])}), above.push_back(6.0f);
                for (int8_t r : collReach(heroPos(), pts, above))
                    out << int(r) << " ";
            }
            else if (cmd == "stop") // stop: end the current walk
            {
                navStop();
                out << "ok";
            }
            else if (cmd == "tp" && a.size() >= 3) // tp X Y Z: the game's teleport (main loop call)
                out << (navTeleportTo({std::stof(a[0]), std::stof(a[1]), std::stof(a[2])}) ? "ok" : "refused");
            else if (cmd == "frontier")
                out << navFrontier(a.empty() ? 20 : num(a[0]));
            else if (cmd == "navsave")
            {
                navSave();
                out << "ok";
            }
            else if (cmd == "dumpram" && !a.empty()) // dumpram PATH: the 32 MB of game memory to a file
            {
                FILE *f = std::fopen(a[0].c_str(), "wb");
                if (f)
                {
                    std::fwrite(ram(), 1, 32u << 20, f);
                    std::fclose(f);
                }
                out << (f ? "written" : "cannot write");
            }
            else if (cmd == "plan" && a.size() >= 3) // plan X Y Z: the collision route from the hero, for tests
            {
                std::string why;
                const CollPlan p = collPlan(heroPos(), {std::stof(a[0]), std::stof(a[1]), std::stof(a[2])}, why);
                out << why << " | " << p.route.size() << " waypoints, " << (p.toGoal ? "to goal" : "to edge");
                if (a.size() >= 4) // plan X Y Z pts: the waypoints too
                    for (const Vec3 &w : p.route)
                        out << '\n' << w.x << " " << w.y << " " << w.z;
            }
            else if (cmd == "walls" && !a.empty())
            {
                collSetWallMode(a[0] == "off" ? 1 : a[0] == "down" ? 2 : 0);
                out << "ok";
            }
            else if (cmd == "walktrig" && !a.empty())
                out << navWalkTrigger(a[0]);
            else if (cmd == "boxskip") // boxskip NAME|-: leave one trigger box out of routes (research)
            {
                collSetBoxSkip(a.empty() || a[0] == "-" ? "" : a[0]);
                out << "ok";
            }
            else if (cmd == "linkavoid" && !a.empty())
            {
                collSetLinkAvoid(a[0] != "0");
                out << "ok";
            }
            else if (cmd == "god") // god 0|1: test only, keep the party's health and AP full
            {
                godMode = !a.empty() && a[0] == "1";
                out << (godMode ? "god on" : "god off");
            }
            else if (cmd == "w32" && a.size() >= 2) // w32 ADDR VALUE: test only, write a word into game memory
            {
                const uint32_t addr = static_cast<uint32_t>(std::stoul(a[0], nullptr, 16));
                const uint32_t v = static_cast<uint32_t>(std::stoul(a[1], nullptr, 16));
                guestWrite(addr, &v, 4);
                out << "ok";
            }
            else if (cmd == "calm") // calm 0|1: test only, no random battles
            {
                calmMode = !a.empty() && a[0] == "1";
                out << (calmMode ? "calm on" : "calm off");
            }
            else if (cmd == "kill") // kill 0|1: test only, enemies held at 1 health
            {
                killMode = !a.empty() && a[0] == "1";
                out << (killMode ? "kill on" : "kill off");
            }
            else if (cmd == "triggers")
                out << navZoneTriggers();
            else if (cmd == "scan")
                out << navDump();
            else if (cmd == "mode")
                out << gameMode();
            else if (cmd == "reload")
            {
                host->request_reload();
                out << "reload asked";
            }
            else
                out << "unknown command: ping state mode scan key r32 rf str strings log say pad stick call reload";
            return out.str();
        }

        void serve(SOCKET client)
        {
            std::string buffer;
            char chunk[1024];
            while (!stopping)
            {
                const int n = recv(client, chunk, sizeof(chunk), 0);
                if (n < 0 && WSAGetLastError() == WSAETIMEDOUT)
                    continue; // every 0.3 s: a stop (hot reload) is seen
                if (n <= 0)
                    break;
                buffer.append(chunk, static_cast<size_t>(n));
                size_t nl;
                while ((nl = buffer.find('\n')) != std::string::npos)
                {
                    std::string line = buffer.substr(0, nl);
                    buffer.erase(0, nl + 1);
                    if (!line.empty() && line.back() == '\r')
                        line.pop_back();
                    Job job{line, {}};
                    auto future = job.reply.get_future();
                    {
                        std::lock_guard lock(jobsMutex);
                        jobs.push_back(&job);
                    }
                    std::string reply;
                    if (future.wait_for(std::chrono::seconds(5)) == std::future_status::ready)
                        reply = future.get();
                    else
                    {
                        // The game thread did not take it (game paused, loading): withdraw it if still queued.
                        std::lock_guard lock(jobsMutex);
                        bool queued = false;
                        for (auto it = jobs.begin(); it != jobs.end(); ++it)
                            if (*it == &job)
                            {
                                jobs.erase(it);
                                queued = true;
                                break;
                            }
                        reply = queued ? "timeout: the game thread did not run the command" : future.get();
                    }
                    if (reply.empty() || reply.back() != '\n')
                        reply += '\n';
                    reply += ".\n";
                    send(client, reply.data(), static_cast<int>(reply.size()), 0);
                }
            }
            closesocket(client);
        }

        void loop()
        {
            while (!stopping)
            {
                fd_set set;
                FD_ZERO(&set);
                FD_SET(listener, &set);
                timeval tv{0, 200000};
                if (select(0, &set, nullptr, nullptr, &tv) <= 0)
                    continue;
                SOCKET client = accept(listener, nullptr, nullptr);
                if (client == INVALID_SOCKET)
                    continue;
                DWORD timeout = 300;
                setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char *>(&timeout), sizeof(timeout));
                serve(client); // one client at a time

            }
        }
    }

    void devStart()
    {
        if (GetFileAttributesW((dir() + L"dev.on").c_str()) == INVALID_FILE_ATTRIBUTES)
            return;
        WSADATA wsa;
        WSAStartup(MAKEWORD(2, 2), &wsa);
        listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        sockaddr_in at{};
        at.sin_family = AF_INET;
        // Claude's own test copy runs beside the player's game on another port (THIRDAGE_ACCESS_DEVPORT).
        char portText[16] = {};
        int port = kPort;
        if (GetEnvironmentVariableA("THIRDAGE_ACCESS_DEVPORT", portText, sizeof(portText)) > 0)
            port = std::atoi(portText);
        at.sin_port = htons(static_cast<u_short>(port));
        at.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        BOOL yes = TRUE;
        setsockopt(listener, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<const char *>(&yes), sizeof(yes));
        if (bind(listener, reinterpret_cast<sockaddr *>(&at), sizeof(at)) != 0 || listen(listener, 2) != 0)
        {
            log("dev server: port %d busy (%d)", port, WSAGetLastError());
            closesocket(listener);
            listener = INVALID_SOCKET;
            return;
        }
        stopping = false;
        server = new std::thread(loop);
        log("dev server on 127.0.0.1:%d", port);
    }

    void devStop()
    {
        stopping = true;
        if (server)
        {
            server->join();
            delete server;
            server = nullptr;
        }
        if (listener != INVALID_SOCKET)
        {
            closesocket(listener);
            listener = INVALID_SOCKET;
        }
        // Commands still queued: answer them so their socket thread is not left waiting (it has stopped anyway).
        std::lock_guard lock(jobsMutex);
        for (Job *j : jobs)
            j->reply.set_value("stopped");
        jobs.clear();
    }

    void devRunQueued()
    {
        for (int i = 0; i < 8; ++i)
        {
            Job *job = nullptr;
            {
                std::lock_guard lock(jobsMutex);
                if (jobs.empty())
                    return;
                job = jobs.front();
                jobs.pop_front();
            }
            std::string reply;
            try
            {
                reply = run(job->line);
            }
            catch (const std::exception &e)
            {
                reply = std::string("error: ") + e.what();
            }
            job->reply.set_value(reply);
        }
    }
}
