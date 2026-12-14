#include "DynamicModules.h"

#include "Log.h"
#include "ModulesScriptLoader.h"
#include "McmModuleInfo.h"
#include "abi_layout.h"
#include "McmAbi.h"
#include "revision.h"

#if defined(_WIN32)
#include <windows.h>
#else
#include <dlfcn.h>
#endif

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <cstring>
#include <string>
#include <vector>

#ifndef MCM_DYNAMIC_MODULES
#define MCM_DYNAMIC_MODULES ""
#endif

#ifndef MCM_MODULES_BUILD_DIRECTIVE
#define MCM_MODULES_BUILD_DIRECTIVE ""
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

    typedef char const* (*ModuleStringFunction)();
    typedef void (*ModuleScriptLoaderFunction)();

    struct LoadedModule
    {
        std::string path;
        ModuleHandle handle;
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

    bool ValidateModule(std::string const& moduleName, std::string const& modulePath, ModuleHandle handle,
                        ModuleScriptLoaderFunction& addScripts)
    {
        char const* const who = moduleName.c_str();

        // 2: no identity at all
        McmModuleInfoFn const getInfo = reinterpret_cast<McmModuleInfoFn>(FindSymbol(handle, "mcm_module_info"));
        if (!getInfo)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM module %s: no module info (built before MCM API 1.0), rebuild it. (%s)", who, modulePath.c_str());
            return false;
        }
        McmModuleInfo const* const info = getInfo();
        if (!info)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM module %s: mcm_module_info returned nothing, rebuild it.", who);
            return false;
        }

        // 3: the struct and the name. The first 8 bytes (struct_size .. flags) are in every version.
        std::size_t const kMinInfoSize = offsetof(McmModuleInfo, module_version) + sizeof(char const*);
        if (info->struct_size < kMinInfoSize || !info->name || moduleName != info->name)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM module %s: module info has size %u (this core reads at least %u) and name %s, expected %s: rebuild it.",
                          who, info->struct_size, (unsigned)kMinInfoSize, info->name ? info->name : "<null>", who);
            return false;
        }

        // 4: core family
        if (!info->core_family || std::strcmp(info->core_family, MCM_CORE_FAMILY) != 0)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM module %s: built for core family %s, this core is %s.", who, info->core_family ? info->core_family : "<null>", MCM_CORE_FAMILY);
            return false;
        }

        // 5: toolchain
        if (!info->toolchain || std::strcmp(info->toolchain, McmToolchainTag()) != 0)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM module %s: built with toolchain %s, this core is %s.", who, info->toolchain ? info->toolchain : "<null>", McmToolchainTag());
            return false;
        }

        // 6: API major
        if (info->api_major != MCM_API_MAJOR)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM module %s: built for MCM API %u.x, this core is %u.%u: rebuild the module.", who, (unsigned)info->api_major, (unsigned)MCM_API_MAJOR, (unsigned)MCM_API_MINOR);
            return false;
        }

        // 7: layout of the strict classes
        if (info->abi_strict != McmAbiStrict())
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM module %s: layout fingerprint differs (module %016llx, core %016llx) although the API major is equal: the core or the module was built from changed headers.",
                          who, (unsigned long long)info->abi_strict, (unsigned long long)McmAbiStrict());
            return false;
        }

        // 8: the lowest minor the module runs on
        if (info->api_minor_required > MCM_API_MINOR)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM module %s: needs MCM API %u.%u, this core has %u.%u: update the core.", who, (unsigned)info->api_major,
                          (unsigned)info->api_minor_required, (unsigned)MCM_API_MAJOR, (unsigned)MCM_API_MINOR);
            return false;
        }

        // 9: capabilities (read only when the struct is big enough to hold the field)
        if (info->struct_size >= offsetof(McmModuleInfo, required_caps) + sizeof(char const* const*) && info->required_caps)
            for (char const* const* cap = info->required_caps; *cap; ++cap)
                if (!McmHasCapability(*cap))
                {
                    sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM module %s: needs the capability %s, this core does not have it.", who, *cap);
                    return false;
                }

        // 10: map-local state (inactive until the multi-threaded core exists: this core runs one thread per map group)
        // 11: the tail layout is allowed to differ across minors
        if (info->abi_loose != McmAbiLoose())
            sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "MCM module %s: tail layout differs (expected across minors).", who);

        ModuleStringFunction getScriptModule = reinterpret_cast<ModuleStringFunction>(ResolveRequiredSymbol(handle, "GetScriptModule", modulePath));
        addScripts = reinterpret_cast<ModuleScriptLoaderFunction>(ResolveRequiredSymbol(handle, "AddModulesScripts", modulePath));
        ModuleStringFunction getBuildDirective = reinterpret_cast<ModuleStringFunction>(ResolveRequiredSymbol(handle, "GetModulesBuildDirective", modulePath));

        if (!getScriptModule || !addScripts || !getBuildDirective)
            return false;

        char const* scriptModule = getScriptModule();
        if (!scriptModule || moduleName != scriptModule)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Dynamic module %s reports module name %s, expected %s.",
                          modulePath.c_str(), scriptModule ? scriptModule : "<null>", moduleName.c_str());
            return false;
        }

        char const* buildDirective = getBuildDirective();
        if (!buildDirective || std::strcmp(buildDirective, MCM_MODULES_BUILD_DIRECTIVE) != 0)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Dynamic module %s build type mismatch: module=%s core=%s.",
                          modulePath.c_str(), buildDirective ? buildDirective : "<null>", MCM_MODULES_BUILD_DIRECTIVE);
            return false;
        }

        return true;
    }

