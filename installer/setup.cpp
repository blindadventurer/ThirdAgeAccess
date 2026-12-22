// Installer of the Third Age access mod (PCSX2 route). One exe with every file inside (resources): a portable
// PCSX2 2.8.2 with our settings, our XInput wrapper, the host that loads the mod, and the mod with its maps.
// It installs that copy into its own folder (the player's own PCSX2 is never touched), copies the player's own
// BIOS into it (never shipped: Sony's), asks for the player's own US disc image (SLUS-21027, checked inside the
// image) and makes a desktop shortcut. When already installed: update (keeps memory cards, savestates and the
// mod's walked maps), collect the logs into one zip for a problem report, or remove.
// Every question and result is a standard Windows message box, which screen readers read at once.
// Built on installer\setup.cpp of the Dragon Age projects (same message box style and resource manifest).
//
// Command line (for tests): /auto answers every question with its default and shows no window (needs /root:,
// /bios: and /iso:); /uninstall removes the mod; /root:<folder> /bios:<folder> /iso:<file> replace the choices;
// /nodesktop makes no desktop shortcut and writes no registry keys; /logs only collects the logs (the shortcut
// "Собрать журналы мода" in the install folder runs it), /out:<folder> puts that zip there and not on the desktop.
// A log is written to %TEMP%\ThirdAgeAccess-setup.log (and to the install folder).
#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <tlhelp32.h>
#include <shellapi.h>
#include <psapi.h>
#include <algorithm>
#include <string>
#include <vector>

#define MOD_TITLE L"Third Age Access"
#define MOD_NAME L"ThirdAgeAccess"
#define MOD_VERSION L"0.1.1"
#define SHORTCUT_NAME L"Третья эпоха (доступность)"
#define START_PHRASE L"Третья эпоха: мод доступности загружен."
#define DEFAULT_ROOT L"C:\\Games\\ThirdAgeAccess"
#define REG_KEY L"Software\\ThirdAgeAccess"
#define UNINSTALL_KEY L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\ThirdAgeAccess"
#define ISSUES_URL L"https://github.com/blindadventurer/ThirdAgeAccess/issues"
#define DISC_SERIAL "SLUS_210.27"

static bool g_ru = true, g_auto = false, g_uninstall = false, g_noDesktop = false, g_logs = false;
static std::wstring g_rootArg, g_biosArg, g_isoArg, g_outArg;
static std::vector<std::wstring> g_log;

static void Log(const std::wstring& s) { g_log.push_back(s); }
static std::wstring T(const wchar_t* ru, const wchar_t* en) { return g_ru ? ru : en; }
static std::wstring Caption() { return T(L"Установка ", L"Setup: ") + MOD_TITLE; }

static int Ask(const std::wstring& text, UINT type, int autoAnswer) {
    Log(L"ask: " + text);
    int r = autoAnswer;
    if (!g_auto) r = MessageBoxW(nullptr, text.c_str(), Caption().c_str(), type | MB_SETFOREGROUND | MB_TOPMOST);
    Log(L"answer: " + std::to_wstring(r) + (g_auto ? L" (auto)" : L""));
    return r;
}

static void Tell(const std::wstring& text, UINT icon = MB_ICONINFORMATION) {
    Log(L"tell: " + text);
    if (!g_auto) MessageBoxW(nullptr, text.c_str(), Caption().c_str(), MB_OK | icon | MB_SETFOREGROUND | MB_TOPMOST);
}

static std::wstring Cancelled() { return T(L"Установка отменена. Ничего не изменено.", L"Setup cancelled. Nothing was changed."); }

// ---------------------------------------------------------------- files

static bool FileExists(const std::wstring& p) {
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static bool DirExists(const std::wstring& p) {
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

static std::wstring Parent(const std::wstring& p) {
    size_t i = p.find_last_of(L"\\/");
    return i == std::wstring::npos ? L"" : p.substr(0, i);
}

static std::wstring FileName(const std::wstring& p) {
    size_t i = p.find_last_of(L"\\/");
    return i == std::wstring::npos ? p : p.substr(i + 1);
}

static std::wstring Lower(std::wstring s) {
    if (!s.empty()) CharLowerBuffW(&s[0], (DWORD)s.size());
    return s;
}

static std::wstring Trim(std::wstring d) {
    while (!d.empty() && (d.back() == L'\\' || d.back() == L'/' || d.back() == L'"' || d.back() == L' ')) d.pop_back();
    while (!d.empty() && (d[0] == L'"' || d[0] == L' ')) d.erase(0, 1);
    return d;
}

static std::wstring ErrText(DWORD e) {
    wchar_t* buf = nullptr;
    FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                   nullptr, e, 0, (LPWSTR)&buf, 0, nullptr);
    std::wstring s = buf ? buf : L"";
    if (buf) LocalFree(buf);
    while (!s.empty() && (s.back() == L'\n' || s.back() == L'\r' || s.back() == L' ')) s.pop_back();
    return s + L" (" + std::to_wstring(e) + L")";
}

static bool ReadAll(const std::wstring& p, std::string& out) {
    HANDLE h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size;
    bool ok = GetFileSizeEx(h, &size) && size.QuadPart < 0x40000000;
    if (ok) {
        out.resize((size_t)size.QuadPart);
        DWORD got = 0;
        ok = out.empty() || (ReadFile(h, &out[0], (DWORD)out.size(), &got, nullptr) && got == out.size());
    }
    CloseHandle(h);
    return ok;
}

// Reads n bytes at a 64-bit offset (disc images are larger than 4 GB).
static bool ReadAt(HANDLE h, unsigned long long off, void* buf, DWORD n) {
    LARGE_INTEGER li;
    li.QuadPart = (LONGLONG)off;
    DWORD got = 0;
    return SetFilePointerEx(h, li, nullptr, FILE_BEGIN) && ReadFile(h, buf, n, &got, nullptr) && got == n;
}

static unsigned long long FileSize(const std::wstring& p) {
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a)) return 0;
    return ((unsigned long long)a.nFileSizeHigh << 32) | a.nFileSizeLow;
}

// Writes through a temporary file next to the target, then replaces the target.
static bool WriteAll(const std::wstring& p, const void* data, size_t n, std::wstring& err) {
    std::wstring tmp = p + L".setup-tmp";
    HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) { err = ErrText(GetLastError()); return false; }
    DWORD put = 0;
    bool ok = n == 0 || (WriteFile(h, data, (DWORD)n, &put, nullptr) && put == n);
    DWORD e = GetLastError();
    CloseHandle(h);
    if (ok) {
        SetFileAttributesW(p.c_str(), FILE_ATTRIBUTE_NORMAL);
        ok = MoveFileExW(tmp.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
        e = GetLastError();
    }
    if (!ok) { DeleteFileW(tmp.c_str()); err = ErrText(e); }
    return ok;
}

static void MakeDirs(const std::wstring& dir) { SHCreateDirectoryExW(nullptr, dir.c_str(), nullptr); }

// Deletes a folder tree, leaving out the (lower-case) relative paths in keep and the folders that hold them.
static bool DeleteTree(const std::wstring& dir, const std::wstring& rel, const std::vector<std::wstring>& keep) {
    for (const std::wstring& k : keep)
        if (Lower(rel) == k) return false;
    bool all = true;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            std::wstring n = fd.cFileName;
            if (n == L"." || n == L"..") continue;
            std::wstring p = dir + L"\\" + n, r = rel.empty() ? n : rel + L"\\" + n;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) all = DeleteTree(p, r, keep) && all;
            else {
                SetFileAttributesW(p.c_str(), FILE_ATTRIBUTE_NORMAL);
                if (!DeleteFileW(p.c_str())) { all = false; Log(L"delete FAILED " + p); }
            }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    if (all) RemoveDirectoryW(dir.c_str());
    return all;
}

static std::wstring Widen(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}

