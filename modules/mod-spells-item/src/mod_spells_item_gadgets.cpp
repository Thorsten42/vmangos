// SPDX-License-Identifier: GPL-2.0-or-later
// Tortoise item spell scripts, group gadgets: ported verbatim to the MCM core's spell and aura script API.
// Each struct carries the Tortoise file and line it was taken from.
#include "mod_spells_item.h"

namespace mod_spells_item
{
namespace
{
// Tortoise spell_item.cpp:730
struct spell_item_elunes_candle : public SpellScript
{
    void OnCast(Spell* spell) const override
    {
        static uint32 const OmenSpells[] = { 26622, 26623, 26624, 26625, 26649 };

        uint32 spellId = 26636;
        Unit* target = spell->m_targets.getUnitTarget();

        if (target)
        {
            if (target->GetEntry() == 15467)
                spellId = OmenSpells[urand(0, 4)];
            else if (target->GetEntry() == 15466)
                spellId = 26624;
        }

        spell->m_caster->CastSpell(target, spellId, true);
    }
};

// Tortoise spell_item.cpp:751
struct spell_item_first_aid : public SpellScript
{
    void OnAfterHit(Spell* spell) const override
    {
        if (Unit* target = spell->GetUnitTarget())
            spell->m_caster->CastSpell(target, 11196, true, spell->m_CastItem);
    }
};

// Tortoise spell_item.cpp:760
struct spell_item_gnomish_death_ray : public SpellScript
{
    SpellCastResult OnCheckCast(Spell* spell, bool /*strict*/) const override
    {
        Unit* target = spell->m_targets.getUnitTarget();
        if (!target || spell->m_caster->IsFriendlyTo(target))
            return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }

    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (effIdx == EFFECT_INDEX_1)
            spell->m_caster->CastSpell(static_cast<Unit*>(nullptr), 13493, true);

        return true;
    }
};

// Tortoise spell_item.cpp:780
struct spell_item_gnomish_death_ray_periodic : public AuraScript
{
    int32 m_damage = 0;

    int32 OnAuraValueCalculate(Aura* /*aura*/, Unit* /*caster*/, Unit* /*target*/, SpellEntry const* /*spellProto*/, SpellEffectIndex /*effIdx*/, Item* /*castItem*/, int32 /*value*/) override
    {
        return urand(100, 500);
    }

    void OnPeriodicCalculateAmount(Aura* aura, float& amount) override
    {
        Spell* channel = aura->GetTarget()->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        if (!channel || channel->m_spellInfo->Id != 13278)
            amount = 0;

        m_damage += int32(amount);
    }

    void OnAfterApply(Aura* aura, bool apply) override
    {
        if (apply || aura->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE || !m_damage)
            return;

        Unit* caster = aura->GetTarget();
        if (ObjectGuid targetGuid = caster->GetTargetGuid())
            if (Unit* target = caster->GetMap()->GetUnit(targetGuid))
                caster->CastCustomSpell(target, 13279, &m_damage, nullptr, nullptr, true);
    }
};

// Tortoise spell_item.cpp:810
struct spell_deviate_fish : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (effIdx != EFFECT_INDEX_0)
            return true;

        Player* player = spell->m_caster->ToPlayer();
        if (!player)
            return false;

        uint32 spellId = PickRandomValue(
            8064u, // Sleepy
            8065u, // Invigorate
            8066u, // Shrink
            8067u, // Party Time!
            8068u  // Healthy Spirit
        );

        player->CastSpell(player, spellId, true, nullptr);
        return false;
    }
};

// Tortoise spell_item.cpp:834
struct spell_cooked_deviate_fish : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (effIdx != EFFECT_INDEX_0)
            return true;

        Player* player = spell->m_caster->ToPlayer();
        if (!player)
            return false;

        uint32 const spells[] =
        {
            player->GetGender() == GENDER_MALE ? 8219u : 8220u,
            player->GetGender() == GENDER_MALE ? 8221u : 8222u,
        };

        player->CastSpell(player, spells[urand(0, 1)], true, nullptr);
        return false;
    }
};

// Tortoise spell_item.cpp:856
struct spell_noggenfogger_elixir : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (effIdx != EFFECT_INDEX_0)
            return true;

        Player* player = spell->m_caster->ToPlayer();
        if (!player)
            return false;

        uint32 spellId = 16591;
        switch (urand(1, 3))
        {
            case 1: spellId = 16595; break;
            case 2: spellId = 16593; break;
            default: break;
        }

        player->CastSpell(player, spellId, true, nullptr);
        return false;
    }
};

// Tortoise spell_item.cpp:880
struct spell_net_o_matic : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (effIdx != EFFECT_INDEX_0)
            return true;

        Unit* target = spell->GetUnitTarget();
        if (!target)
            return false;

        uint32 spellId = 13099;
        uint32 roll = urand(0, 99);
        if (roll < 10)
            spellId = 16566;
        else if (roll < 20)
            spellId = 13119;

        spell->m_caster->CastSpell(target, spellId, true, nullptr);
        return false;
    }
};

