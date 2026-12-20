#include "DynamicModules.h"

#include "Log.h"
#include "ModulesScriptLoader.h"
#include "ServerTraceTest.h"
#include "McmModuleInfo.h"
#include "McmGate.h"
#include "Mcm/McmExtensions.h"
#include "Mcm/McmSwap.h"
#include "abi_layout.h"
#include "McmAbi.h"
#include "revision.h"
#include "ScriptMgr.h"

#if defined(_WIN32)
#include <windows.h>
#else
#include <dlfcn.h>
#include <dirent.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <cstring>
#include <string>
#include <vector>
#include <set>
#include <map>

#ifndef MCM_ENABLED_MODULES
#define MCM_ENABLED_MODULES ""
#endif
#ifndef MCM_DYNAMIC_MODULES
#define MCM_DYNAMIC_MODULES ""
#endif

#ifndef MCM_DYNAMIC_MODULES_INSTALL_DIR
#define MCM_DYNAMIC_MODULES_INSTALL_DIR ""
#endif

namespace
{
#if defined(_WIN32)
    typedef HMODULE ModuleHandle;
    ModuleHandle OpenLibrary(char const* path) { return LoadLibraryA(path); }
    void* FindSymbol(ModuleHandle handle, char const* name) { return reinterpret_cast<void*>(GetProcAddress(handle, name)); }
    void CloseLibrary(ModuleHandle handle) { FreeLibrary(handle); }
#else
    typedef void* ModuleHandle;
    ModuleHandle OpenLibrary(char const* path) { return dlopen(path, RTLD_NOW | RTLD_GLOBAL); }
    void* FindSymbol(ModuleHandle handle, char const* name) { return dlsym(handle, name); }
    void CloseLibrary(ModuleHandle handle) { dlclose(handle); }
#endif

    typedef void (*ModuleScriptLoaderFunction)();

    struct LoadedModule
    {
        std::string path;
        ModuleHandle handle;
        std::string name;
        ModuleScriptLoaderFunction addScripts;
        bool scriptsAdded;
        // runtime swap: the file the library was opened from (a copy, so that the module file itself is never held open and can
        // be replaced), whether it registers extensions (sealed after start-up: only a restart takes them out), and whether it
        // was unloaded (its library stays loaded: live objects hold code in it)
        std::string openedFrom;
        bool hasExtensions;
        bool retired;
    };

    // true while `module load` runs: the scope of the registering module is the caller's
    bool g_runtimeLoad = false;

    struct ModuleScope
    {
        explicit ModuleScope(std::string const& name) : active(!g_runtimeLoad)
        {
            if (active)
                sScriptMgr.BeginModuleScope(name.c_str());
        }
        ~ModuleScope()
        {
            if (active)
                sScriptMgr.EndModuleScope();
        }
        bool active;
    };

    std::vector<LoadedModule>& LoadedModules()
    {
        static std::vector<LoadedModule> loadedModules;
        return loadedModules;
    }

    std::vector<std::string> SplitCommaSeparated(std::string const& value)
    {
        std::vector<std::string> result;
        std::string::size_type start = 0;

        while (start <= value.size())
        {
            std::string::size_type end = value.find(',', start);
            std::string item = value.substr(start, end == std::string::npos ? std::string::npos : end - start);
            if (!item.empty())
                result.push_back(item);

            if (end == std::string::npos)
                break;

            start = end + 1;
        }

        return result;
    }

    std::vector<std::string> GetDynamicModuleNames()
    {
        return SplitCommaSeparated(MCM_DYNAMIC_MODULES);
    }

    char const* SharedLibraryPrefix()
    {
#if defined(_WIN32)
        return "";
#else
        return "lib";
#endif
    }

    char const* SharedLibraryExtension()
    {
#if defined(_WIN32)
        return ".dll";
#elif defined(__APPLE__)
        return ".dylib";
#else
        return ".so";
#endif
    }

    std::vector<std::string> GetModuleSearchDirectories()
    {
        std::vector<std::string> directories;

        if (std::strlen(MCM_DYNAMIC_MODULES_INSTALL_DIR))
            directories.push_back(MCM_DYNAMIC_MODULES_INSTALL_DIR);

        directories.push_back("modules");
        directories.push_back("lib/modules");
        directories.push_back("../lib/modules");

        return directories;
    }