static std::string Narrow(const std::wstring& w) {
    if (w.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}

static std::wstring Env(const wchar_t* name) {
    wchar_t buf[MAX_PATH * 2];
    DWORD n = GetEnvironmentVariableW(name, buf, MAX_PATH * 2);
    return n && n < MAX_PATH * 2 ? buf : L"";
}

static std::wstring Known(REFKNOWNFOLDERID id) {
    PWSTR p = nullptr;
    std::wstring s;
    if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &p))) s = p;
    CoTaskMemFree(p);
    return s;
}

// ---------------------------------------------------------------- registry

static std::wstring RegString(HKEY root, const std::wstring& key, const wchar_t* value, REGSAM view = 0) {
    HKEY k;
    if (RegOpenKeyExW(root, key.c_str(), 0, KEY_READ | view, &k) != ERROR_SUCCESS) return L"";
    wchar_t buf[1024];
    DWORD size = sizeof buf - sizeof(wchar_t), type = 0;
    std::wstring s;
    if (RegQueryValueExW(k, value, nullptr, &type, (BYTE*)buf, &size) == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ)) {
        buf[size / sizeof(wchar_t)] = 0;
        s = buf;
    }
    RegCloseKey(k);
    return s;
}

static void RegSet(HKEY k, const wchar_t* name, const std::wstring& v) {
    RegSetValueExW(k, name, 0, REG_SZ, (const BYTE*)v.c_str(), (DWORD)((v.size() + 1) * sizeof(wchar_t)));
}

// ---------------------------------------------------------------- embedded files

struct Item { int id; std::wstring rel; };

static bool Resource(const wchar_t* name, const char*& data, DWORD& size) {
    HRSRC r = FindResourceW(nullptr, name, MAKEINTRESOURCEW(10));  // RT_RCDATA
    if (!r) return false;
    HGLOBAL g = LoadResource(nullptr, r);
    if (!g) return false;
    data = (const char*)LockResource(g);
    size = SizeofResource(nullptr, r);
    return data != nullptr;
}

// Manifest "FILES": one line per file, "<resource id>\t<path relative to the install folder>".
static std::vector<Item> LoadManifest() {
    std::vector<Item> items;
    const char* data; DWORD size;
    if (!Resource(L"FILES", data, size)) return items;
    std::wstring text = Widen(std::string(data, size));
    size_t pos = 0;
    while (pos < text.size()) {
        size_t end = text.find(L'\n', pos);
        if (end == std::wstring::npos) end = text.size();
        std::wstring line = text.substr(pos, end - pos);
        pos = end + 1;
        if (!line.empty() && line.back() == L'\r') line.pop_back();
        size_t t = line.find(L'\t');
        if (t == std::wstring::npos) continue;
        items.push_back({_wtoi(line.substr(0, t).c_str()), line.substr(t + 1)});
    }
    return items;
}

// ---------------------------------------------------------------- the disc image

// Finds a file in an ISO 9660 directory (2048-byte sectors) and returns its sector and size.
static bool IsoFind(HANDLE h, DWORD dirLba, DWORD dirSize, const char* want, DWORD& lba, DWORD& size) {
    std::vector<unsigned char> dir(dirSize > 0x10000 ? 0x10000 : dirSize);
    if (dir.empty() || !ReadAt(h, (unsigned long long)dirLba * 2048, dir.data(), (DWORD)dir.size())) return false;
    size_t wl = strlen(want);
    for (size_t o = 0; o + 33 < dir.size();) {
        unsigned len = dir[o];
        if (len == 0) { o = (o / 2048 + 1) * 2048; continue; }
        unsigned nl = dir[o + 32];
        if (o + 33 + nl <= dir.size() && nl >= wl && _strnicmp((const char*)&dir[o + 33], want, wl) == 0 &&
            (nl == wl || dir[o + 33 + wl] == ';')) {
            lba = *(DWORD*)&dir[o + 2];
            size = *(DWORD*)&dir[o + 10];
            return true;
        }
        o += len;
    }
    return false;
}

// The serial the PS2 boots: SYSTEM.CNF's "BOOT2 = cdrom0:\SLUS_210.27;1". 1 = ours, 0 = another disc,
// -1 = the image could not be read as ISO 9660 (another format such as .chd or .cso).
static int CheckDisc(const std::wstring& iso, std::string& found) {
    HANDLE h = CreateFileW(iso.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return -1;
    unsigned char pvd[2048];
    int r = -1;
    if (ReadAt(h, 16 * 2048, pvd, sizeof pvd) && pvd[0] == 1 && memcmp(pvd + 1, "CD001", 5) == 0) {
        DWORD rootLba = *(DWORD*)&pvd[156 + 2], rootSize = *(DWORD*)&pvd[156 + 10], lba = 0, size = 0;
        if (IsoFind(h, rootLba, rootSize, "SYSTEM.CNF", lba, size) && size < 4096) {
            std::string cnf(size, '\0');
            if (ReadAt(h, (unsigned long long)lba * 2048, &cnf[0], size)) {
                size_t b = cnf.find("cdrom0:\\");
                if (b != std::string::npos) {
                    size_t e = cnf.find_first_of(";\r\n", b);
                    found = cnf.substr(b + 8, e == std::string::npos ? std::string::npos : e - b - 8);
                }
                r = found == DISC_SERIAL ? 1 : 0;
            }
        }
    }
    CloseHandle(h);
    return r;
}

// ---------------------------------------------------------------- BIOS

// A PS2 BIOS image is 4 MB; its region letter is in ROMVER (ROMDIR entries: 10-byte name, 2, u32 size, each file
// 16-aligned after the previous one, starting with RESET at offset 0). 'A' = USA, 'E' = Europe, 'J' = Japan.
static wchar_t BiosRegion(const std::wstring& file) {
    std::string b;
    if (FileSize(file) != 4u * 1024 * 1024 || !ReadAll(file, b)) return 0;
    size_t dir = b.find("RESET");
    if (dir == std::string::npos || dir > 0x10000) return 0;
    size_t off = 0;
    for (size_t e = dir; e + 16 <= b.size() && b[e]; e += 16) {
        DWORD size = *(const DWORD*)&b[e + 12];
        if (strncmp(&b[e], "ROMVER", 6) == 0) return off + 5 < b.size() ? (wchar_t)b[off + 4] : L'?';
        off += (size + 15) & ~15u;
    }
    return L'?';
}

// The 4 MB BIOS images in a folder, USA first.
static std::vector<std::wstring> BiosFiles(const std::wstring& dir) {
    std::vector<std::wstring> usa, other;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return usa;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY || fd.nFileSizeHigh || fd.nFileSizeLow != 4u * 1024 * 1024) continue;
        wchar_t r = BiosRegion(dir + L"\\" + fd.cFileName);
        if (!r) continue;
        (r == L'A' ? usa : other).push_back(fd.cFileName);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    usa.insert(usa.end(), other.begin(), other.end());
    return usa;
}

static void AddBiosCandidate(std::vector<std::wstring>& list, std::wstring dir, const wchar_t* source) {
    dir = Trim(dir);
    if (dir.empty() || !DirExists(dir) || BiosFiles(dir).empty()) return;
    for (const std::wstring& d : list)
        if (Lower(d) == Lower(dir)) return;
    Log(L"BIOS found (" + std::wstring(source) + L"): " + dir);
    list.push_back(dir);
}

