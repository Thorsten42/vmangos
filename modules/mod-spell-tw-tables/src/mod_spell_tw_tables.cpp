// SPDX-License-Identifier: GPL-2.0-or-later
// Rows for spells without a script: spell_damage_falloff (a school damage effect gains a distance-dependent addition:
//   damage += clamp(add_max - (d - full_until_yd) * per_yd, 0, add_max), d the 3d yards from the caster to the target;
//   skip_caster = 1 deals 0 to the caster itself) and spell_target_condition (a `conditions` entry the candidate must meet to be a
// target of that effect, asked as CONDITION_FROM_SPELL_TARGET with the target as candidate and the caster as source).
// The core asks only where no spell script is bound to the spell: a script's own hook stands.
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include "Mcm/McmExtensions.h"
#include "Conditions.h"
#include "Spell.h"
#include <memory>

#include <algorithm>
#include <unordered_map>

namespace
{
    struct Falloff { float addMax, fullUntil, perYd; bool skipCaster; };
    std::unordered_map<uint32, Falloff> g_falloff;          // spell * 3 + effect
    std::unordered_map<uint32, uint32> g_conditions;        // spell * 3 + effect -> condition id

    void Load()
    {
        g_falloff.clear();
        g_conditions.clear();
        if (std::unique_ptr<QueryResult> r{WorldDatabase.Query("SELECT `spell_id`, `eff_index`, `add_max`, `full_until_yd`, `per_yd`, `skip_caster` FROM `spell_damage_falloff`")})
        {
            do
            {
                Field* f = r->Fetch();
                uint32 spell = f[0].GetUInt32(), eff = f[1].GetUInt32();
                SpellEntry const* entry = sSpellMgr.GetSpellEntry(spell);
                if (!entry || eff >= MAX_EFFECT_INDEX || entry->Effect[eff] != SPELL_EFFECT_SCHOOL_DAMAGE || f[2].GetFloat() < 0 || f[3].GetFloat() < 0 || f[4].GetFloat() < 0)
                {
                    sLog.outErrorDb("spell_damage_falloff: row (spell %u, effect %u) is no school damage effect or has a negative number, skipped.", spell, eff);
                    continue;
                }
                g_falloff.emplace(spell * 3 + eff, Falloff{ f[2].GetFloat(), f[3].GetFloat(), f[4].GetFloat(), f[5].GetUInt32() != 0 });
            } while (r->NextRow());
        }
        if (std::unique_ptr<QueryResult> r{WorldDatabase.Query("SELECT `spell_id`, `eff_index`, `condition_id` FROM `spell_target_condition`")})
        {
            do
            {
                Field* f = r->Fetch();
                uint32 spell = f[0].GetUInt32(), eff = f[1].GetUInt32();
                SpellEntry const* entry = sSpellMgr.GetSpellEntry(spell);
                if (!entry || eff >= MAX_EFFECT_INDEX || !entry->Effect[eff] || !f[2].GetUInt32())
                {
                    sLog.outErrorDb("spell_target_condition: row (spell %u, effect %u) has no such spell effect or no condition, skipped.", spell, eff);
                    continue;
                }
                g_conditions[spell * 3 + eff] = f[2].GetUInt32();
            } while (r->NextRow());
        }
        sLog.outString("Loaded %u spell damage falloffs, %u spell target conditions.", uint32(g_falloff.size()), uint32(g_conditions.size()));
    }

    float Damage(Spell const* spell, Unit const* target, uint32 eff, float damage)
    {
        auto itr = g_falloff.find(spell->m_spellInfo->Id * 3 + eff);
        if (itr == g_falloff.end())
            return damage;
        Falloff const& row = itr->second;
        WorldObject const* caster = spell->GetCaster();
        if (!caster)
            return damage;
        if (row.skipCaster && static_cast<WorldObject const*>(target) == caster)
            return 0.0f;
        float const distance = caster->GetDistance3dToCenter(target);
        return damage + std::max(0.0f, std::min(row.addMax, row.addMax - (distance - row.fullUntil) * row.perYd));
    }

    bool Target(Spell const* spell, Unit const* target, uint32 eff)
    {
        auto itr = g_conditions.find(spell->m_spellInfo->Id * 3 + eff);
        if (itr == g_conditions.end())
            return true;
        return IsConditionSatisfied(itr->second, target, target->GetMap(), spell->GetCaster(), CONDITION_FROM_SPELL_TARGET);
    }

    class TablesWorld : public WorldScript
    {
    public:
        TablesWorld() : WorldScript("mod-spell-tw-tables_world", { WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE }) {}
        void OnLoadCustomDatabaseTable() override { Load(); }
    };
}

void Addmod_spell_tw_tablesScripts()
{
    new TablesWorld();
    McmRegisterSpellDamage(&Damage);
    McmRegisterSpellTargetFilter(&Target);
}