    std::vector<std::string> GetModuleCandidatePaths(std::string const& moduleName)
    {
        std::vector<std::string> candidates;
        std::string const libraryName = std::string(SharedLibraryPrefix()) + moduleName + SharedLibraryExtension();

        for (std::string const& directory : GetModuleSearchDirectories())
            candidates.push_back(directory + "/" + libraryName);

        candidates.push_back(libraryName);
        return candidates;
    }

    void* ResolveRequiredSymbol(ModuleHandle handle, char const* symbolName, std::string const& modulePath)
    {
        void* symbol = FindSymbol(handle, symbolName);
        if (!symbol)
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Dynamic module %s is missing required symbol %s.", modulePath.c_str(), symbolName);

        return symbol;
    }

    McmCoreIdentity CoreIdentity()
    {
        return {MCM_CORE_FAMILY, McmToolchainTag(), MCM_API_MAJOR, MCM_API_MINOR, McmAbiStrict(), McmHasCapability};
    }

    // The verdict as a sentence for the log.
    std::string DescribeVerdict(McmGateVerdict const& v, McmModuleInfo const* info)
    {
        std::string const d = v.detail;
        switch (v.code)
        {
            case MCM_GATE_NO_INFO: return "no MCM identity section: not an MCM module, or built before the gate; rebuild it";
            case MCM_GATE_BAD_MAGIC: return "the identity section is not an MCM identity; rebuild the module";
            case MCM_GATE_BAD_FORMAT: return "identity format " + std::to_string(info->format_version) + ", this core reads " + std::to_string(MCM_INFO_FORMAT) + ": rebuild the module or update the core";
            case MCM_GATE_BAD_SIZE: return "identity section has the wrong size; rebuild the module";
            case MCM_GATE_MALFORMED: return "identity is malformed (unterminated text or required minor above built minor); rebuild the module";
            case MCM_GATE_NAME: return "identity names the module " + d;
            case MCM_GATE_FAMILY: return "built for core family " + d + ", this core is " MCM_CORE_FAMILY;
            case MCM_GATE_TOOLCHAIN: return "built with toolchain " + d + ", this core is " + McmToolchainTag();
            case MCM_GATE_API_MAJOR: return "built for MCM API " + std::to_string(info->api_major) + ".x, this core is " + std::to_string(MCM_API_MAJOR) + "." + std::to_string(MCM_API_MINOR) + ": rebuild the module";
            case MCM_GATE_STRICT: return "layout fingerprint differs although the API major is equal: the core or the module was built from changed headers";
            case MCM_GATE_NEED_NEWER_CORE: return "needs MCM API " + std::to_string(info->api_major) + "." + std::to_string(info->api_minor_required) + ", this core has " + std::to_string(MCM_API_MAJOR) + "." + std::to_string(MCM_API_MINOR) + ": update the core";
            case MCM_GATE_FLAGS: return "has a must-understand flag this core does not know; update the core";
            case MCM_GATE_CAPABILITY: return "needs the capability " + d + ", this core does not have it";
            default: return "ok";
        }
    }

    // the MCM API minor each module file was built against, by lower-case module name (set by the gate)
    std::map<std::string, unsigned>& BuiltMinors() { static std::map<std::string, unsigned> m; return m; }

    std::string LowerCase(std::string value)
    {
        for (char& c : value)
            c = char(std::tolower(static_cast<unsigned char>(c)));
        return value;
    }

    // bytes = what the file's identity section held. Returns false with the reason in why.
    bool GateFromFile(std::string const& moduleName, McmModuleInfo const* info, std::size_t bytes, std::string& why)
    {
        McmGateVerdict const v = McmGateDecide(info, bytes, moduleName.c_str(), CoreIdentity());
        if (v.code == MCM_GATE_OK)
        {
            BuiltMinors()[LowerCase(moduleName)] = info->api_minor_built;
            if (std::strlen(info->module_version))
                sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "MCM module %s: version %s, API %u.%u.", moduleName.c_str(), info->module_version, (unsigned)info->api_major, (unsigned)info->api_minor_built);
            return true;
        }
        why = std::string(McmGateCodeName(v.code)) + ": " + DescribeVerdict(v, info);
        return false;
    }

    bool ValidateModule(std::string const& moduleName, std::string const& modulePath, ModuleHandle handle,
                        ModuleScriptLoaderFunction& addScripts)
    {
        addScripts = reinterpret_cast<ModuleScriptLoaderFunction>(ResolveRequiredSymbol(handle, "AddModulesScripts", modulePath));
        if (!addScripts)
            return false;

        return true;
    }