// The folders PCSX2 keeps its BIOS in: Documents\PCSX2\bios (installed PCSX2), the installed program's folder
// (registry), and the usual portable folders.
static std::vector<std::wstring> FindBios(const std::wstring& root) {
    std::vector<std::wstring> list;
    if (!g_biosArg.empty()) { AddBiosCandidate(list, g_biosArg, L"command line"); return list; }
    std::wstring docs = Known(FOLDERID_Documents);
    AddBiosCandidate(list, docs + L"\\PCSX2\\bios", L"Documents");
    for (REGSAM view : {KEY_WOW64_64KEY, KEY_WOW64_32KEY})
        for (HKEY hk : {HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER}) {
            std::wstring loc = RegString(hk, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\PCSX2", L"InstallLocation", view);
            if (!loc.empty()) AddBiosCandidate(list, loc + L"\\bios", L"PCSX2 installed");
        }
    std::wstring pf = Env(L"ProgramW6432");
    if (pf.empty()) pf = Env(L"ProgramFiles");
    for (const std::wstring& d : {pf + L"\\PCSX2", Env(L"LOCALAPPDATA") + L"\\Programs\\PCSX2", std::wstring(L"C:\\PCSX2"),
                                  std::wstring(L"C:\\Games\\PCSX2"), Known(FOLDERID_Desktop) + L"\\PCSX2",
                                  Known(FOLDERID_Downloads) + L"\\PCSX2", root + L"\\pcsx2"})
        AddBiosCandidate(list, d + L"\\bios", L"usual folder");
    return list;
}

static bool PickFolder(const std::wstring& title, std::wstring& out) {
    IFileOpenDialog* dlg = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg)))) return false;
    DWORD opt = 0;
    dlg->GetOptions(&opt);
    dlg->SetOptions(opt | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
    dlg->SetTitle(title.c_str());
    bool ok = false;
    if (dlg->Show(nullptr) == S_OK) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dlg->GetResult(&item))) {
            PWSTR p = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &p))) { out = p; CoTaskMemFree(p); ok = true; }
            item->Release();
        }
    }
    dlg->Release();
    return ok;
}

static bool PickFile(const std::wstring& title, std::wstring& out) {
    IFileOpenDialog* dlg = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg)))) return false;
    DWORD opt = 0;
    dlg->GetOptions(&opt);
    dlg->SetOptions(opt | FOS_FORCEFILESYSTEM | FOS_FILEMUSTEXIST);
    std::wstring n1 = T(L"Образы дисков", L"Disc images"), n2 = T(L"Все файлы", L"All files");
    COMDLG_FILTERSPEC spec[2] = {{n1.c_str(), L"*.iso;*.bin;*.img;*.chd;*.cso;*.zso;*.gz"}, {n2.c_str(), L"*.*"}};
    dlg->SetFileTypes(2, spec);
    dlg->SetTitle(title.c_str());
    bool ok = false;
    if (dlg->Show(nullptr) == S_OK) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dlg->GetResult(&item))) {
            PWSTR p = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &p))) { out = p; CoTaskMemFree(p); ok = true; }
            item->Release();
        }
    }
    dlg->Release();
    return ok;
}

// Returns the BIOS folder, or empty when the player cancelled.
static std::wstring ChooseBios(const std::wstring& root) {
    std::vector<std::wstring> found = FindBios(root);
    for (const std::wstring& d : found) {
        int r = Ask(T(L"Найден BIOS приставки PlayStation 2 в папке:\n", L"Found a PlayStation 2 BIOS in the folder:\n") + d +
                        T(L"\n\nЕго копия нужна эмулятору мода.\n\nДа: взять отсюда.\nНет: выбрать другую папку.\nОтмена: выйти.",
                          L"\n\nThe mod's emulator needs a copy of it.\n\nYes: take it from here.\nNo: choose another folder.\nCancel: quit."),
                    MB_YESNOCANCEL | MB_ICONQUESTION, IDYES);
        if (r == IDYES) return d;
        if (r == IDCANCEL) return L"";
    }
    if (g_auto) { Log(L"no BIOS found (auto mode)"); return L""; }
    Tell((found.empty() ? T(L"BIOS приставки PlayStation 2 не найден автоматически.\n\n", L"No PlayStation 2 BIOS was found automatically.\n\n") : L"") +
         T(L"Эмулятору нужен ваш BIOS: в установщике его нет, он принадлежит Sony. Это файл размером 4 мегабайта, часто с «scph» в имени, обычно в папке bios вашего PCSX2 (у установленного PCSX2 это Документы\\PCSX2\\bios). Подробнее в файле README, раздел «Где найти BIOS».\n\nСейчас откроется окно выбора папки: выберите папку с BIOS или саму папку вашего PCSX2.",
           L"The emulator needs your BIOS: it is not in this setup, it belongs to Sony. It is a 4 MB file, often with \"scph\" in its name, usually in the bios folder of your PCSX2 (Documents\\PCSX2\\bios for an installed PCSX2). See README, \"Где найти BIOS\".\n\nA folder window opens now: choose the BIOS folder or your PCSX2 folder itself."));
    for (;;) {
        std::wstring pick;
        if (!PickFolder(T(L"Папка с BIOS PlayStation 2", L"Folder with the PlayStation 2 BIOS"), pick)) return L"";
        Log(L"BIOS folder picked: " + pick);
        if (!BiosFiles(pick).empty()) return pick;
        if (!BiosFiles(pick + L"\\bios").empty()) return pick + L"\\bios";
        int r = Ask(T(L"В этой папке нет BIOS PlayStation 2:\n", L"This folder holds no PlayStation 2 BIOS:\n") + pick +
                        T(L"\n\nНужна папка с файлом BIOS размером 4 мегабайта. Выбрать ещё раз?", L"\n\nThe right folder holds a 4 MB BIOS file. Choose again?"),
                    MB_RETRYCANCEL | MB_ICONWARNING, IDCANCEL);
        if (r != IDRETRY) return L"";
    }
}

// Returns the disc image, or empty when the player cancelled.
static std::wstring ChooseIso(const std::wstring& current) {
    std::wstring iso = g_isoArg.empty() ? current : g_isoArg;
    bool asked = !iso.empty();
    if (iso.empty()) {
        if (g_auto) return L"";
        Tell(T(L"Теперь нужен образ диска игры The Lord of the Rings: The Third Age, американское издание (SLUS-21027). Сейчас откроется окно выбора файла: выберите файл образа, обычно с расширением iso.",
               L"Now the disc image of The Lord of the Rings: The Third Age, North American edition (SLUS-21027), is needed. A file window opens now: choose the image file, usually ending in .iso."));
    }
    for (;;) {
        if (iso.empty() && !PickFile(T(L"Образ диска The Third Age (США)", L"The Third Age disc image (USA)"), iso)) return L"";
        Log(L"disc image: " + iso);
        std::string serial;
        int c = CheckDisc(iso, serial);
        Log(L"disc check " + std::to_wstring(c) + L" serial " + Widen(serial));
        if (c == 1) return iso;
        if (c == -1) {
            int r = Ask(T(L"Не удаётся проверить этот образ: это не обычный файл iso (возможно, сжатый образ chd или cso).\n\n",
                          L"This image cannot be checked: it is not a plain iso file (maybe a compressed chd or cso image).\n\n") + iso +
                            T(L"\n\nМод проверен только с американским изданием SLUS-21027. Если это оно, всё будет работать.\n\nДа: взять этот образ.\nНет: выбрать другой.\nОтмена: выйти.",
                              L"\n\nThe mod is proven only with the North American edition SLUS-21027. If this is it, all will work.\n\nYes: use this image.\nNo: choose another.\nCancel: quit."),
                        MB_YESNOCANCEL | MB_ICONWARNING, IDYES);
            if (r == IDYES) return iso;
            if (r == IDCANCEL) return L"";
        } else {
            int r = Ask(T(L"Это другое издание игры или другой диск: ", L"This is another edition or another disc: ") + Widen(serial.empty() ? "?" : serial) +
                            T(L".\n\nМод работает только с американским изданием SLUS-21027: в европейском и других изданиях данные в памяти лежат по другим адресам, и мод будет молчать.\n\nВыбрать другой образ?",
                              L".\n\nThe mod works only with the North American edition SLUS-21027: other editions keep their data at other addresses, and the mod stays silent.\n\nChoose another image?"),
                        MB_RETRYCANCEL | MB_ICONWARNING, IDCANCEL);
            if (r != IDRETRY) return L"";
        }
        if (g_auto) return L"";
        iso.clear();
        asked = false;
    }
    (void)asked;
}

