// SPDX-License-Identifier: GPL-2.0-or-later
#include "scriptPCH.h"
#include "lower_karazhan_halls.h"

namespace mod_lower_karazhan_halls
{


enum MoroesStuff
{
	SPELL_GLITTERING_DUST = 57095,
	SPELL_SMOKE_BOMB = 57096,
	SPELL_SHUFFLE_KICK = 57097,
	SPELL_AGONIZING_CONCUSSION = 57098,
	SPELL_SHADOW_BLAST = 57099,
	SPELL_MOROES_CURSE = 57100,
	SPELL_REFLECTION = 27564,
};

struct boss_moroesAI : public ScriptedAI
{
	boss_moroesAI(Creature* pCreature) : ScriptedAI(pCreature)
	{
		m_pInstance = (ScriptedInstance*)m_creature->GetInstanceData();
		Reset();
	}

	ScriptedInstance* m_pInstance;
	uint32 m_GlitteringDustTimer;
	uint32 m_SmokeBombTimer;
	uint32 m_ShuffleKickTimer;
	uint32 m_ShadowBlastTimer;
	uint32 m_MoroesCurseTimer;
	uint32 m_ReflectionTimer;
	bool bSound1;

	void TryCastSmokeBomb(const uint32 uiDiff);
	void TryCastGlitteringDust(const uint32 uiDiff);
	void TryCastShuffleKick(const uint32 uiDiff, const uint32 MinDelay, const uint32 MaxDelay);

	virtual void Reset() override
	{
		bSound1 = false;
		ResetBattleTimers();

		if (m_pInstance)
		{
			if (m_pInstance->GetData(DATA_MOROES) != DONE)
				m_pInstance->SetData(DATA_MOROES, NOT_STARTED);
		}
	}


	void ResetBattleTimers()
	{
		m_GlitteringDustTimer = urand(20 * IN_MILLISECONDS, 26 * IN_MILLISECONDS);
		m_SmokeBombTimer = urand(15 * IN_MILLISECONDS, 18 * IN_MILLISECONDS);
		m_ShuffleKickTimer = urand(7 * IN_MILLISECONDS, 13 * IN_MILLISECONDS);
		m_ShadowBlastTimer = urand(10 * IN_MILLISECONDS, 16 * IN_MILLISECONDS);
		m_MoroesCurseTimer = urand(35 * IN_MILLISECONDS, 48 * IN_MILLISECONDS);
		m_ReflectionTimer = 25 * IN_MILLISECONDS;
	}

	virtual void Aggro(Unit* /*pWho*/) override
	{
		m_creature->SetInCombatWithZone();
		ResetBattleTimers();

		if (m_pInstance)
			m_pInstance->SetData(DATA_MOROES, IN_PROGRESS);
	}

	void SetHostile()
	{
		m_creature->SetFactionTemporary(14, TEMPFACTION_RESTORE_COMBAT_STOP);
		m_creature->SetInCombatWithZone();

		// play his tune every time battle started
		m_creature->PlayDirectMusic(60418);
	}

	virtual void JustDied(Unit* pKiller) override
	{
		m_creature->MonsterYell("Medivh, I have failed you...");
		m_creature->PlayDirectSound(60408);

		if (m_pInstance)
			m_pInstance->SetData(DATA_MOROES, DONE);
	}

	void StartBattle()
	{
		m_creature->MonsterYell("New guests? It has been a while since we have had those. I assume your arrival has taken -some- effort even if you were uninvited!");
		m_creature->PlayDirectSound(60402);
		SetHostile();
	}

	virtual void UpdateAI(const uint32 uiDiff) override
	{
		ScriptedAI::UpdateAI(uiDiff);

		if (m_pInstance)
		{
			if (!m_creature->HasAura(9617))
			{
				m_creature->AddAura(9617);
			}

			
			if (!m_creature->IsInCombat())
			{
				if (!m_creature->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP))
				{
					m_creature->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
				}
			}

			if (!m_creature->GetVictim())
				return;

			EnterEvadeIfOutOfCombatArea(uiDiff);

			if (m_creature->GetHealthPercent() > 50.0f)
			{
				TryCastGlitteringDust(uiDiff);
				TryCastSmokeBomb(uiDiff);
				TryCastShuffleKick(uiDiff, 7, 13);
			}
			else
			{
				if (!bSound1)
				{
					bSound1 = true;
					m_creature->MonsterYell("Most impressive, it would appear your skills do match your bravery.");
					m_creature->PlayDirectSound(60403);
				}

				TryCastGlitteringDust(uiDiff);
				TryCastSmokeBomb(uiDiff);
				TryCastShuffleKick(uiDiff, 9, 15);

				if (m_ShadowBlastTimer < uiDiff)
				{
					if (Unit* pTarget = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, nullptr, SELECT_FLAG_PLAYER))
					{
						if (DoCastSpellIfCan(pTarget, SPELL_SHADOW_BLAST) == CAST_OK)
							m_ShadowBlastTimer = urand(8 * IN_MILLISECONDS, 15 * IN_MILLISECONDS);
					}
				}
				else
					m_ShadowBlastTimer -= uiDiff;

				if (m_MoroesCurseTimer < uiDiff)
				{
					if (DoCastSpellIfCan(m_creature, SPELL_MOROES_CURSE) == CAST_OK)
						m_MoroesCurseTimer = urand(43 * IN_MILLISECONDS, 49 * IN_MILLISECONDS);;
				}
				else
					m_MoroesCurseTimer -= uiDiff;

				if (m_ReflectionTimer < uiDiff)
				{
					if (DoCastSpellIfCan(m_creature, SPELL_REFLECTION) == CAST_OK)
						m_ReflectionTimer = urand(33 * IN_MILLISECONDS, 45 * IN_MILLISECONDS);;
				}
				else
					m_ReflectionTimer -= uiDiff;
			}
		}
	}

	virtual void GetAIInformation(ChatHandler& Handler) override
	{
		ScriptedAI::GetAIInformation(Handler);
		if (m_pInstance != nullptr)
		{
			Handler.PSendSysMessage("Moroes instance: %p", m_pInstance);
		}

		Handler.PSendSysMessage("Moroes data: GlitteringDustTimer: %u, SmokeBombTimer: %u, ShuffleKickTimer: %u, "
			"ShadowBlastTimer: %u, MoroesCurseTimer: %u, ReflectionTimer: %u",
			m_GlitteringDustTimer, m_SmokeBombTimer, m_ShuffleKickTimer, m_ShadowBlastTimer, m_MoroesCurseTimer, m_ReflectionTimer);

		Handler.PSendSysMessage("Moroes data 2: Sound: %d", int32(bSound1));
	}

};