#ifdef _WIN32
    // The gate runs on the identity section of the FILE, before the library is loaded: the system loader would run the module's
    // static initializers and DllMain first. This reads the file as a PE image (nothing is loaded, no code runs), applies the
    // gate to the identity section, and refuses, naming the symbols, when the module imports something mangosd.exe does not export.
    // The system loader stays the final judge of the imports; this only moves the commonest refusal in front of any module code.
    bool PreLoadCheck(std::string const& moduleName, std::string const& path, std::string& why)
    {
        // fails closed: a file the gate cannot read and judge is refused, never handed to the loader unseen
        std::ifstream in(path, std::ios::binary);
        if (!in)
        {
            why = "the file cannot be read";
            return false;
        }
        std::vector<char> file((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        auto const at = [&](size_t off, size_t len) { return off <= file.size() && len <= file.size() - off; };
        if (!at(0, sizeof(IMAGE_DOS_HEADER)))
        {
            why = "not a PE image (file too short)";
            return false;
        }
        auto const* dos = reinterpret_cast<IMAGE_DOS_HEADER const*>(file.data());
        if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < 0 || !at(size_t(dos->e_lfanew), sizeof(IMAGE_NT_HEADERS64)))
        {
            why = "not a PE image";
            return false;
        }
        auto const* nt = reinterpret_cast<IMAGE_NT_HEADERS64 const*>(file.data() + dos->e_lfanew);
        if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC)
        {
            why = "not a 64-bit PE image";
            return false;
        }
        auto const* sections = IMAGE_FIRST_SECTION(nt);
        unsigned const sectionCount = nt->FileHeader.NumberOfSections;
        size_t const sectionsOff = size_t(dos->e_lfanew) + offsetof(IMAGE_NT_HEADERS64, OptionalHeader) + nt->FileHeader.SizeOfOptionalHeader;
        if (!at(sectionsOff, size_t(sectionCount) * sizeof(IMAGE_SECTION_HEADER)))
        {
            why = "malformed PE image (section table outside the file)";
            return false;
        }
        // RVA -> pointer into the file buffer and the bytes readable from there inside the same section's raw data
        // (nullptr when outside any section's raw data or the file)
        auto const span = [&](DWORD r, size_t& avail) -> char const*
        {
            for (unsigned i = 0; i < sectionCount; ++i)
            {
                DWORD const va = sections[i].VirtualAddress;
                if (r < va || r - va >= sections[i].SizeOfRawData)
                    continue;
                size_t const off = size_t(sections[i].PointerToRawData) + (r - va);
                if (off >= file.size())
                    return nullptr;
                avail = std::min<size_t>(sections[i].SizeOfRawData - (r - va), file.size() - off);
                return file.data() + off;
            }
            return nullptr;
        };
        // len bytes at an RVA, all inside the file
        auto const rva = [&](DWORD r, size_t len) -> char const*
        {
            size_t avail = 0;
            char const* p = span(r, avail);
            return p && avail >= len ? p : nullptr;
        };
        // a NUL-terminated string at an RVA, terminated inside the file
        auto const cstr = [&](DWORD r) -> char const*
        {
            size_t avail = 0;
            char const* p = span(r, avail);
            return p && std::memchr(p, 0, avail) ? p : nullptr;
        };

        // the identity section: read from the file, decided before anything of the module can run
        {
            McmModuleInfo info;
            std::memset(&info, 0, sizeof(info));
            std::size_t bytes = 0;
            for (unsigned i = 0; i < sectionCount; ++i)
                if (std::strncmp(reinterpret_cast<char const*>(sections[i].Name), MCM_INFO_SECTION_PE, 8) == 0)
                {
                    std::size_t const avail = std::min<std::size_t>(sections[i].SizeOfRawData, sections[i].Misc.VirtualSize ? sections[i].Misc.VirtualSize : sections[i].SizeOfRawData);
                    if (at(sections[i].PointerToRawData, avail))
                    {
                        bytes = std::min<std::size_t>(avail, sizeof(info));
                        std::memcpy(&info, file.data() + sections[i].PointerToRawData, bytes);
                    }
                    break;
                }
            if (!GateFromFile(moduleName, &info, bytes, why))
                return false;
        }

        // the imports from the host executable
        char hostPath[MAX_PATH] = {};
        GetModuleFileNameA(nullptr, hostPath, MAX_PATH);
        std::string host = hostPath;
        host = host.substr(host.find_last_of("\\/") + 1);
        HMODULE const hostModule = GetModuleHandleA(nullptr);
        std::vector<std::string> missing;
        size_t missingTotal = 0;
        IMAGE_DATA_DIRECTORY const& imp = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
        bool malformed = false;
        if (imp.VirtualAddress)
            for (DWORD dRva = imp.VirtualAddress; !malformed; dRva += sizeof(IMAGE_IMPORT_DESCRIPTOR))
            {
                auto const* d = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR const*>(rva(dRva, sizeof(IMAGE_IMPORT_DESCRIPTOR)));
                if (!d)
                {
                    malformed = true;
                    break;
                }
                if (!d->Name)
                    break;
                char const* dllName = cstr(d->Name);
                if (!dllName)
                {
                    malformed = true;
                    break;
                }
                if (_stricmp(dllName, host.c_str()) != 0)
                    continue;
                DWORD const thunkRva = d->OriginalFirstThunk ? d->OriginalFirstThunk : d->FirstThunk;
                for (DWORD tRva = thunkRva; ; tRva += sizeof(IMAGE_THUNK_DATA64))
                {
                    auto const* th = reinterpret_cast<IMAGE_THUNK_DATA64 const*>(rva(tRva, sizeof(IMAGE_THUNK_DATA64)));
                    if (!th)
                    {
                        malformed = true;
                        break;
                    }
                    if (!th->u1.AddressOfData)
                        break;
                    if (IMAGE_SNAP_BY_ORDINAL64(th->u1.Ordinal))
                    {
                        if (!GetProcAddress(hostModule, MAKEINTRESOURCEA(IMAGE_ORDINAL64(th->u1.Ordinal))))
                            { ++missingTotal; if (missing.size() < 8) missing.push_back("#" + std::to_string(IMAGE_ORDINAL64(th->u1.Ordinal))); }
                        continue;
                    }
                    // IMAGE_IMPORT_BY_NAME: a 2-byte hint, then the name
                    char const* importName = cstr(DWORD(th->u1.AddressOfData) + sizeof(WORD));
                    if (!importName)
                    {
                        malformed = true;
                        break;
                    }
                    if (!GetProcAddress(hostModule, importName))
                    {
                        ++missingTotal;
                        if (missing.size() < 8)
                            missing.push_back(importName);
                    }
                }
            }
        if (malformed)
        {
            why = "malformed PE image (import table outside the file)";
            return false;
        }
        if (missingTotal)
        {
            why = std::to_string(missingTotal) + " import(s) from " + host + " it does not export, e.g.";
            for (std::string const& m : missing)
                why += "\n    " + m;
            return false;
        }
        return true;
    }