// ---------------------------------------------------------------- shortcuts

static bool MakeShortcut(const std::wstring& lnk, const std::wstring& target, const std::wstring& args,
                         const std::wstring& dir, const std::wstring& icon, const std::wstring& desc) {
    IShellLinkW* sl = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&sl)))) return false;
    sl->SetPath(target.c_str());
    sl->SetArguments(args.c_str());
    sl->SetWorkingDirectory(dir.c_str());
    sl->SetIconLocation(icon.c_str(), 0);
    sl->SetDescription(desc.c_str());
    IPersistFile* pf = nullptr;
    bool ok = SUCCEEDED(sl->QueryInterface(IID_PPV_ARGS(&pf))) && SUCCEEDED(pf->Save(lnk.c_str(), TRUE));
    if (pf) pf->Release();
    sl->Release();
    Log((ok ? L"shortcut " : L"shortcut FAILED ") + lnk);
    return ok;
}

// ---------------------------------------------------------------- install / remove

static std::wstring DesktopLink() { return Known(FOLDERID_Desktop) + L"\\" SHORTCUT_NAME L".lnk"; }

// Our files in use: our PCSX2 or our host started from this folder.
static bool RunningHere(const std::wstring& root) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W pe = {sizeof pe};
    bool found = false;
    std::wstring want = Lower(root) + L"\\";
    for (BOOL ok = Process32FirstW(snap, &pe); ok && !found; ok = Process32NextW(snap, &pe)) {
        if (_wcsicmp(pe.szExeFile, L"pcsx2-qt.exe") != 0 && _wcsicmp(pe.szExeFile, L"pcsx2_host.exe") != 0) continue;
        HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID);
        if (!p) continue;
        wchar_t path[MAX_PATH * 2];
        DWORD n = MAX_PATH * 2;
        if (QueryFullProcessImageNameW(p, 0, path, &n) && Lower(path).compare(0, want.size(), want) == 0) found = true;
        CloseHandle(p);
    }
    CloseHandle(snap);
    return found;
}

// Sets "BIOS = <name>" in [Filenames] of PCSX2.ini.
static bool SetIniBios(const std::wstring& ini, const std::wstring& name, std::wstring& err) {
    std::string data;
    if (!ReadAll(ini, data)) { err = ErrText(GetLastError()); return false; }
    std::string line = "BIOS = " + Narrow(name);
    size_t sec = data.find("[Filenames]");
    if (sec == std::string::npos) data += "\r\n[Filenames]\r\n" + line + "\r\n";
    else {
        size_t b = data.find("\nBIOS =", sec), next = data.find("\n[", sec + 1);
        if (b != std::string::npos && (next == std::string::npos || b < next)) {
            size_t e = data.find_first_of("\r\n", b + 1);
            data.replace(b + 1, (e == std::string::npos ? data.size() : e) - b - 1, line);
        } else {
            size_t e = data.find('\n', sec);
            data.insert(e == std::string::npos ? data.size() : e + 1, line + "\r\n");
        }
    }
    return WriteAll(ini, data.data(), data.size(), err);
}

static bool HasVcRuntime() {
    wchar_t sys[MAX_PATH];
    GetSystemDirectoryW(sys, MAX_PATH);  // a 64-bit Windows: System32 for 64-bit programs
    wchar_t win[MAX_PATH];
    GetWindowsDirectoryW(win, MAX_PATH);
    std::wstring s64 = std::wstring(win) + L"\\Sysnative";  // this installer is 32-bit: Sysnative is the real System32
    if (!DirExists(s64)) s64 = sys;
    return FileExists(s64 + L"\\msvcp140.dll") && FileExists(s64 + L"\\vcruntime140_1.dll");
}

static void SelfCopy(const std::wstring& root) {
    wchar_t self[MAX_PATH * 2];
    GetModuleFileNameW(nullptr, self, MAX_PATH * 2);
    std::wstring dest = root + L"\\" MOD_NAME L"-setup.exe";
    if (Lower(self) != Lower(dest)) Log((CopyFileW(self, dest.c_str(), FALSE) ? L"setup copied to " : L"setup copy FAILED ") + dest);
}

static void WriteRegistry(const std::wstring& root, const std::wstring& iso) {
    if (g_noDesktop) return;
    HKEY k;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, REG_KEY, 0, nullptr, 0, KEY_WRITE, nullptr, &k, nullptr) == ERROR_SUCCESS) {
        RegSet(k, L"InstallDir", root);
        RegSet(k, L"DiscImage", iso);
        RegSet(k, L"Version", MOD_VERSION);
        RegCloseKey(k);
    }
    if (RegCreateKeyExW(HKEY_CURRENT_USER, UNINSTALL_KEY, 0, nullptr, 0, KEY_WRITE, nullptr, &k, nullptr) == ERROR_SUCCESS) {
        RegSet(k, L"DisplayName", MOD_TITLE L" (The Lord of the Rings: The Third Age)");
        RegSet(k, L"DisplayVersion", MOD_VERSION);
        RegSet(k, L"Publisher", MOD_TITLE L" contributors");
        RegSet(k, L"InstallLocation", root);
        RegSet(k, L"UninstallString", L"\"" + root + L"\\" MOD_NAME L"-setup.exe\" /uninstall");
        RegSet(k, L"DisplayIcon", root + L"\\pcsx2\\pcsx2-qt.exe");
        DWORD one = 1;
        RegSetValueExW(k, L"NoModify", 0, REG_DWORD, (const BYTE*)&one, 4);
        RegSetValueExW(k, L"NoRepair", 0, REG_DWORD, (const BYTE*)&one, 4);
        RegCloseKey(k);
    }
}

// Files the player's play makes, never replaced by an update: memory cards, savestates, the mod's walked maps.
static bool PlayerFile(const std::wstring& rel) {
    std::wstring r = Lower(rel);
    return r.compare(0, 15, L"pcsx2\\memcards\\") == 0 || r.compare(0, 14, L"pcsx2\\sstates\\") == 0 ||
           r.find(L".walked.json") != std::wstring::npos;
}