// Tortoise spell_item.cpp:903
struct spell_test_fetid_skull : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (effIdx != EFFECT_INDEX_0)
            return true;

        if (!spell->m_casterUnit)
            return false;

        if (!spell->m_targets.getItemTarget() && spell->m_caster->GetTypeId() != TYPEID_PLAYER)
            return false;

        spell->m_casterUnit->CastSpell(spell->m_casterUnit, roll_chance_i(50) ? 17269 : 17270, true, nullptr);
        return false;
    }
};

// Tortoise spell_item.cpp:921
struct spell_cannibalize : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (effIdx != EFFECT_INDEX_0)
            return true;

        if (spell->m_casterUnit && (spell->GetUnitTarget() || spell->m_targets.getCorpseTargetGuid()))
            spell->m_casterUnit->CastSpell(spell->m_casterUnit, 20578, true, nullptr);

        return false;
    }
};

// Tortoise spell_item.cpp:935
struct spell_goblin_bomb_dispenser : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (effIdx != EFFECT_INDEX_0)
            return true;

        if (!spell->m_CastItem || !spell->m_casterUnit)
            return false;

        if (Unit* target = spell->GetUnitTarget(); target && roll_chance_i(10))
            target->CastSpell(spell->m_casterUnit, 13261, true);
        else
            spell->m_casterUnit->CastSpell(spell->m_casterUnit, 13258, true, spell->m_CastItem);

        return false;
    }
};

// Tortoise spell_item.cpp:954
struct spell_gadgetzan_transporter : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (effIdx != EFFECT_INDEX_0 || !spell->m_casterUnit)
            return effIdx != EFFECT_INDEX_0;

        if (spell->m_spellInfo->Id == 23448)
        {
            int32 roll = irand(0, 119);
            if (roll < 20)
                spell->m_casterUnit->CastSpell(spell->m_casterUnit, 23444, true);
            else if (roll < 100)
                spell->m_casterUnit->CastSpell(spell->m_casterUnit, 23445, true);

            return false;
        }

        ObjectGuid playerGuid = spell->m_casterUnit->GetObjectGuid();
        if (roll_chance_i(50))
            spell->m_casterUnit->CastSpell(spell->m_casterUnit, 23441, true);
        else if (roll_chance_i(50))
            spell->m_casterUnit->CastSpell(spell->m_casterUnit, 23446, true);
        else if (Player* player = spell->m_casterUnit->GetMap()->GetPlayer(playerGuid))
            player->TeleportTo(1, -7341.38f, -3908.11f, 150.7f, 0.51f);

        return false;
    }
};

// Tortoise spell_item.cpp:984
struct spell_item_everlook_transporter : public SpellScript
{
    void OnEffectExecuted(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (spell->m_spellInfo->Effect[effIdx] != SPELL_EFFECT_TELEPORT_UNITS || !spell->m_casterUnit)
            return;

        int32 roll = irand(0, 119);
        if (roll < 70)
            return;

        if (roll < 100)
            spell->m_casterUnit->CastSpell(spell->m_casterUnit, 23445, true);
        else
            spell->m_casterUnit->CastSpell(spell->m_casterUnit, 23449, true);
    }
};
}

void RegisterItemGadgets()
{
    RegisterSpellScript("spell_item_elunes_candle", &GetSpellScript<spell_item_elunes_candle>);
    RegisterSpellScript("spell_item_first_aid", &GetSpellScript<spell_item_first_aid>);
    RegisterSpellScript("spell_item_gnomish_death_ray", &GetSpellScript<spell_item_gnomish_death_ray>);
    RegisterAuraScript("spell_item_gnomish_death_ray_periodic", &GetAuraScript<spell_item_gnomish_death_ray_periodic>);
    RegisterSpellScript("spell_deviate_fish", &GetSpellScript<spell_deviate_fish>);
    RegisterSpellScript("spell_cooked_deviate_fish", &GetSpellScript<spell_cooked_deviate_fish>);
    RegisterSpellScript("spell_noggenfogger_elixir", &GetSpellScript<spell_noggenfogger_elixir>);
    RegisterSpellScript("spell_net_o_matic", &GetSpellScript<spell_net_o_matic>);
    RegisterSpellScript("spell_test_fetid_skull", &GetSpellScript<spell_test_fetid_skull>);
    RegisterSpellScript("spell_cannibalize", &GetSpellScript<spell_cannibalize>);
    RegisterSpellScript("spell_goblin_bomb_dispenser", &GetSpellScript<spell_goblin_bomb_dispenser>);
    RegisterSpellScript("spell_gadgetzan_transporter", &GetSpellScript<spell_gadgetzan_transporter>);
    RegisterSpellScript("spell_item_everlook_transporter", &GetSpellScript<spell_item_everlook_transporter>);
}

} // namespace mod_spells_item