#else
    // The same for an ELF library: the identity section "mcminfo" is read from the file; nothing is loaded.
    bool PreLoadCheck(std::string const& moduleName, std::string const& path, std::string& why)
    {
        std::ifstream in(path, std::ios::binary);
        if (!in)
        {
            why = "the file cannot be read";
            return false;
        }
        std::vector<char> file((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        auto const at = [&](std::uint64_t off, std::uint64_t len) { return off <= file.size() && len <= file.size() - off; };
        if (!at(0, 64) || std::memcmp(file.data(), "" "ELF", 6) != 0)
        {
            why = "not a 64-bit little-endian ELF image";
            return false;
        }
        auto const rd = [&](std::uint64_t off, int n) { std::uint64_t v = 0; std::memcpy(&v, file.data() + off, n); return v; };
        std::uint64_t const shoff = rd(0x28, 8), shentsize = rd(0x3A, 2), shnum = rd(0x3C, 2), shstrndx = rd(0x3E, 2);
        McmModuleInfo info;
        std::memset(&info, 0, sizeof(info));
        std::size_t bytes = 0;
        if (shentsize >= 0x40 && shstrndx < shnum && at(shoff, shnum * shentsize))
        {
            std::uint64_t const strOff = rd(shoff + shstrndx * shentsize + 0x18, 8), strSize = rd(shoff + shstrndx * shentsize + 0x20, 8);
            if (at(strOff, strSize))
                for (std::uint64_t i = 0; i < shnum; ++i)
                {
                    std::uint64_t const base = shoff + i * shentsize, nameOff = rd(base, 4), off = rd(base + 0x18, 8), size = rd(base + 0x20, 8);
                    if (nameOff < strSize && std::strncmp(file.data() + strOff + nameOff, MCM_INFO_SECTION_ELF, strSize - nameOff) == 0 && at(off, size))
                    {
                        bytes = static_cast<std::size_t>(std::min<std::uint64_t>(size, sizeof(info)));
                        std::memcpy(&info, file.data() + off, bytes);
                        break;
                    }
                }
        }
        return GateFromFile(moduleName, &info, bytes, why);
    }
#endif

    // A module name becomes part of a file name: letters, digits, '_', '-', '.' only, and no ".."
    bool ValidModuleName(std::string const& name)
    {
        if (name.empty() || name.find("..") != std::string::npos)
            return false;
        for (char c : name)
            if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-' || c == '.'))
                return false;
        return true;
    }

    // A library is opened from a copy of its file, never from the file itself: a loaded library cannot be replaced on Windows,
    // and a second dlopen of the same path returns the old library on Linux. The copy sits in the same directory, so what the
    // library imports is found the same way. Returns "" when the copy cannot be made.
    // FNV-1a over the file: tells two copies of one build from two builds
    unsigned long long FileChecksum(std::string const& path)
    {
        std::ifstream in(path.c_str(), std::ios::binary);
        unsigned long long hash = 1469598103934665603ULL;
        char buffer[65536];
        while (in.read(buffer, sizeof(buffer)) || in.gcount() > 0)
            for (std::streamsize i = 0; i < in.gcount(); ++i)
                hash = (hash ^ static_cast<unsigned char>(buffer[i])) * 1099511628211ULL;
        return hash;
    }

    std::string MakeSwapCopy(std::string const& modulePath)
    {
        static unsigned counter = 0;
        std::string::size_type const dot = modulePath.find_last_of('.');
        std::string::size_type const slash = modulePath.find_last_of("\\/");
        if (dot == std::string::npos || (slash != std::string::npos && dot < slash))
            return std::string();
#if defined(_WIN32)
        unsigned long const pid = GetCurrentProcessId();
#else
        unsigned long const pid = static_cast<unsigned long>(getpid());
#endif
        std::string const copy = modulePath.substr(0, dot) + ".swap" + std::to_string(pid) + "_" + std::to_string(++counter) + modulePath.substr(dot);
#if defined(_WIN32)
        if (!CopyFileA(modulePath.c_str(), copy.c_str(), FALSE))
            return std::string();
#else
        std::ifstream in(modulePath, std::ios::binary);
        std::ofstream out(copy, std::ios::binary | std::ios::trunc);
        if (!in || !out)
            return std::string();
        out << in.rdbuf();
        out.close();
        if (!out)
            return std::string();
#endif
        return copy;
    }

    void RemoveFile(std::string const& path)
    {
#if defined(_WIN32)
        DeleteFileA(path.c_str());
#else
        unlink(path.c_str());
#endif
    }

    // At start-up the copies an earlier run left behind are removed (a copy a running process still holds stays: the removal fails).
    void RemoveStaleSwapCopies()
    {
        static bool done = false;
        if (done)
            return;
        done = true;
        // exactly "<name>.swap<digits>_<digits><extension>": a module that has ".swap" in its own name is not a copy
        auto const stale = [](std::string const& file)
        {
            size_t const ext = std::strlen(SharedLibraryExtension());
            if (file.size() <= ext || file.compare(file.size() - ext, std::string::npos, SharedLibraryExtension()) != 0)
                return false;
            std::string const body = file.substr(0, file.size() - ext);
            size_t const mark = body.rfind(".swap");
            if (mark == std::string::npos)
                return false;
            size_t i = mark + 5, digits = 0;
            while (i < body.size() && std::isdigit(static_cast<unsigned char>(body[i]))) { ++i; ++digits; }
            if (!digits || i >= body.size() || body[i] != '_')
                return false;
            for (++i, digits = 0; i < body.size() && std::isdigit(static_cast<unsigned char>(body[i])); ++i)
                ++digits;
            return digits > 0 && i == body.size();
        };
        for (std::string const& directory : GetModuleSearchDirectories())
        {
#if defined(_WIN32)
            WIN32_FIND_DATAA found;
            HANDLE const find = FindFirstFileA((directory + "/*.swap*").c_str(), &found);
            if (find == INVALID_HANDLE_VALUE)
                continue;
            do
            {
                if (stale(found.cFileName))
                    DeleteFileA((directory + "/" + found.cFileName).c_str());
            } while (FindNextFileA(find, &found));
            FindClose(find);
#else
            if (DIR* const dir = opendir(directory.c_str()))
            {
                while (dirent* const entry = readdir(dir))
                    if (stale(entry->d_name))
                        unlink((directory + "/" + entry->d_name).c_str());
                closedir(dir);
            }
#endif
        }
    }

    bool LoadDynamicModule(std::string const& moduleName, bool addScriptsNow)
    {
        if (!ValidModuleName(moduleName))
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM module name '%s' refused: letters, digits, '_', '-' and '.' only.", moduleName.c_str());
            return false;
        }

        for (LoadedModule& m : LoadedModules())
            if (LowerCase(m.name) == LowerCase(moduleName) && !m.retired)
            {
                if (addScriptsNow && !m.scriptsAdded)
                {
                    m.scriptsAdded = true;
                    ModuleScope scope(moduleName);
                    m.addScripts();
                    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "Loaded dynamic module %s from %s.", moduleName.c_str(), m.path.c_str());
                }
                return true;
            }

        for (std::string const& modulePath : GetModuleCandidatePaths(moduleName))
        {
            std::string openFrom = modulePath;
            {
                std::string why;
#ifdef _WIN32
                if (GetFileAttributesA(modulePath.c_str()) == INVALID_FILE_ATTRIBUTES)
                    continue;
#else
                if (!std::ifstream(modulePath, std::ios::binary))
                    continue;
#endif
                // the gate judges the copy that is then opened, so the file cannot change between the two
                std::string const copy = MakeSwapCopy(modulePath);
                if (!copy.empty())
                    openFrom = copy;
                else
                    sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM module %s: its file could not be copied; it is opened in place and cannot be replaced while the server runs.", moduleName.c_str());
                if (!PreLoadCheck(moduleName, openFrom, why))
                {
                    if (!copy.empty())
                        RemoveFile(copy);
                    sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM module %s: refused before loading (nothing of it ran): %s", moduleName.c_str(), why.c_str());
                    return false;
                }
                // A module built before API 1.74 may have its script registration compiled in: a runtime load of it could not be taken
                // back out (RuntimeCloseModule refuses it). The gate has just read its identity from the file, so it is refused here,
                // before the library is opened and any static initializer or DllMain of it runs.
                if (g_runtimeLoad)
                {
                    auto const built = BuiltMinors().find(LowerCase(moduleName));
                    if (built != BuiltMinors().end() && built->second < 74)
                    {
                        if (!copy.empty())
                            RemoveFile(copy);
                        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM module %s was built for API 1.%u, before the runtime swap (1.74): it is not loaded while the server runs (nothing of it ran); rebuild it.", moduleName.c_str(), built->second);
                        return false;
                    }
                }
            }
            ModuleHandle handle = OpenLibrary(openFrom.c_str());
            if (!handle)
            {
                if (openFrom != modulePath)
                    RemoveFile(openFrom);
                continue;
            }

            ModuleScriptLoaderFunction addScripts = nullptr;
            if (!ValidateModule(moduleName, modulePath, handle, addScripts))
            {
                CloseLibrary(handle);
                if (openFrom != modulePath)
                    RemoveFile(openFrom);
                return false;
            }

            // MCM: an optional early entry registers the module's extensions (script commands, conditions, row translators, target types,
            // flags, loaders) before the world tables are read; AddModulesScripts follows later with the script objects.
            ModuleScriptLoaderFunction const registerExtensions = reinterpret_cast<ModuleScriptLoaderFunction>(FindSymbol(handle, "McmRegisterExtensions"));
            if (registerExtensions && g_runtimeLoad)
            {
                // the registries are sealed once the world runs: this module needs a restart
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM module %s registers extensions (script commands, conditions, translators...), which are taken only at start-up: it is not loaded while the server runs.", moduleName.c_str());
                CloseLibrary(handle);
                if (openFrom != modulePath)
                    RemoveFile(openFrom);
                return false;
            }
            if (registerExtensions)
            {
                mcm_swap::ExtensionScopeGuard extScope(LowerCase(moduleName).c_str());
                registerExtensions();
            }
            McmNoteModuleBuild(moduleName.c_str(), FileChecksum(openFrom));
            LoadedModules().push_back({modulePath, handle, moduleName, addScripts, false, openFrom, registerExtensions != nullptr, false});
            if (addScriptsNow)
            {
                LoadedModules().back().scriptsAdded = true;
                {
                    ModuleScope scope(moduleName);
                    addScripts();
                }
                sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "Loaded dynamic module %s from %s.", moduleName.c_str(), modulePath.c_str());
            }
            return true;
        }

        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Could not load dynamic module %s from configured module directories.", moduleName.c_str());
        return false;
    }
}