static int Install(const std::wstring& root, bool update, std::wstring iso) {
    std::vector<Item> items = LoadManifest();
    if (items.empty()) { Tell(T(L"Установщик повреждён: в нём нет файлов мода.", L"The installer is damaged: it holds no mod files."), MB_ICONERROR); return 1; }

    if (!HasVcRuntime()) {
        int r = Ask(T(L"На компьютере не найдена библиотека Microsoft Visual C++ 2015-2022 (64-бит). Без неё эмулятор PCSX2 не запустится.\n\nЕё можно скачать с сайта Microsoft: https://aka.ms/vs/17/release/vc_redist.x64.exe\n\nПродолжить установку?",
                      L"Microsoft Visual C++ 2015-2022 (64-bit) was not found. PCSX2 does not start without it.\n\nGet it from Microsoft: https://aka.ms/vs/17/release/vc_redist.x64.exe\n\nContinue setup?"),
                    MB_YESNO | MB_ICONWARNING, IDYES);
        if (r != IDYES) { Tell(Cancelled()); return 1; }
    }

    std::wstring bios;
    if (!update) {
        bios = ChooseBios(root);
        if (bios.empty()) { Tell(Cancelled()); return 1; }
    }
    iso = ChooseIso(update ? iso : L"");
    if (iso.empty()) { Tell(Cancelled()); return 1; }

    MakeDirs(root);
    std::wstring failed;
    int copied = 0, kept = 0;
    for (const Item& it : items) {
        std::wstring dest = root + L"\\" + it.rel, err;
        if (update && PlayerFile(it.rel) && FileExists(dest)) { ++kept; continue; }
        const char* data; DWORD size;
        MakeDirs(Parent(dest));
        if (it.id == 0) WriteAll(dest, "", 0, err);  // an empty file (portable.txt)
        else if (!Resource(MAKEINTRESOURCEW(it.id), data, size)) err = L"resource missing";
        else WriteAll(dest, data, size, err);
        if (!err.empty()) { Log(L"FAILED " + err + L": " + dest); failed += L"\n" + dest + L": " + err; }
        else ++copied;
    }
    Log(L"copied " + std::to_wstring(copied) + L" files, kept " + std::to_wstring(kept));
    if (!failed.empty()) {
        Tell(T(L"Не удалось скопировать файлы:", L"Could not copy the files:") + failed.substr(0, 1500), MB_ICONERROR);
        return 1;
    }

    // The BIOS: every small file of the player's bios folder (the 4 MB images and their .nvm / .mec companions).
    std::wstring biosDest = root + L"\\pcsx2\\bios", ini = root + L"\\pcsx2\\inis\\PCSX2.ini", err;
    MakeDirs(biosDest);
    if (!bios.empty()) {
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW((bios + L"\\*").c_str(), &fd);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY || fd.nFileSizeHigh || fd.nFileSizeLow > 16u * 1024 * 1024) continue;
                std::wstring from = bios + L"\\" + fd.cFileName, to = biosDest + L"\\" + fd.cFileName;
                if (Lower(from) == Lower(to)) continue;
                Log((CopyFileW(from.c_str(), to.c_str(), FALSE) ? L"BIOS copied " : L"BIOS copy FAILED ") + to);
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }
    }
    std::vector<std::wstring> images = BiosFiles(biosDest);
    if (images.empty()) {
        Tell(T(L"В папке эмулятора нет BIOS:\n", L"The emulator's folder holds no BIOS:\n") + biosDest +
             T(L"\n\nЗапустите установщик ещё раз и выберите удалить, затем установите заново.", L"\n\nRun setup again, remove the mod, then install again."), MB_ICONERROR);
        return 1;
    }
    std::string iniText;
    ReadAll(ini, iniText);
    bool keepBios = false;
    for (const std::wstring& b : images)
        if (iniText.find("BIOS = " + Narrow(b)) != std::string::npos && update) keepBios = true;
    if (!keepBios && !SetIniBios(ini, images[0], err)) {
        Tell(T(L"Не удалось записать настройки эмулятора: ", L"Could not write the emulator settings: ") + err, MB_ICONERROR);
        return 1;
    }
    Log(L"BIOS in PCSX2.ini: " + (keepBios ? std::wstring(L"kept") : images[0]));

    // Shortcuts: in the install folder and on the desktop. The host starts PCSX2, loads the mod, and quits with it.
    std::wstring host = root + L"\\pcsx2\\host\\pcsx2_host.exe";
    std::wstring args = L"--launch \"" + root + L"\\pcsx2\\pcsx2-qt.exe\" \"" + root + L"\\pcsx2\\access\" -batch -fastboot -- \"" + iso + L"\"";
    std::wstring desc = T(L"The Lord of the Rings: The Third Age с модом доступности", L"The Lord of the Rings: The Third Age with the access mod");
    MakeShortcut(root + L"\\" SHORTCUT_NAME L".lnk", host, args, root + L"\\pcsx2", root + L"\\pcsx2\\pcsx2-qt.exe", desc);
    bool desktop = g_noDesktop || MakeShortcut(DesktopLink(), host, args, root + L"\\pcsx2", root + L"\\pcsx2\\pcsx2-qt.exe", desc);
    SelfCopy(root);
    MakeShortcut(root + L"\\" + T(L"Собрать журналы мода", L"Collect mod logs") + L".lnk", root + L"\\" MOD_NAME L"-setup.exe", L"/logs", root,
                 root + L"\\" MOD_NAME L"-setup.exe", T(L"Собрать журналы мода в архив на рабочем столе", L"Collect the mod's logs into an archive on the desktop"));
    WriteRegistry(root, iso);

    std::wstring report = (update ? T(L"Мод обновлён в папке:\n", L"The mod is updated in the folder:\n")
                                  : T(L"Игра с модом установлена в папку:\n", L"The game with the mod is installed in the folder:\n")) + root;
    if (update) report += T(L"\n\nСохранения в картах памяти не тронуты.", L"\n\nThe saves on the memory cards are untouched.");
    report += T(L"\n\nЗапускайте игру ярлыком «", L"\n\nStart the game with the shortcut \"") + SHORTCUT_NAME +
              (desktop ? T(L"» на рабочем столе", L"\" on the desktop") : T(L"» в папке установки", L"\" in the install folder")) +
              T(L". При запуске прозвучит «", L". At start you hear \"") + START_PHRASE +
              T(L"».\n\nЧтобы обновить или удалить мод или собрать журналы для сообщения об ошибке, запустите этот установщик ещё раз. Удалить можно и в параметрах Windows. Приятной игры!",
                L"\".\n\nTo update or remove the mod or to collect the logs for a problem report, run this setup again. It can also be uninstalled in Windows settings. Have fun!");
    Tell(report);
    return 0;
}

static int Uninstall(const std::wstring& root) {
    int r = Ask(T(L"Удалить вместе с игрой и сохранения (карты памяти)?\n\nДа: удалить всё.\nНет: оставить сохранения в папке ",
                  L"Also delete the saves (memory cards)?\n\nYes: delete everything.\nNo: keep the saves in the folder ") +
                    root + L"\\pcsx2\\memcards.",
                MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2, IDNO);
    std::vector<std::wstring> keep;
    if (r != IDYES) keep = {L"pcsx2\\memcards", Lower(MOD_NAME L"-setup.exe")};
    else keep = {Lower(MOD_NAME L"-setup.exe")};  // a running exe cannot delete itself
    DeleteTree(root, L"", keep);
    DeleteFileW(DesktopLink().c_str());
    if (!g_noDesktop) {
        RegDeleteTreeW(HKEY_CURRENT_USER, REG_KEY);
        RegDeleteTreeW(HKEY_CURRENT_USER, UNINSTALL_KEY);
    }
    // The setup copy in the folder is removed after this program ends.
    wchar_t self[MAX_PATH * 2];
    GetModuleFileNameW(nullptr, self, MAX_PATH * 2);
    std::wstring copy = root + L"\\" MOD_NAME L"-setup.exe";
    if (FileExists(copy)) {
        if (Lower(self) == Lower(copy)) {
            std::wstring cmd = L"cmd.exe /c ping -n 3 127.0.0.1 >nul & del /f /q \"" + copy + L"\" & rmdir \"" + root + L"\" 2>nul";
            STARTUPINFOW si = {sizeof si};
            PROCESS_INFORMATION pi;
            if (CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
                CloseHandle(pi.hThread);
                CloseHandle(pi.hProcess);
            }
        } else DeleteFileW(copy.c_str());
    }
    RemoveDirectoryW(root.c_str());
    Tell(r == IDYES ? T(L"Игра с модом удалена.", L"The game with the mod is removed.")
                    : T(L"Игра с модом удалена. Сохранения остались в папке ", L"The game with the mod is removed. The saves stay in the folder ") + root + L"\\pcsx2\\memcards.");
    return 0;
}

// Adds this run to the setup log: a later run must not wipe the record of the installation.
static void AppendLog(const std::wstring& file, const std::string& text) {
    std::string old;
    std::wstring err;
    if (FileExists(file)) ReadAll(file, old);
    if (old.size() > 256 * 1024) old.erase(0, old.find('\n', old.size() - 256 * 1024) + 1);
    old += (old.empty() ? "" : "\r\n") + text;
    WriteAll(file, old.data(), old.size(), err);
}

