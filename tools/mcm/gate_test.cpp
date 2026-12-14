// Table test of McmGateDecide (one row per verdict, plus the accept rows). Standalone: it includes only McmGate.h.
//   cl /nologo /EHsc /std:c++14 /I src/game/Mcm tools/mcm/gate_test.cpp && gate_test.exe     (exit 0 = all rows pass)
#include "McmGate.h"
#include <cstdio>
#include <vector>

static bool HasCap(char const* n) { return std::strcmp(n, "hook.a") == 0 || std::strcmp(n, "hook.b") == 0; }

static McmCoreIdentity Core() { return {"fam", "tc-1", 1, 3, 0x1234, HasCap}; }

static McmModuleInfo Good()
{
    McmModuleInfo i;
    std::memset(&i, 0, sizeof(i));
    std::memcpy(i.magic, MCM_INFO_MAGIC, 8);
    i.format_version = MCM_INFO_FORMAT;
    i.struct_size = sizeof(McmModuleInfo);
    i.api_major = 1; i.api_minor_built = 3; i.api_minor_required = 2;
    i.abi_strict = 0x1234;
    std::strcpy(i.core_family, "fam"); std::strcpy(i.toolchain, "tc-1"); std::strcpy(i.name, "mod-x");
    return i;
}

struct Row { char const* what; McmGateCode want; McmModuleInfo info; std::size_t bytes; bool null_info; };

int main()
{
    std::vector<Row> rows;
    auto add = [&](char const* what, McmGateCode want, McmModuleInfo i, std::size_t bytes = sizeof(McmModuleInfo), bool nul = false)
    { rows.push_back({what, want, i, bytes, nul}); };
    McmModuleInfo g = Good(), m;
    add("accept", MCM_GATE_OK, g);
    m = g; std::strcpy(m.required_caps, "hook.a\nhook.b\n"); add("accept, caps present", MCM_GATE_OK, m);
    m = g; m.api_minor_required = 3; add("accept, required == core minor", MCM_GATE_OK, m);
    m = g; m.flags = 0x00FF; add("accept, unknown informational flags", MCM_GATE_OK, m);
    add("no section", MCM_GATE_NO_INFO, g, 0, true);
    m = g; m.magic[0] = 'X'; add("bad magic", MCM_GATE_BAD_MAGIC, m);
    add("too short for a header", MCM_GATE_BAD_MAGIC, g, 8);
    m = g; m.format_version = 2; add("unknown format version", MCM_GATE_BAD_FORMAT, m);
    m = g; m.struct_size += 8; add("struct_size differs", MCM_GATE_BAD_SIZE, m);
    add("section shorter than the struct", MCM_GATE_BAD_SIZE, g, sizeof(McmModuleInfo) - 4);
    m = g; std::memset(m.name, 'a', sizeof(m.name)); add("unterminated string", MCM_GATE_MALFORMED, m);
    m = g; m.api_minor_required = 4; add("required above built", MCM_GATE_MALFORMED, m);
    m = g; std::strcpy(m.required_caps, "hook.a"); add("caps entry without newline", MCM_GATE_MALFORMED, m);
    m = g; std::strcpy(m.name, "mod-y"); add("name differs", MCM_GATE_NAME, m);
    m = g; std::strcpy(m.core_family, "other"); add("core family differs", MCM_GATE_FAMILY, m);
    m = g; std::strcpy(m.toolchain, "tc-2"); add("toolchain differs", MCM_GATE_TOOLCHAIN, m);
    m = g; m.api_major = 2; add("api major differs", MCM_GATE_API_MAJOR, m);
    m = g; m.abi_strict = 1; add("strict fingerprint differs", MCM_GATE_STRICT, m);
    m = g; m.api_minor_built = 4; m.api_minor_required = 4; add("needs a newer core", MCM_GATE_NEED_NEWER_CORE, m);
    m = g; m.flags = 0x0100; add("unknown must-understand flag", MCM_GATE_FLAGS, m);
    m = g; std::strcpy(m.required_caps, "hook.a\nhook.z\n"); add("missing capability", MCM_GATE_CAPABILITY, m);
    // order: a module wrong in two ways reports the earlier row
    m = g; m.abi_strict = 1; std::strcpy(m.toolchain, "tc-2"); add("order: toolchain before strict", MCM_GATE_TOOLCHAIN, m);

    int failed = 0;
    for (Row const& r : rows)
    {
        McmGateVerdict const v = McmGateDecide(r.null_info ? nullptr : &r.info, r.bytes, "mod-x", Core());
        bool const ok = v.code == r.want;
        std::printf("%s  %-40s -> %s%s%s\n", ok ? "PASS" : "FAIL", r.what, McmGateCodeName(v.code), v.detail[0] ? " " : "", v.detail);
        failed += !ok;
    }
    std::printf("%d rows, %d failed\n", (int)rows.size(), failed);
    return failed ? 1 : 0;
}