namespace
{
    // `module load`: the module's file is read again (a replaced file is the new code), gated, copied, opened, its scripts registered
    bool RuntimeOpenModule(char const* moduleName)
    {
        if (std::strstr(McmToolchainTag(), "-mt"))
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: this core is built with the static CRT (%s): dynamic modules are not loaded.", McmToolchainTag());
            return false;
        }
        g_runtimeLoad = true;
        bool const ok = LoadDynamicModule(moduleName, true);
        g_runtimeLoad = false;
        return ok;
    }

    // `module unload`: the library stays loaded (a live creature's AI or an instance's data holds code in it, a library cannot be
    // freed under them), but its file is free: it was opened from a copy. A module with extensions is refused.
    bool RuntimeCloseModule(char const* moduleName)
    {
        for (LoadedModule& m : LoadedModules())
            if (LowerCase(m.name) == LowerCase(moduleName) && !m.retired)
            {
                if (m.hasExtensions)
                {
                    sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM module %s registers extensions (script commands, conditions, translators...): only a restart takes them out.", moduleName);
                    return false;
                }
                // A module built before API 1.74 may have its script registration compiled in: the core cannot tell what it
                // registered, so a second load would register everything twice.
                auto const built = BuiltMinors().find(LowerCase(m.name));
                if (built != BuiltMinors().end() && built->second < 74)
                {
                    sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM module %s was built for API 1.%u, before the runtime swap (1.74): rebuild it, then it can be unloaded.", moduleName, built->second);
                    return false;
                }
                m.retired = true;
                m.scriptsAdded = false;
                sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "MCM module %s retired (unloaded, or a rejected load rolled back); its library stays in memory until the server stops, its file %s can be replaced.", moduleName, m.path.c_str());
                return true;
            }
        return true;                                        // not a dynamic module of this server: only its scripts go
    }
}