static void WriteLog(const std::wstring& root) {
    std::string text;
    for (const std::wstring& l : g_log) text += Narrow(l) + "\r\n";
    std::wstring temp = Env(L"TEMP");
    if (!temp.empty()) AppendLog(temp + L"\\" MOD_NAME L"-setup.log", text);
    if (!root.empty() && DirExists(root + L"\\pcsx2")) AppendLog(root + L"\\" MOD_NAME L"-setup.log", text);
}

static bool Installed(const std::wstring& root) { return !root.empty() && FileExists(root + L"\\pcsx2\\host\\pcsx2_host.exe"); }

// ---------------------------------------------------------------- collecting the logs

// One zip on the desktop with what is needed to find a problem: the mod's logs of the last starts, the host's and
// the emulator's logs, crash reports, the setup log, the emulator settings and a short description of the
// installation. Nothing is sent anywhere. The Windows user name is taken out of every path, and lines of the
// emulator settings that may hold a sign-in are left out.

struct ZipEntry { std::string name; DWORD crc, size, offset; };

struct Zip {
    std::string data;
    std::vector<ZipEntry> entries;
    WORD time = 0, date = 0;

    static DWORD Crc(const std::string& s) {
        static DWORD table[256];
        if (!table[1])
            for (DWORD i = 0; i < 256; ++i) {
                DWORD c = i;
                for (int k = 0; k < 8; ++k) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
                table[i] = c;
            }
        DWORD c = 0xFFFFFFFFu;
        for (unsigned char b : s) c = table[(c ^ b) & 0xFF] ^ (c >> 8);
        return ~c;
    }
    static void P2(std::string& o, DWORD v) { o += (char)v; o += (char)(v >> 8); }
    static void P4(std::string& o, DWORD v) { P2(o, v & 0xFFFF); P2(o, v >> 16); }
    // The fields the local and the central header share: flags (0x800 = UTF-8 names), stored, time, date, sizes.
    void Common(std::string& o, const ZipEntry& e) const {
        P2(o, 20); P2(o, 0x800); P2(o, 0); P2(o, time); P2(o, date);
        P4(o, e.crc); P4(o, e.size); P4(o, e.size); P2(o, (DWORD)e.name.size()); P2(o, 0);
    }
    void Add(const std::string& name, const std::string& body) {
        ZipEntry e = {name, Crc(body), (DWORD)body.size(), (DWORD)data.size()};
        P4(data, 0x04034B50); Common(data, e);
        data += name;
        data += body;
        entries.push_back(e);
    }
    void Finish() {
        DWORD start = (DWORD)data.size();
        for (const ZipEntry& e : entries) {
            P4(data, 0x02014B50); P2(data, 20); Common(data, e);
            P2(data, 0); P2(data, 0); P2(data, 0); P4(data, 0); P4(data, e.offset);
            data += e.name;
        }
        DWORD size = (DWORD)data.size() - start;
        P4(data, 0x06054B50); P2(data, 0); P2(data, 0);
        P2(data, (DWORD)entries.size()); P2(data, (DWORD)entries.size());
        P4(data, size); P4(data, start); P2(data, 0);
    }
};

// Reads a log that the running game may still be writing. Of a very long one: the first and the last part.
static bool ReadLog(const std::wstring& p, std::string& out) {
    const LONGLONG head = 1 << 20, tail = 7 << 20;
    HANDLE h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size;
    bool ok = GetFileSizeEx(h, &size) != 0;
    auto part = [&](LONGLONG off, LONGLONG n) {
        std::string s((size_t)n, '\0');
        if (n && !ReadAt(h, (unsigned long long)off, &s[0], (DWORD)n)) ok = false;
        return s;
    };
    if (ok) {
        if (size.QuadPart <= head + tail) out = part(0, size.QuadPart);
        else out = part(0, head) + "\r\n\r\n===== the middle of this long log is left out =====\r\n\r\n" + part(size.QuadPart - tail, tail);
    }
    CloseHandle(h);
    return ok;
}

// Takes the Windows user name out of paths: whatever follows "\Users\", and any other folder named as the user.
static std::string HideUser(const std::string& text) {
    std::wstring w = Widen(text), low = Lower(w), out;
    std::vector<std::wstring> names;
    wchar_t user[256];
    DWORD n = 256;
    if (GetUserNameW(user, &n) && user[0]) names.push_back(Lower(user));
    std::wstring leaf = Lower(FileName(Trim(Env(L"USERPROFILE"))));
    if (!leaf.empty() && (names.empty() || names[0] != leaf)) names.push_back(leaf);
    auto slash = [](wchar_t c) { return c == L'\\' || c == L'/'; };
    std::wstring component;  // the previous path component
    out.reserve(w.size());
    for (size_t i = 0; i < w.size();) {
        if (!slash(w[i])) { out += w[i++]; continue; }
        size_t b = i;
        while (b < w.size() && slash(w[b])) ++b;
        size_t e = b;
        while (e < w.size() && !wcschr(L"\\/\"'<>|:*?\r\n\t", w[e])) ++e;
        bool hide = component == L"users" && e > b;
        std::wstring part = low.substr(b, e - b);
        for (const std::wstring& name : names) hide = hide || part == name;
        out.append(w, i, b - i);
        if (hide) out += L"USER";
        else out.append(w, b, e - b);
        component = e < w.size() && slash(w[e]) ? part : L"";
        i = e;
    }
    return Narrow(out);
}

// The emulator settings without the achievements section and without any line that may hold a sign-in.
static std::string SafeIni(const std::string& ini) {
    std::string out;
    bool skip = false;
    for (size_t pos = 0; pos < ini.size();) {
        size_t end = ini.find('\n', pos);
        end = end == std::string::npos ? ini.size() : end + 1;
        std::string line = ini.substr(pos, end - pos);
        pos = end;
        std::wstring low = Lower(Widen(line));
        if (!low.empty() && low[0] == L'[') skip = low.compare(0, 14, L"[achievements]") == 0;
        if (skip) continue;
        bool secret = false;
        for (const wchar_t* word : {L"token", L"password", L"username", L"secret", L"login"}) secret = secret || low.find(word) != std::wstring::npos;
        if (!secret) out += line;
    }
    return out;
}

struct Found { std::wstring path, name; unsigned long long size, time; };

// The files of a folder that match a pattern, newest first.
static std::vector<Found> Matching(const std::wstring& dir, const wchar_t* pattern) {
    std::vector<Found> list;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\" + pattern).c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return list;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        list.push_back({dir + L"\\" + fd.cFileName, fd.cFileName, ((unsigned long long)fd.nFileSizeHigh << 32) | fd.nFileSizeLow,
                        ((unsigned long long)fd.ftLastWriteTime.dwHighDateTime << 32) | fd.ftLastWriteTime.dwLowDateTime});
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    std::sort(list.begin(), list.end(), [](const Found& a, const Found& b) { return a.time > b.time; });
    return list;
}

static std::wstring TimeText(unsigned long long t) {
    FILETIME ft = {(DWORD)t, (DWORD)(t >> 32)}, local;
    SYSTEMTIME s;
    wchar_t buf[64];
    if (!FileTimeToLocalFileTime(&ft, &local) || !FileTimeToSystemTime(&local, &s)) return L"?";
    swprintf_s(buf, L"%04d-%02d-%02d %02d:%02d:%02d", s.wYear, s.wMonth, s.wDay, s.wHour, s.wMinute, s.wSecond);
    return buf;
}

