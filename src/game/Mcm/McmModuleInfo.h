// MCM: the module identity the loader checks (MC4, variant E). Included by the core and by the generated module loader
// (modules/ModulesLoader.cpp.in.cmake), so both sides see one definition. Plain data, no game header: it may be included
// anywhere. The rules for changing it are in MCM-ADAPTER.md, "Identity is data, read from the file" and "Additive and breaking".
#ifndef MANGOS_MCM_MODULE_INFO_H
#define MANGOS_MCM_MODULE_INFO_H

#include <cstdint>

#define MCM_API_MAJOR 1                 // layout epoch + breaking API changes: modules are rebuilt when it rises
#define MCM_API_MINOR 76                // additive: new exports, hook ids, capabilities: modules keep running
#define MCM_CORE_FAMILY "vmangos-1.12"       // one string per core family (a port gets its own)

// McmModuleInfo::flags. The low byte is informational (a core that does not know a bit ignores it). The high byte is
// must-understand: a core that finds a bit there it does not know refuses the module.
// (no flag is defined yet; a bit is added here when there is a fact the core must be told)
#define MCM_FLAGS_INFORMATIONAL_MASK 0x00FF
#define MCM_FLAGS_MUST_UNDERSTAND_MASK 0xFF00
#define MCM_FLAGS_KNOWN_MUST_UNDERSTAND 0x0000  // no must-understand bit is defined yet

#if defined(_WIN32)
#  define MCM_MODULE_EXPORT __declspec(dllexport)
#else
#  define MCM_MODULE_EXPORT __attribute__((visibility("default")))
#endif

#define MCM_INFO_MAGIC "MCMINFO"        // 7 characters + NUL = the first 8 bytes of the blob
#define MCM_INFO_FORMAT 1
#define MCM_INFO_SECTION_PE ".mcminfo"  // 8 characters: the longest a PE section name can be
#define MCM_INFO_SECTION_ELF "mcminfo"
#define MCM_INFO_SYMBOL mcm_module_info_blob

// The module builds one constant of this type into a named section of its library; the core reads it from the FILE (no code of
// the module has run yet) and decides before it loads anything. Plain data, no pointers, fixed size: a reader that does not know
// this format_version stops after the first 12 bytes (magic, format_version, struct_size) and refuses. Changing the layout
// raises MCM_INFO_FORMAT.
struct McmModuleInfo
{
    char magic[8];                      // MCM_INFO_MAGIC
    std::uint16_t format_version;       // MCM_INFO_FORMAT
    std::uint16_t struct_size;          // sizeof(McmModuleInfo) of the module's build
    std::uint16_t api_major;            // MCM_API_MAJOR the module was built against
    std::uint16_t api_minor_built;      // MCM_API_MINOR the module was built against
    std::uint16_t api_minor_required;   // lowest core minor it runs on (<= api_minor_built)
    std::uint16_t flags;                // MCM_MODULE_*, see above
    std::uint64_t abi_strict;           // McmAbiStrict() compiled into the module
    char core_family[16];               // MCM_CORE_FAMILY
    char toolchain[64];                 // the toolchain tag
    char name[48];                      // the library file name without extension
    char module_version[32];            // free text, logged only
    char core_build[48];                // the core commit the module was built from, "" when unknown (informational: no check reads it)
    char required_caps[256];            // capability names, each followed by '\n'; "" when none
};

#endif
