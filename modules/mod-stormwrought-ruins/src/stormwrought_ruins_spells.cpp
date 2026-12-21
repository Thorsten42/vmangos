// SPDX-License-Identifier: GPL-2.0-or-later
// Drazare's Embrace, taken out of boss_lady_drazare.cpp: an aura script (44053 expiring into 44052).
// It sat in the core under the first move; the module holds it since the second move.
#include "scriptPCH.h"

namespace mod_stormwrought_ruins
{
namespace
{
template <class T>
AuraScript* GetAuraScript(SpellEntry const*)
{
    return new T();
}

void RegisterAuraScript(char const* name, AuraScript* (*getter)(SpellEntry const*))
{
    Script* script = new Script;
    script->Name = name;
    script->GetAuraScript = getter;
    script->RegisterSelf();
}

struct spell_drazares_embrace : public AuraScript
{
    void OnAfterApply(Aura* aura, bool apply) override
    {
        if (!apply && aura->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
            aura->GetTarget()->CastSpell(aura->GetTarget(), 44052, true, nullptr, aura);
    }
};
}

void AddSC_stormwrought_ruins_spells()
{
    RegisterAuraScript("spell_drazares_embrace", &GetAuraScript<spell_drazares_embrace>);
}

} // namespace mod_stormwrought_ruins