// The installation in words: versions, what is in place, which screen reader runs.
static std::string Describe(const std::wstring& root, const std::wstring& now) {
    std::wstring s = std::wstring(MOD_TITLE) + L" logs, collected " + now + L"\r\nSetup version: " MOD_VERSION L"\r\n";
    std::wstring version = RegString(HKEY_CURRENT_USER, REG_KEY, L"Version");
    s += L"Installed version: " + (version.empty() ? std::wstring(L"unknown") : version) + L"\r\n";
    typedef LONG(WINAPI * GetVer)(OSVERSIONINFOW*);
    OSVERSIONINFOW os = {sizeof os};
    HMODULE nt = GetModuleHandleW(L"ntdll.dll");
    GetVer ver = nt ? (GetVer)(void*)GetProcAddress(nt, "RtlGetVersion") : nullptr;
    if (ver && ver(&os) == 0)
        s += L"Windows: " + std::to_wstring(os.dwMajorVersion) + L"." + std::to_wstring(os.dwMinorVersion) + L"." + std::to_wstring(os.dwBuildNumber) + L"\r\n";
    s += std::wstring(L"Windows language: ") + (g_ru ? L"Russian" : L"other") + L"\r\n";
    s += std::wstring(L"Visual C++ runtime: ") + (HasVcRuntime() ? L"yes" : L"NOT FOUND") + L"\r\n";
    std::wstring readers;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W pe = {sizeof pe};
        for (BOOL ok = Process32FirstW(snap, &pe); ok; ok = Process32NextW(snap, &pe))
            for (const wchar_t* r : {L"nvda.exe", L"jfw.exe", L"narrator.exe"})
                if (_wcsicmp(pe.szExeFile, r) == 0) readers += std::wstring(readers.empty() ? L"" : L", ") + r;
        CloseHandle(snap);
    }
    s += L"Screen reader running: " + (readers.empty() ? std::wstring(L"none of NVDA, JAWS, Narrator") : readers) + L"\r\n";
    if (!Installed(root)) return Narrow(s + L"The mod is NOT installed.\r\n");
    s += L"Install folder: " + root + L"\r\nGame running now: " + (RunningHere(root) ? L"yes" : L"no") + L"\r\n";
    std::wstring iso = RegString(HKEY_CURRENT_USER, REG_KEY, L"DiscImage");
    if (iso.empty()) s += L"Disc image: not recorded\r\n";
    else {
        std::string serial;
        int c = FileExists(iso) ? CheckDisc(iso, serial) : -2;
        s += L"Disc image: " + iso + (c == 1 ? L" (right edition)" : c == -2 ? L" (FILE NOT FOUND)" : c == -1 ? L" (cannot be checked)" : L" (ANOTHER DISC: " + Widen(serial) + L")") + L"\r\n";
    }
    std::wstring bios = root + L"\\pcsx2\\bios";
    for (const std::wstring& b : BiosFiles(bios)) s += L"BIOS: " + b + L", region " + BiosRegion(bios + L"\\" + b) + L"\r\n";
    s += L"\r\nFiles:\r\n";
    for (const wchar_t* dir : {L"\\pcsx2\\access", L"\\pcsx2\\access\\bugs", L"\\pcsx2\\host", L"\\pcsx2\\memcards", L"\\pcsx2\\sstates"})
        for (const Found& f : Matching(root + dir, L"*"))
            s += std::wstring(dir + 1) + L"\\" + f.name + L", " + std::to_wstring(f.size) + L" bytes, " + TimeText(f.time) + L"\r\n";
    s += std::wstring(L"xinput1_3.dll: ") + (FileExists(root + L"\\pcsx2\\xinput1_3.dll") ? L"yes" : L"NOT FOUND") + L"\r\n";
    s += L"Level maps: " + std::to_wstring(Matching(root + L"\\pcsx2\\access\\maps", L"*").size()) + L" files\r\n";
    return Narrow(s);
}