void AddConfiguredModulesScripts()
{
    RemoveStaleSwapCopies();
    sScriptMgr.SetModuleSwapper(&RuntimeOpenModule, &RuntimeCloseModule);
    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "%s", McmAbiLayout());
    AddModulesScripts();

    // A core on the static CRT cannot share heap, locale or exceptions with a module library: no dynamic module is loaded.
    if (std::strstr(McmToolchainTag(), "-mt") && !GetDynamicModuleNames().empty())
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM: this core is built with the static CRT (%s): dynamic modules are not loaded.", McmToolchainTag());
        ServerTrace::NoteModules(MCM_ENABLED_MODULES, MCM_DYNAMIC_MODULES, {});
        return;
    }

    std::vector<std::string> const moduleNames = GetDynamicModuleNames();
    std::vector<std::string> loaded;
    for (std::string const& moduleName : moduleNames)
        if (LoadDynamicModule(moduleName, true))
            loaded.push_back(moduleName);

    // what .trace state reports as the modules (stored whatever the test gate says; prints nothing)
    ServerTrace::NoteModules(MCM_ENABLED_MODULES, MCM_DYNAMIC_MODULES, loaded);
}

// MCM: called by the world before the tables the extensions translate are read. Opens the dynamic modules and runs their optional
// McmRegisterExtensions entry; AddConfiguredModulesScripts later finishes them.
void LoadExtensionModules()
{
    RemoveStaleSwapCopies();
    if (std::strstr(McmToolchainTag(), "-mt"))
        return;                                             // AddConfiguredModulesScripts reports it
    for (std::string const& moduleName : GetDynamicModuleNames())
        LoadDynamicModule(moduleName, false);
}
