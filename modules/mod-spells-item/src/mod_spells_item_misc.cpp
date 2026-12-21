// SPDX-License-Identifier: GPL-2.0-or-later
// Tortoise item spell scripts, group misc: ported verbatim to the MCM core's spell and aura script API.
// Each struct carries the Tortoise file and line it was taken from.
#include "mod_spells_item.h"

namespace mod_spells_item
{
namespace
{
// Tortoise spell_item.cpp:1403
struct spell_jewel_of_wild_magics : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex /*effIdx*/) const override
    {
        if (Unit* target = spell->GetUnitTarget())
            target->CastSpell(target, PickRandomValue(51004, 51006, 51008, 51010), true);

        return false;
    }
};

// Tortoise spell_item.cpp:1414
struct spell_loop_of_infused_renewal : public AuraScript
{
    optional<SpellProcEventTriggerCheck> OnCheckProc(Unit const* /*owner*/, Unit* /*victim*/, SpellAuraHolder* /*holder*/, SpellEntry const* procSpell, uint32 /*procFlag*/, uint32 /*procExtra*/, WeaponAttackType /*attType*/, bool /*isVictim*/) override
    {
        if (!procSpell)
            return SPELL_PROC_TRIGGER_FAILED;

        bool const validSpell =
            procSpell->IsFitToFamily<SPELLFAMILY_DRUID, CF_DRUID_HEALING_TOUCH>() ||
            procSpell->IsFitToFamily<SPELLFAMILY_PRIEST, CF_PRIEST_GREATER_HEAL>() ||
            procSpell->IsFitToFamily<SPELLFAMILY_SHAMAN, CF_SHAMAN_HEALING_WAVE>() ||
            procSpell->IsFitToFamily<SPELLFAMILY_PALADIN, CF_PALADIN_HOLY_LIGHT1, CF_PALADIN_HOLY_LIGHT2>();

        if (!validSpell)
            return SPELL_PROC_TRIGGER_FAILED;

        return {};
    }

    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* victim, uint32 /*damage*/, int32 /*originalAmount*/, Aura* /*aura*/, SpellEntry const* procSpell, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        if (!victim || !victim->IsAlive() || !procSpell)
            return SPELL_AURA_PROC_FAILED;

        if (procSpell->IsFitToFamily<SPELLFAMILY_DRUID, CF_DRUID_HEALING_TOUCH>())
            owner->CastSpell(victim, 51018, true);
        else if (procSpell->IsFitToFamily<SPELLFAMILY_PRIEST, CF_PRIEST_GREATER_HEAL>())
            owner->CastSpell(victim, 51019, true);
        else if (procSpell->IsFitToFamily<SPELLFAMILY_SHAMAN, CF_SHAMAN_HEALING_WAVE>())
            owner->CastSpell(victim, 51020, true);
        else if (procSpell->IsFitToFamily<SPELLFAMILY_PALADIN, CF_PALADIN_HOLY_LIGHT1, CF_PALADIN_HOLY_LIGHT2>())
            owner->CastSpell(victim, 51021, true);
        else
            return SPELL_AURA_PROC_FAILED;

        return SPELL_AURA_PROC_OK;
    }
};

// Tortoise spell_item.cpp:1453
struct spell_sayges_dark_fortune : public SpellScript
{
    bool OnEffectExecute(Spell* /*spell*/, SpellEffectIndex effIdx) const override
    {
        // Effect 1 points at nonexistent spell 23770 in DBC; vmangos core skips it.
        return effIdx != EFFECT_INDEX_1;
    }
};

// Tortoise spell_item.cpp:1462
void CreditMoonwhisperBundleOfBeadsShrine(Player* player)
{
    if (!player)
        return;

    if (player->GetQuestStatus(QUEST_BOUND_IN_STONE) != QUEST_STATUS_INCOMPLETE)
        return;

    if (player->GetMapId() != MAP_KALIMDOR || player->GetZoneId() != ZONE_MOONWHISPER_COAST)
        return;

    switch (player->GetAreaId())
    {
        case AREA_SHRINE_OF_CYCLONES:
            player->KilledMonsterCredit(KILL_CREDIT_SHRINE_OF_CYCLONES);
            break;
        case AREA_SHRINE_OF_BLAZES:
            player->KilledMonsterCredit(KILL_CREDIT_SHRINE_OF_BLAZES);
            break;
        case AREA_SHRINE_OF_CRAGS:
            player->KilledMonsterCredit(KILL_CREDIT_SHRINE_OF_CRAGS);
            break;
        default:
            break;
    }
}

// Tortoise spell_item.cpp:1489
struct spell_moonwhisper_bundle_of_beads : public AuraScript
{
    void OnBeforeApply(Aura* aura, bool apply) override
    {
        if (apply || !aura || aura->GetId() != SPELL_BUNDLE_OF_BEADS_CHANNEL || aura->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Unit* target = aura->GetTarget();
        if (!target || target->GetTypeId() != TYPEID_PLAYER)
            return;

        CreditMoonwhisperBundleOfBeadsShrine(static_cast<Player*>(target));
    }
};
}

void RegisterItemMisc()
{
    RegisterSpellScript("spell_jewel_of_wild_magics", &GetSpellScript<spell_jewel_of_wild_magics>);
    RegisterAuraScript("spell_loop_of_infused_renewal", &GetAuraScript<spell_loop_of_infused_renewal>);
    RegisterSpellScript("spell_sayges_dark_fortune", &GetSpellScript<spell_sayges_dark_fortune>);
    RegisterAuraScript("spell_moonwhisper_bundle_of_beads", &GetAuraScript<spell_moonwhisper_bundle_of_beads>);
}

} // namespace mod_spells_item
