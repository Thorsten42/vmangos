// MCM: the module identity the loader checks (MC4, variant E). Included by the core and by the generated module loader
// (modules/ModulesLoader.cpp.in.cmake), so both sides see one definition. Plain data, no game header: it may be included
// anywhere. The rules for changing it are in MCM-ADAPTER.md, "ABI contract".
#ifndef MANGOS_MCM_MODULE_INFO_H
#define MANGOS_MCM_MODULE_INFO_H

#include <cstdint>

#define MCM_API_MAJOR 1                 // layout epoch + breaking API changes: modules are rebuilt when it rises
#define MCM_API_MINOR 0                 // additive: new exports, hook ids, capabilities: modules keep running
#define MCM_CORE_FAMILY "vmangos-1.12"       // one string per core family (a port gets its own)

// McmModuleInfo::flags
#define MCM_MODULE_MAP_LOCAL_STATE 0x0001   // the module keeps no mutable global state (needed by a multi-threaded-map core)

#if defined(_WIN32)
#  define MCM_MODULE_EXPORT __declspec(dllexport)
#else
#  define MCM_MODULE_EXPORT __attribute__((visibility("default")))
#endif

// The module builds one constant of this type; the core reads it before it takes anything else from the module. Fields are
// only ever appended; the core reads no further than min(struct_size, its own sizeof).
struct McmModuleInfo
{
    std::uint32_t struct_size;          // sizeof(McmModuleInfo) of the module's build
    std::uint16_t api_major;            // MCM_API_MAJOR the module was built against
    std::uint16_t api_minor_built;      // MCM_API_MINOR the module was built against
    std::uint16_t api_minor_required;   // lowest core minor it runs on (default = built; a module may state less)
    std::uint16_t flags;                // MCM_MODULE_*
    std::uint64_t abi_strict;           // McmAbiStrict() compiled into the module
    std::uint64_t abi_loose;            // McmAbiLoose() compiled into the module
    char const* core_family;            // MCM_CORE_FAMILY
    char const* toolchain;              // McmToolchainTag()
    char const* name;                   // the library file name without extension
    char const* module_version;         // free text, logged only
    char const* const* required_caps;   // nullptr-terminated capability names the module needs, or nullptr
    char const* core_build;             // the core commit the module was built from (revision.h), "" when unknown; read only when Mcm.Module.ExactBuild = 1
};

extern "C" typedef McmModuleInfo const* (*McmModuleInfoFn)();

#endif