static int CollectLogs(const std::wstring& root) {
    SYSTEMTIME st;
    GetLocalTime(&st);
    wchar_t stamp[64], file[64];
    swprintf_s(stamp, L"%04d-%02d-%02d %02d:%02d:%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    swprintf_s(file, L"%04d-%02d-%02d_%02d-%02d-%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);

    Zip zip;
    zip.time = (WORD)(st.wHour << 11 | st.wMinute << 5 | st.wSecond / 2);
    zip.date = (WORD)((st.wYear - 1980) << 9 | st.wMonth << 5 | st.wDay);
    int logs = 0;
    std::wstring unread;
    bool played = false;
    auto add = [&](const std::wstring& path, const std::string& name) {
        std::string body;
        if (!FileExists(path)) return false;
        if (!ReadLog(path, body)) { unread += L"\n" + path; return false; }
        zip.Add(name, HideUser(body));
        ++logs;
        return true;
    };

    if (Installed(root)) {
        std::wstring pcsx2 = root + L"\\pcsx2";
        for (const Found& f : Matching(pcsx2 + L"\\access", L"*.log")) {
            bool ok = add(f.path, "access/" + Narrow(f.name));
            played = played || (ok && Lower(f.name) == L"access.log");
        }
        for (const Found& f : Matching(pcsx2 + L"\\logs", L"*.txt")) add(f.path, "emulator/" + Narrow(f.name));
        for (const Found& f : Matching(pcsx2, L"*crash*.txt")) add(f.path, "emulator/" + Narrow(f.name));
        std::string ini;
        if (ReadLog(pcsx2 + L"\\inis\\PCSX2.ini", ini)) zip.Add("emulator/PCSX2.ini", HideUser(SafeIni(ini)));
    }
    if (!add(root + L"\\" MOD_NAME L"-setup.log", "setup.log")) add(Env(L"TEMP") + L"\\" MOD_NAME L"-setup.log", "setup.log");
    if (!logs) {
        Tell(T(L"Журналов пока нет: мод не установлен или игра с ним ещё не запускалась.", L"There are no logs yet: the mod is not installed or the game was not started with it."), MB_ICONWARNING);
        return 1;
    }

    // Ctrl+Delete in the game leaves a picture of the emulator's state, about 16 MB each: only on the player's word.
    int states = 0;
    std::vector<Found> bugs = Matching(root + L"\\pcsx2\\access\\bugs", L"*.p2s");
    if (bugs.size() > 2) bugs.resize(2);
    if (!bugs.empty()) {
        unsigned long long total = 0;
        for (const Found& b : bugs) total += b.size;
        int r = Ask(T(L"Есть состояния игры, сохранённые клавишами Ctrl+Delete. Добавить последние в архив? Они помогают повторить ошибку, но увеличат архив примерно на ",
                      L"There are game states saved with Ctrl+Delete. Add the latest to the archive? They help to repeat the problem, but make the archive larger by about ") +
                        std::to_wstring((total + 1048575) / 1048576) +
                        T(L" мегабайт.\n\nДа: добавить.\nНет: только журналы, этого обычно хватает.\nОтмена: выйти.",
                          L" megabytes.\n\nYes: add them.\nNo: the logs alone, usually enough.\nCancel: quit."),
                    MB_YESNOCANCEL | MB_ICONQUESTION | MB_DEFBUTTON2, IDNO);
        if (r == IDCANCEL) return 1;
        if (r == IDYES)
            for (const Found& b : bugs) {
                std::string body;
                if (b.size < 64u * 1048576 && ReadAll(b.path, body)) { zip.Add("bugs/" + Narrow(b.name), body); ++states; }
                else unread += L"\n" + b.path;
            }
    }

    zip.Add("info.txt", HideUser(Describe(root, stamp) + (unread.empty() ? "" : "\r\nCould not be read:" + Narrow(unread) + "\r\n")));
    zip.Finish();

    std::wstring name = std::wstring(MOD_NAME L"-logs-") + file + L".zip", err, where;
    std::wstring desktop = g_outArg.empty() ? Known(FOLDERID_Desktop) : g_outArg;
    for (const std::wstring& dir : {desktop, root}) {
        if (dir.empty() || !DirExists(dir)) continue;
        err.clear();
        if (WriteAll(dir + L"\\" + name, zip.data.data(), zip.data.size(), err)) { where = dir; break; }
    }
    if (where.empty()) {
        Tell(T(L"Не удалось записать архив с журналами: ", L"Could not write the archive with the logs: ") + err, MB_ICONERROR);
        return 1;
    }
    Log(L"logs: " + where + L"\\" + name + L", " + std::to_wstring(zip.entries.size()) + L" files, " + std::to_wstring(zip.data.size()) + L" bytes");
    Tell((where == desktop ? T(L"Журналы собраны в архив на рабочем столе:\n", L"The logs are in an archive on the desktop:\n")
                           : T(L"Журналы собраны в архив в папке установки:\n", L"The logs are in an archive in the install folder:\n")) + name +
         (played ? L"" : T(L"\n\nЖурнала самой игры в нём нет: игра с модом ещё не запускалась.", L"\n\nIt has no log of the game itself: the game was not started with the mod yet.")) +
         T(L"\n\nВнутри записи мода и эмулятора за последние запуски, настройки эмулятора и сведения об установке. Ваше имя пользователя Windows из путей убрано. Архив никуда не отправлен: приложите его сами к описанию ошибки.\n\nОписание можно оставить здесь: ",
           L"\n\nInside: the records of the mod and the emulator for the last starts, the emulator settings and a description of the installation. Your Windows user name is taken out of the paths. The archive was not sent anywhere: attach it to your problem report yourself.\n\nReports are welcome here: ") +
         ISSUES_URL);
    return 0;
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {
    g_ru = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_RUSSIAN;
    int argc = 0;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    for (int i = 1; i < argc; ++i) {
        std::wstring a = argv[i];
        if (_wcsicmp(a.c_str(), L"/auto") == 0) g_auto = true;
        else if (_wcsicmp(a.c_str(), L"/uninstall") == 0) g_uninstall = true;
        else if (_wcsicmp(a.c_str(), L"/nodesktop") == 0) g_noDesktop = true;
        else if (_wcsicmp(a.c_str(), L"/logs") == 0) g_logs = true;
        else if (_wcsnicmp(a.c_str(), L"/out:", 5) == 0) g_outArg = Trim(a.substr(5));
        else if (_wcsnicmp(a.c_str(), L"/root:", 6) == 0) g_rootArg = Trim(a.substr(6));
        else if (_wcsnicmp(a.c_str(), L"/bios:", 6) == 0) g_biosArg = Trim(a.substr(6));
        else if (_wcsnicmp(a.c_str(), L"/iso:", 5) == 0) g_isoArg = Trim(a.substr(5));
    }
    LocalFree(argv);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    SYSTEMTIME st;
    GetLocalTime(&st);
    wchar_t stamp[64];
    swprintf_s(stamp, L"%04d-%02d-%02d %02d:%02d:%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    Log(std::wstring(MOD_TITLE) + L" setup " MOD_VERSION L" " + stamp + (g_auto ? L" auto" : L"") + (g_uninstall ? L" uninstall" : L""));

    // Where it is: the command line, the registry of an earlier install, the folder this setup copy sits in.
    std::wstring root = g_rootArg;
    if (root.empty()) root = Trim(RegString(HKEY_CURRENT_USER, REG_KEY, L"InstallDir"));
    if (root.empty() || !Installed(root)) {
        wchar_t self[MAX_PATH * 2];
        GetModuleFileNameW(nullptr, self, MAX_PATH * 2);
        if (Installed(Parent(self))) root = Parent(self);
    }
    int code = 1;
    if (g_logs) {
        code = CollectLogs(root);
        CoUninitialize();
        return code;
    }
    if (Installed(root)) {
        Log(L"installed in " + root);
        int r = g_uninstall ? IDNO
                            : Ask(T(L"Мод ", L"") + MOD_TITLE + T(L" уже установлен в папке:\n", L" is already installed in the folder:\n") + root +
                                      T(L"\n\nДа: обновить мод (сохранения не тронутся).\nНет: собрать журналы для сообщения об ошибке или удалить мод.\nОтмена: выйти.",
                                        L"\n\nYes: update the mod (saves stay).\nNo: collect the logs for a problem report, or remove the mod.\nCancel: quit."),
                                  MB_YESNOCANCEL | MB_ICONQUESTION, IDYES);
        if (r == IDNO && !g_uninstall) {
            int what = Ask(T(L"Что сделать?\n\nДа: собрать журналы мода в архив на рабочем столе.\nНет: удалить мод.\nОтмена: выйти.",
                             L"What to do?\n\nYes: collect the mod's logs into an archive on the desktop.\nNo: remove the mod.\nCancel: quit."),
                           MB_YESNOCANCEL | MB_ICONQUESTION, IDYES);
            if (what == IDYES) {
                code = CollectLogs(root);
                WriteLog(root);
                CoUninitialize();
                return code;
            }
            if (what != IDNO) r = IDCANCEL;
        }
        // The logs can be read while the game runs; its files can not be replaced or removed.
        while (r != IDCANCEL && RunningHere(root))
            if (Ask(T(L"Игра с модом сейчас запущена. Закройте эмулятор и нажмите «Повторить».", L"The game with the mod is running. Close the emulator and press Retry."),
                    MB_RETRYCANCEL | MB_ICONWARNING, IDCANCEL) != IDRETRY)
                r = IDCANCEL;
        if (r == IDNO) {
            if (!g_auto &&
                Ask(T(L"Удалить ", L"Remove ") + MOD_TITLE + T(L" из папки ", L" from the folder ") + root + L"?", MB_YESNO | MB_ICONQUESTION, IDYES) != IDYES)
                code = 1;
            else code = Uninstall(root);
        } else if (r == IDYES) {
            std::wstring iso = RegString(HKEY_CURRENT_USER, REG_KEY, L"DiscImage");
            if (!FileExists(iso)) iso.clear();
            code = Install(root, true, iso);
        }
    } else if (g_uninstall) {
        Tell(T(L"Мод не установлен, удалять нечего.", L"The mod is not installed; nothing to remove."));
    } else {
        if (root.empty()) root = DEFAULT_ROOT;
        int r = g_rootArg.empty()
                    ? Ask(T(L"Установить игру с модом доступности в папку:\n", L"Install the game with the access mod into the folder:\n") + root +
                              T(L"\n\nТуда встанет отдельная копия эмулятора PCSX2 с настройками для мода, около 150 мегабайт. Ваш собственный эмулятор и его сохранения не тронутся.\n\nДа: установить сюда.\nНет: выбрать другую папку.\nОтмена: выйти.",
                                L"\n\nA separate copy of the PCSX2 emulator with the mod's settings goes there, about 150 MB. Your own emulator and its saves are untouched.\n\nYes: install here.\nNo: choose another folder.\nCancel: quit."),
                          MB_YESNOCANCEL | MB_ICONQUESTION, IDYES)
                    : IDYES;
        if (r == IDNO) {
            std::wstring pick;
            if (PickFolder(T(L"Папка для игры с модом", L"Folder for the game with the mod"), pick)) {
                // A new folder inside the chosen one unless it is empty.
                WIN32_FIND_DATAW fd;
                HANDLE h = FindFirstFileW((pick + L"\\*").c_str(), &fd);
                bool empty = true;
                if (h != INVALID_HANDLE_VALUE) {
                    do { std::wstring n = fd.cFileName; if (n != L"." && n != L"..") empty = false; } while (empty && FindNextFileW(h, &fd));
                    FindClose(h);
                }
                root = empty ? Trim(pick) : Trim(pick) + L"\\ThirdAgeAccess";
                r = IDYES;
            } else r = IDCANCEL;
        }
        if (r == IDYES) {
            Log(L"install into " + root);
            code = Install(root, false, L"");
        } else Tell(Cancelled());
    }
    WriteLog(root);
    CoUninitialize();
    return code;
}