void boss_moroesAI::TryCastSmokeBomb(const uint32 uiDiff)
{
	if (m_SmokeBombTimer < uiDiff)
	{
		if (Unit* pTarget = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, nullptr, SELECT_FLAG_PLAYER))
		{
			if (DoCastSpellIfCan(pTarget, SPELL_SMOKE_BOMB) == CAST_OK)
				m_SmokeBombTimer = urand(15 * IN_MILLISECONDS, 18 * IN_MILLISECONDS);
		}
	}
	else
		m_SmokeBombTimer -= uiDiff;
}

void boss_moroesAI::TryCastGlitteringDust(const uint32 uiDiff)
{
	if (m_GlitteringDustTimer < uiDiff)
	{
		if (DoCastSpellIfCan(m_creature->GetVictim(), SPELL_GLITTERING_DUST) == CAST_OK)
		{
			Unit* pSecond = m_creature->SelectAttackingTarget(ATTACKING_TARGET_TOPAGGRO, 1, nullptr, SELECT_FLAG_PLAYER);
			m_creature->GetThreatManager().modifyThreatPercent(m_creature->GetVictim(), -100);
			if (pSecond)
				m_creature->AI()->AttackStart(pSecond);
			m_GlitteringDustTimer = urand(20 * IN_MILLISECONDS, 26 * IN_MILLISECONDS);
		}
	}
	else
		m_GlitteringDustTimer -= uiDiff;
}

void boss_moroesAI::TryCastShuffleKick(const uint32 uiDiff, const uint32 MinDelay, const uint32 MaxDelay)
{
	if (m_ShuffleKickTimer < uiDiff)
	{
		if (Unit* pTarget = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, nullptr, SELECT_FLAG_PLAYER | SELECT_FLAG_IN_MELEE_RANGE))
		{
			if (DoCastSpellIfCan(pTarget, SPELL_SHUFFLE_KICK) == CAST_OK)
			{
				m_ShuffleKickTimer = urand(MinDelay * IN_MILLISECONDS, MaxDelay * IN_MILLISECONDS);
				DoCastSpellIfCan(pTarget, SPELL_AGONIZING_CONCUSSION, CF_TRIGGERED);
			}
		}
	}
	else
		m_ShuffleKickTimer -= uiDiff;
}

bool OnGossipSelect_boss_moroes(Player* pPlayer, Creature* pCreature, uint32 uiSender, uint32 uiAction)
{
	pCreature->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
	pPlayer->CLOSE_GOSSIP_MENU();

	if (uiAction == GOSSIP_ACTION_INFO_DEF + 1)
	{
		if (boss_moroesAI* ai = dynamic_cast<boss_moroesAI*>(pCreature->AI()))
			ai->StartBattle();
	}
	return true;
}

bool OnGossipHello_boss_moroes(Player* pPlayer, Creature* pCreature)
{
	if (InstanceData* pInstance = pCreature->GetInstanceData())
	{
		if (pInstance->GetData(DATA_BROOD_QUEEN_ARAXXNA) == DONE && pInstance->GetData(DATA_BLACKWALD_II) == DONE && pInstance->GetData(DATA_CLAWLORD_HOWLFANG) == DONE &&
			pInstance->GetData(DATA_GRIZIKIL) == DONE)
		{
			pPlayer->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "I am here to challenge you.", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
			pPlayer->SEND_GOSSIP_MENU(61226, pCreature->GetGUID());
		}
		else
			pPlayer->SEND_GOSSIP_MENU(61225, pCreature->GetGUID());
		return true;
	}
	return false;
}

CreatureAI* GetAI_boss_moroes(Creature* pCreature)
{
	return new boss_moroesAI(pCreature);
}

void AddSC_boss_moroes()
{
	Script* newscript;

	newscript = new Script;
	newscript->Name = "boss_moroes";
	newscript->GetAI = &GetAI_boss_moroes;
	newscript->pGossipHello = &OnGossipHello_boss_moroes;
	newscript->pGossipSelect = &OnGossipSelect_boss_moroes;
	newscript->RegisterSelf();
}

} // namespace mod_lower_karazhan_halls