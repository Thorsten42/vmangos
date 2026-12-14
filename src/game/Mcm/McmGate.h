// MCM: the load decision, one pure function (MC4, variant E). No game header, no I/O, no logging: the loader reads the identity
// blob from the module's file, calls McmGateDecide, and logs the verdict; tools/mcm/gate_test.cpp runs the same function over the
// whole decision table. The order of the checks IS the table: the first that fails is the verdict.
#ifndef MANGOS_MCM_GATE_H
#define MANGOS_MCM_GATE_H

#include "McmModuleInfo.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

enum McmGateCode
{
    MCM_GATE_OK = 0,
    MCM_GATE_NO_INFO,           // the library has no identity section
    MCM_GATE_BAD_MAGIC,
    MCM_GATE_BAD_FORMAT,        // a format version this core does not read
    MCM_GATE_BAD_SIZE,          // struct_size is not this format's size, or the section is shorter
    MCM_GATE_MALFORMED,         // a string without its NUL, or required minor above built minor
    MCM_GATE_NAME,
    MCM_GATE_FAMILY,
    MCM_GATE_TOOLCHAIN,
    MCM_GATE_API_MAJOR,
    MCM_GATE_STRICT,            // layout fingerprint differs
    MCM_GATE_NEED_NEWER_CORE,   // required minor above this core's minor
    MCM_GATE_FLAGS,             // an unknown must-understand flag
    MCM_GATE_CAPABILITY,
    MCM_GATE_COUNT
};

// What the core is, as the gate sees it.
struct McmCoreIdentity
{
    char const* family;
    char const* toolchain;
    std::uint16_t api_major;
    std::uint16_t api_minor;
    std::uint64_t abi_strict;
    bool (*has_capability)(char const*);
};

struct McmGateVerdict
{
    McmGateCode code;
    char detail[96];            // the offending value (capability, family, ...), "" when none
};

inline bool McmGateTerminated(char const* s, std::size_t n)
{
    return std::memchr(s, '\0', n) != nullptr;
}

// bytes = what the file's section held (0 = no section). expected_name = the module name the configuration asked for.
inline McmGateVerdict McmGateDecide(McmModuleInfo const* info, std::size_t bytes, char const* expected_name, McmCoreIdentity const& core)
{
    McmGateVerdict v = {MCM_GATE_OK, {0}};
    auto const fail = [&](McmGateCode code, char const* detail = "") -> McmGateVerdict
    {
        v.code = code;
        std::strncpy(v.detail, detail, sizeof(v.detail) - 1);
        v.detail[sizeof(v.detail) - 1] = '\0';
        return v;
    };

    if (!info || bytes == 0)
        return fail(MCM_GATE_NO_INFO);
    if (bytes < 12 || std::memcmp(info->magic, MCM_INFO_MAGIC "\0", 8) != 0)
        return fail(MCM_GATE_BAD_MAGIC);
    if (info->format_version != MCM_INFO_FORMAT)
        return fail(MCM_GATE_BAD_FORMAT);
    if (info->struct_size != sizeof(McmModuleInfo) || bytes < sizeof(McmModuleInfo))
        return fail(MCM_GATE_BAD_SIZE);
    if (!McmGateTerminated(info->core_family, sizeof(info->core_family)) || !McmGateTerminated(info->toolchain, sizeof(info->toolchain)) ||
        !McmGateTerminated(info->name, sizeof(info->name)) || !McmGateTerminated(info->module_version, sizeof(info->module_version)) ||
        !McmGateTerminated(info->core_build, sizeof(info->core_build)) || !McmGateTerminated(info->required_caps, sizeof(info->required_caps)) ||
        info->api_minor_required > info->api_minor_built)
        return fail(MCM_GATE_MALFORMED);
    if (std::strcmp(info->name, expected_name) != 0)
        return fail(MCM_GATE_NAME, info->name);
    if (std::strcmp(info->core_family, core.family) != 0)
        return fail(MCM_GATE_FAMILY, info->core_family);
    if (std::strcmp(info->toolchain, core.toolchain) != 0)
        return fail(MCM_GATE_TOOLCHAIN, info->toolchain);
    if (info->api_major != core.api_major)
        return fail(MCM_GATE_API_MAJOR);
    if (info->abi_strict != core.abi_strict)
        return fail(MCM_GATE_STRICT);
    if (info->api_minor_required > core.api_minor)
        return fail(MCM_GATE_NEED_NEWER_CORE);
    if ((info->flags & MCM_FLAGS_MUST_UNDERSTAND_MASK & ~MCM_FLAGS_KNOWN_MUST_UNDERSTAND) != 0)
        return fail(MCM_GATE_FLAGS);

    // required_caps: names, each closed by '\n'
    char const* c = info->required_caps;
    while (*c)
    {
        char const* end = std::strchr(c, '\n');
        if (!end)
            return fail(MCM_GATE_MALFORMED);
        char name[96] = {0};
        std::size_t const n = static_cast<std::size_t>(end - c) < sizeof(name) - 1 ? static_cast<std::size_t>(end - c) : sizeof(name) - 1;
        std::memcpy(name, c, n);
        if (!core.has_capability || !core.has_capability(name))
            return fail(MCM_GATE_CAPABILITY, name);
        c = end + 1;
    }
    return v;
}

inline char const* McmGateCodeName(McmGateCode code)
{
    static char const* const names[MCM_GATE_COUNT] = {"ok", "no-info", "bad-magic", "bad-format", "bad-size", "malformed", "name",
        "family", "toolchain", "api-major", "strict", "need-newer-core", "flags", "capability"};
    return code >= 0 && code < MCM_GATE_COUNT ? names[code] : "?";
}

#endif
