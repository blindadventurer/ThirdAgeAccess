// Speech through Prism 0.18.2 (lib\prism, MPL-2.0), loaded by full path from the access folder.
// One thread owns the backend; speak() only queues. Prism is never shut down: the DLL can be hot-reloaded, and a
// second prism_init in the same process is avoided by keeping the context and backend in a process-wide place
// (an environment variable holding their addresses survives our DLL being swapped; prism.dll stays loaded).
#include "speech.h"
#include "common.h"

#include "../../lib/prism/include/prism.h"

#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace acc
{
    namespace
    {
        struct Api
        {
            decltype(&prism_init) init = nullptr;
            decltype(&prism_registry_create_best) createBest = nullptr;
            decltype(&prism_backend_name) name = nullptr;
            decltype(&prism_backend_output) output = nullptr;
            decltype(&prism_error_string) errorString = nullptr;
            decltype(&prism_version_string) version = nullptr;
        } api;

        PrismBackend *backend = nullptr;
        std::thread *worker = nullptr; // never destroyed at process exit (a joinable std::thread would terminate the game)
        std::mutex mutex;
        std::condition_variable wake;
        std::deque<std::pair<std::string, bool>> queue;
        bool stopping = false;

        // The backend made by an earlier load of this DLL in the same game run (hot reload), or null.
        PrismBackend *inherited()
        {
            char buffer[32] = {};
            if (GetEnvironmentVariableA("THIRDAGE_ACCESS_PRISM", buffer, sizeof(buffer)) == 0)
                return nullptr;
            return reinterpret_cast<PrismBackend *>(static_cast<uintptr_t>(std::strtoull(buffer, nullptr, 16)));
        }

        // Claude's test runs set THIRDAGE_ACCESS_SILENT=1: every line is logged, nothing reaches the screen reader.
        bool silent()
        {
            char b[8] = {};
            return GetEnvironmentVariableA("THIRDAGE_ACCESS_SILENT", b, sizeof(b)) > 0 && b[0] == '1';
        }

        void run()
        {
            backend = silent() ? nullptr : inherited();
            if (!backend && !silent())
            {
                PrismContext *context = api.init(nullptr);
                backend = context ? api.createBest(context) : nullptr;
                if (backend)
                {
                    char buffer[32];
                    std::snprintf(buffer, sizeof(buffer), "%llx", static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(backend)));
                    SetEnvironmentVariableA("THIRDAGE_ACCESS_PRISM", buffer);
                }
            }
            log("prism %s, backend %s", api.version ? api.version() : "?",
                backend ? api.name(backend) : silent() ? "none: THIRDAGE_ACCESS_SILENT test run" : "NONE (silent)");
            for (;;)
            {
                std::pair<std::string, bool> item;
                {
                    std::unique_lock lock(mutex);
                    wake.wait(lock, [] { return stopping || !queue.empty(); });
                    if (stopping)
                        return;
                    item = std::move(queue.front());
                    queue.pop_front();
                }
                const PrismError e = backend ? api.output(backend, item.first.c_str(), item.second) : PRISM_ERROR_NOT_INITIALIZED;
                log("SPEAK interrupt=%d result=%s text=%s", item.second ? 1 : 0, api.errorString ? api.errorString(e) : "?",
                    item.first.c_str());
            }
        }
    }

    bool speechStart()
    {
        const std::wstring path = dir() + L"prism.dll";
        HMODULE prism = LoadLibraryW(path.c_str());
        if (!prism)
        {
            log("prism.dll not loaded from %s (%lu): silent", utf8(path).c_str(), GetLastError());
            return false;
        }
        api.init = reinterpret_cast<decltype(api.init)>(GetProcAddress(prism, "prism_init"));
        api.createBest = reinterpret_cast<decltype(api.createBest)>(GetProcAddress(prism, "prism_registry_create_best"));
        api.name = reinterpret_cast<decltype(api.name)>(GetProcAddress(prism, "prism_backend_name"));
        api.output = reinterpret_cast<decltype(api.output)>(GetProcAddress(prism, "prism_backend_output"));
        api.errorString = reinterpret_cast<decltype(api.errorString)>(GetProcAddress(prism, "prism_error_string"));
        api.version = reinterpret_cast<decltype(api.version)>(GetProcAddress(prism, "prism_version_string"));
        if (!api.init || !api.createBest || !api.name || !api.output || !api.errorString)
        {
            log("prism.dll lacks a function: silent");
            return false;
        }
        stopping = false;
        worker = new std::thread(run);
        return true;
    }

    void speechStop()
    {
        {
            std::lock_guard lock(mutex);
            stopping = true;
            queue.clear();
        }
        wake.notify_all();
        if (worker)
        {
            worker->join();
            delete worker;
            worker = nullptr;
        }
    }

    void speak(const std::string &text, bool interrupt)
    {
        if (text.empty())
            return;
        {
            std::lock_guard lock(mutex);
            if (interrupt)
                queue.clear();
            queue.emplace_back(text, interrupt);
        }
        wake.notify_one();
    }
}
