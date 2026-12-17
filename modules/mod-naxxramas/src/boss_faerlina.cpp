/* Copyright (C) 2006 - 2009 ScriptDev2 <https://scriptdev2.svn.sourceforge.net/>
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#include "scriptPCH.h"
#include "naxxramas.h"

namespace mod_naxxramas
{

namespace
{
template <class T>
SpellScript* GetSpellScript(SpellEntry const*)
{
    return new T();
}

void RegisterSpellScript(char const* name, SpellScript* (*getter)(SpellEntry const*))
{
    Script* script = new Script;
    script->Name = name;
    script->GetSpellScript = getter;
    script->RegisterSelf();
}

// Tortoise boss_faerlina.cpp:40
// 28863 Void Zone: the creature it summons often ends up below ground, so the destination is a little above the target.
struct spell_void_zone_destination : public SpellScript
{
    bool OnSetTargetDestination(Spell* spell, Unit* target) const override
    {
        spell->m_targets.setDestination(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ() + 0.3f);
        return false;
    }
};

struct spell_faerlina_poison_bolt_volley : public SpellScript
{
    void OnSetTargetMap(Spell* /*spell*/, SpellEffectIndex /*effIdx*/, uint32& /*targetMode*/, float& /*radius*/, uint32& unMaxTargets, bool& /*selectClosestTargets*/) const override
    {
        unMaxTargets = 10;
    }
};
}

void AddSC_boss_faerlina()
{
    RegisterSpellScript("spell_faerlina_poison_bolt_volley", &GetSpellScript<spell_faerlina_poison_bolt_volley>);
    RegisterSpellScript("spell_void_zone_destination", &GetSpellScript<spell_void_zone_destination>);
}

} // namespace mod_naxxramas