#ifdef _WIN32
    // The gate (ValidateModule) runs after the system loader has bound the module's imports and run its static initializers and
    // DllMain: module code has executed before the gate can say no. This reads the file as a PE image (nothing is loaded, no code
    // runs) and refuses, naming the symbols, when the module imports something mangosd.exe does not export, or has no mcm_module_info.
    // The system loader stays the final judge; this only moves the commonest refusal in front of any module code.
    bool PreLoadCheck(std::string const& path, std::string& why)
    {
        std::ifstream in(path, std::ios::binary);
        if (!in)
            return true;                                    // not readable here: leave the verdict to the loader
        std::vector<char> file((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        auto const at = [&](size_t off, size_t len) { return off <= file.size() && len <= file.size() - off; };
        if (!at(0, sizeof(IMAGE_DOS_HEADER)))
            return true;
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
        if (!at(size_t(reinterpret_cast<char const*>(sections) - file.data()), sectionCount * sizeof(IMAGE_SECTION_HEADER)))
            return true;
        // RVA -> pointer into the file buffer (nullptr when outside any section's raw data)
        auto const rva = [&](DWORD r) -> char const*
        {
            for (unsigned i = 0; i < sectionCount; ++i)
            {
                DWORD const va = sections[i].VirtualAddress;
                DWORD const size = std::max(sections[i].Misc.VirtualSize, sections[i].SizeOfRawData);
                if (r >= va && r < va + size && r - va < sections[i].SizeOfRawData && at(sections[i].PointerToRawData + (r - va), 1))
                    return file.data() + sections[i].PointerToRawData + (r - va);
            }
            return nullptr;
        };
        auto const cstr = [&](DWORD r) -> char const* { return rva(r); };

        // the exports: mcm_module_info must be there
        bool hasInfo = false;
        IMAGE_DATA_DIRECTORY const& exp = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
        if (exp.VirtualAddress)
            if (auto const* ed = reinterpret_cast<IMAGE_EXPORT_DIRECTORY const*>(rva(exp.VirtualAddress)))
                if (auto const* names = reinterpret_cast<DWORD const*>(rva(ed->AddressOfNames)))
                    for (DWORD i = 0; i < ed->NumberOfNames && at(size_t(reinterpret_cast<char const*>(names + i) - file.data()), 4); ++i)
                        if (char const* n = cstr(names[i]))
                            if (std::strcmp(n, "mcm_module_info") == 0)
                                hasInfo = true;
        if (!hasInfo)
        {
            why = "no mcm_module_info export (not an MCM module, or built before the gate)";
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
        if (imp.VirtualAddress)
            for (auto const* d = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR const*>(rva(imp.VirtualAddress)); d && d->Name; ++d)
            {
                char const* dllName = cstr(d->Name);
                if (!dllName || _stricmp(dllName, host.c_str()) != 0)
                    continue;
                DWORD const thunkRva = d->OriginalFirstThunk ? d->OriginalFirstThunk : d->FirstThunk;
                for (auto const* th = reinterpret_cast<IMAGE_THUNK_DATA64 const*>(rva(thunkRva)); th && th->u1.AddressOfData; ++th)
                {
                    if (IMAGE_SNAP_BY_ORDINAL64(th->u1.Ordinal))
                    {
                        if (!GetProcAddress(hostModule, MAKEINTRESOURCEA(IMAGE_ORDINAL64(th->u1.Ordinal))))
                            { ++missingTotal; if (missing.size() < 8) missing.push_back("#" + std::to_string(IMAGE_ORDINAL64(th->u1.Ordinal))); }
                        continue;
                    }
                    auto const* byName = reinterpret_cast<IMAGE_IMPORT_BY_NAME const*>(rva(DWORD(th->u1.AddressOfData)));
                    if (byName && !GetProcAddress(hostModule, byName->Name))
                    {
                        ++missingTotal;
                        if (missing.size() < 8)
                            missing.push_back(byName->Name);
                    }
                }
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
#endif

    bool LoadDynamicModule(std::string const& moduleName)
    {
        for (std::string const& modulePath : GetModuleCandidatePaths(moduleName))
        {
#ifdef _WIN32
            {
                if (GetFileAttributesA(modulePath.c_str()) == INVALID_FILE_ATTRIBUTES)
                    continue;
                std::string why;
                if (!PreLoadCheck(modulePath, why))
                {
                    sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MCM module %s: refused before loading (nothing of it ran): %s", moduleName.c_str(), why.c_str());
                    return false;
                }
            }
#endif
            ModuleHandle handle = OpenLibrary(modulePath.c_str());
            if (!handle)
                continue;

            ModuleScriptLoaderFunction addScripts = nullptr;
            if (!ValidateModule(moduleName, modulePath, handle, addScripts))
            {
                CloseLibrary(handle);
                return false;
            }

            addScripts();
            LoadedModules().push_back({modulePath, handle});
            sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "Loaded dynamic module %s from %s.", moduleName.c_str(), modulePath.c_str());
            return true;
        }

        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Could not load dynamic module %s from configured module directories.", moduleName.c_str());
        return false;
    }
}

void AddConfiguredModulesScripts()
{
    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "%s", McmAbiLayout());
    AddModulesScripts();

    std::vector<std::string> const moduleNames = GetDynamicModuleNames();
    for (std::string const& moduleName : moduleNames)
        LoadDynamicModule(moduleName);
}
