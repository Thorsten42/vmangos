// SPDX-License-Identifier: GPL-2.0-or-later
// Emerald Sanctum's auras' dispel counterpart: Solnius's five auras (map 807) leave their
// counterpart when dispelled. Upstream put it in hateforge_quarry_trash.cpp and the first move kept it in the
// core under that name; the second move moved it into mod-emerald-sanctum, the map it checks.
#include "scriptPCH.h"

namespace mod_emerald_sanctum
{


class spell_hateforge_dispel_counterpart : public AuraScript
{
public:
    void OnDispel(SpellAuraHolder* holder, Unit* target, Spell* /*dispelSpell*/, uint32 /*dispelCount*/) override
    {
        if (!holder || !target || target->GetMapId() != 807)
            return;

        uint32 counterpartAura = 0;
        switch (holder->GetId())
        {
            case 56508: counterpartAura = 56509; break;
            case 56510: counterpartAura = 56511; break;
            case 56512: counterpartAura = 56513; break;
            case 56514: counterpartAura = 56515; break;
            case 56516: counterpartAura = 56517; break;
            default: break;
        }

        if (counterpartAura && !target->HasAura(counterpartAura))
            target->AddAura(counterpartAura);
    }
};

AuraScript* GetScript_HateforgeDispelCounterpart(SpellEntry const*)
{
    return new spell_hateforge_dispel_counterpart();
}

void AddSC_emerald_sanctum_spells()
{
    Script* pNewscript = new Script;
    pNewscript->Name = "spell_hateforge_dispel_counterpart";
    pNewscript->GetAuraScript = &GetScript_HateforgeDispelCounterpart;
    pNewscript->RegisterSelf();
}

} // namespace mod_emerald_sanctum
