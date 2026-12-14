#include "McmAbi.h"
#include "abi_layout.h"
#include "Map.h"
#include "ScriptMgr.h"
#include "InstanceData.h"
#include "Spells/Spell.h"
#include "Spells/SpellAuras.h"
#include <cstddef>
#include <cstdio>
#include <cstring>

char const* McmAbiLayout()
{
    static char line[768];
    std::snprintf(line, sizeof(line), "MCM ABI ScriptInfo=%zu Map=%zu ScriptMgr=%zu InstanceData=%zu Spell=%zu Aura=%zu SpellAuraHolder=%zu api=%d.%d family=%s strict=%016llx loose=%016llx tool=%s",
                  sizeof(ScriptInfo), sizeof(Map), sizeof(ScriptMgr), sizeof(InstanceData), sizeof(Spell), sizeof(Aura), sizeof(SpellAuraHolder),
                  MCM_API_MAJOR, MCM_API_MINOR, MCM_CORE_FAMILY, (unsigned long long)McmAbiStrict(), (unsigned long long)McmAbiLoose(), McmToolchainTag());
    return line;
}

unsigned int McmApiVersion()
{
    return (unsigned int)(MCM_API_MAJOR << 16) | (unsigned int)MCM_API_MINOR;
}

bool McmHasCapability(char const* name)
{
    if (!name)
        return false;
    static char const* const capabilities[] =
    {
#define MCM_CAPABILITY(n) n,
#include "McmCapabilities.inc"
#undef MCM_CAPABILITY
        nullptr
    };
    for (char const* const* c = capabilities; *c; ++c)
        if (std::strcmp(*c, name) == 0)
            return true;
    return false;
}
