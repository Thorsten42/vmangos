// SPDX-License-Identifier: GPL-2.0-or-later
#include "scriptPCH.h"
#include "GenericSpellAI.h"

namespace mod_stormwind_vaults
{


CreatureAI* GetAI_GenericSpellAI(Creature* pCreature)
{
	return new GenericSpellMob(pCreature);
}

// BuildGenericAISpell / LoadSpellCacheData (spell-cache deduction for template-listed spells) are not carried over:
// they only served the template spells[] deduction below, which the MCM core's creature template cannot feed.

GenericSpellMob::GenericSpellMob(Creature* pCreature)
	: ScriptedAI(pCreature)
{
	InitializeGenericSpellAI();
	Reset();
}

GenericAISpell& GenericSpellMob::AddSpell(uint32 spellId, uint32 CDmin, uint32 CDmax, eAITargetType target)
{
	GenericAISpell spell;
	spell.spellId = spellId;
	spell.minCD = CDmin;
	spell.initialMinCD = CDmin;
	spell.initialMaxCD = CDmax;
	spell.maxCD = CDmax;
	spell.target = target;
	spell.minRange = 0.0f;
	spell.maxRange = 40.0f;
	spell.healValue = 0;
	spell.targetAuraState = 0;
	spell.spellFlags = 0;
	spell.timer = 0;
	return AddSpell(spell);
}

GenericAISpell& GenericSpellMob::AddSpell(GenericAISpell insertSpell)
{
	m_uiSpells.push_back(insertSpell);
#ifdef DEBUG_ON
	sLog.outString(">> Creature %u added spell %u (heal %u, range %f-%f, repeat %u-%u on target %u)", m_creature->GetEntry(),
		insertSpell.spellId, insertSpell.healValue, insertSpell.minRange, insertSpell.maxRange,
		insertSpell.minCD, insertSpell.maxCD, insertSpell.target);
#endif

	return m_uiSpells.back();
}

void GenericSpellMob::Finalize()
{
	isDistanceCaster = true;
	if (m_uiSpells.empty())
	{
		isDistanceCaster = false;
		return;
	}

	for (auto it = m_uiSpells.begin(); it != m_uiSpells.end() && isDistanceCaster; ++it)
	{
		if (it->minRange <= 2.0f)
			isDistanceCaster = false;
	}
	Reset();
}

void GenericSpellMob::Reset()
{
	for (auto it = m_uiSpells.begin(); it != m_uiSpells.end(); ++it)
	{
#ifdef DEBUG_ON
		sLog.outString(">> Spell %u reset", it->spellId);
#endif
		if (isDistanceCaster)
			it->timer = urand(0, 3000);
		else
		{
			if (it->initialMinCD == it->initialMaxCD)
				it->timer = it->initialMinCD;
			else
				it->timer = urand(it->initialMinCD, it->initialMaxCD);
		}
		/*else
		{
			it->timer = 0;
		}*/
	}
}

void GenericSpellMob::UpdateAI(const uint32 uiDiff)
{
	m_creature->SelectHostileTarget();
	if (!m_creature->GetVictim())
		return;

	// Vu que le script ne fait que caster des sorts ...
	if (m_creature->IsNonMeleeSpellCasted(false))
		return;

#ifdef DEBUG_ON
	sLog.outString("UpdateAI with SpellSize = %u", m_uiSpells.size());
#endif
	for (auto it = m_uiSpells.begin(); it != m_uiSpells.end(); ++it)
	{
#ifdef DEBUG_ON
		sLog.outString("Spell %u update : timer %u", it->spellId, it->timer);
#endif
		if (it->timer < uiDiff)
		{
			Unit* target = nullptr;
			switch (it->target)
			{
			case GENERIC_TARGET_SELF:
				target = m_creature;
				break;
			case GENERIC_TARGET_VICTIM:
				target = m_creature->GetVictim();
				break;
			case GENERIC_TARGET_HOSTILE_RAND:
				target = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0);
				break;
			case GENERIC_TARGET_HOSTILE_RAND_NOT_TOP:
				target = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 1);
				break;
			case GENERIC_TARGET_HOSTILE_IN_RANGE:
			{
				for (uint8 i = 0; i < 10; ++i)
				{
					if (Unit* targetTest = m_creature->SelectAttackingTarget(ATTACKING_TARGET_TOPAGGRO, i))
					{
						if (m_creature->IsInRange(targetTest, it->minRange, it->maxRange, false))
						{
							target = targetTest;
							break;
						}
					}
				}
				break;

			}
			case GENERIC_TARGET_FRIEND_NEED_HEAL:
			{
				target = m_creature->FindLowestHpFriendlyUnit(it->maxRange, it->healValue / 4);
				break;
			}
			case GENERIC_TARGET_FRIEND_DISPELL_CC:
			{
				std::list<Creature*> creaList = DoFindFriendlyCC(it->maxRange);
				while (!creaList.empty())
				{
					Creature* crea = creaList.front();
					creaList.pop_front();
					// TODO : Chercher la creature qui correspond au dispell.
					target = crea;
				}
				break;
			}
			}
			bool cast = true;
			if (target)
			{
				// Test pour le HEAL
				if (it->healValue != 0)
				{
					// Points de vie qu'il manque
					uint32 healthDiff = target->GetMaxHealth() - target->GetHealth();

					// Overheal test
					if (it->healValue > healthDiff
						&& target->GetHealthPercent() > 50.0f    // Et qu'on est pas en dessous de la moitie de vie
						)
						cast = false;
				}
			}
			else
				cast = false;

			if (cast && m_creature->IsNonMeleeSpellCasted(false))
				cast = false;

			if (cast && it->spellFlags & SPELL_FLAG_APPLY_AURA)
			{
				if (target->HasAura(it->spellId))
					cast = false;
			}
			// Test CM
			if (cast && it->spellFlags & SPELL_FLAG_CM)
			{
				uint32 targetCounts = m_creature->GetThreatManager().getThreatList().size();
				// On ne CM pas si il n'y a personne d'autre.
				if (targetCounts <= 1)
					cast = false;
			}

			// Test TargetAuraState
			if (cast && it->targetAuraState)
			{
				if (!target->HasAuraState(AuraState(it->targetAuraState)))
					cast = false;
			}

			if (cast)
			{
				DoCastSpellIfCan(target, it->spellId, it->SpellCastFlag);
				it->timer = urand(it->minCD, it->maxCD);
				if (it->spellFlags & SPELL_FLAG_STOP_ATTACK_TARGET && target != m_creature->GetVictim()) // Change de cible
				{
					if (Unit* pSecondAggro = m_creature->SelectAttackingTarget(ATTACKING_TARGET_TOPAGGRO, 1))
					{
						if (pSecondAggro != target)
						{
							m_creature->GetThreatManager().modifyThreatPercent(target, -100);
							AttackStart(pSecondAggro);
						}
					}
				}
#ifdef DEBUG_ON
				sLog.outString("Casting %u on %s. CD is %u", it->spellId, target->GetName(), it->timer);
#endif
			}
			else
			{
#ifdef DEBUG_ON
				sLog.outString("Reporting cast of %u", it->spellId);
#endif
				it->timer = 500; // Recheck dans 500 ms
			}
		}
		else
			it->timer -= uiDiff;
	}
	if (bCanFightInMelee)
	{
		DoMeleeAttackIfReady();
	}
}

void GenericSpellMob::InitializeGenericSpellAI()
{
	// The Tortoise core also deduced spells from the creature template's spells[] columns here. The MCM core's
	// template has no such columns (its spell lists live in creature_spells), so a mob's spells are only the ones
	// its script adds with AddSpell.
	Finalize();
}

} // namespace mod_stormwind_vaults
