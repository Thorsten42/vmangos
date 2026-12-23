/*
 * Copyright (C) 2021-2022 Nolin (nolin.nolin.nolin.nolin@gmail.org)
 *
 * This is private software and may not be shared under any circumstances,
 * absent permission of Nolin.
 */

#include "scriptPCH.h"

namespace mod_stratholme
{

struct Location
{
    float m_fX{}, m_fY{}, m_fZ{}, m_fO{};
};

static constexpr uint8 NUMBER_OF_ADDS{ 8 };
static const Location vfSpawnPoints[NUMBER_OF_ADDS] =
{
    { 3413.55f, -3041.98f, 136.53f, 5.33f },
    { 3427.16f, -3036.51f, 136.54f, 4.54f },
    { 3440.08f, -3044.79f, 136.54f, 3.77f },
    { 3443.54f, -3059.70f, 136.54f, 2.98f },
    { 3435.39f, -3072.69f, 136.54f, 2.18f },
    { 3420.36f, -3076.07f, 136.54f, 1.41f },
    { 3407.22f, -3067.97f, 136.54f, 0.61f },
    { 3403.84f, -3052.83f, 136.54f, 6.11f }
};

static constexpr uint32 SPELL_HOLY_LIGHT{ 25292 };
static constexpr uint32 SPELL_HOLY_SHOCK{ 25902 };
static constexpr uint32 SPELL_HOLY_STRIKE{ 17284 };

static constexpr uint32 NPC_FALLEN_SPIRIT{ 2000013 };

class boss_sc_attunementAI : public ScriptedAI
{
public:
    explicit boss_sc_attunementAI(Creature* pCreature) : ScriptedAI(pCreature)
    {
        boss_sc_attunementAI::Reset();
    }

private:
    uint32 m_uiHolyLight_Timer{};
    uint32 m_uiHolyShock_Timer{};
    uint32 m_uiHolyStrike_Timer{};

    GuidList m_lFallenSpirits;

    // ONE until the 75 % summon, then TWO: melee only. Phases THREE to FIVE (Divine Shield and Blade Storm when the
    // spirits are dead, the horsemen's call, the 25 % summon) are not built: the rows build phase ONE only.
    enum class Phase : uint8
    {
        ONE,
        TWO
    };

    Phase m_Phase{};

public:
    void Reset() override
    {
        m_uiHolyLight_Timer = urand(20000, 35000);
        m_uiHolyShock_Timer = 20000;
        m_uiHolyStrike_Timer = 10000;

        m_Phase = Phase::ONE;

        DespawnAdds();
    }

    void Aggro(Unit* /*pWho*/) override
    {
        m_creature->MonsterYell("The Scarlet Crusade stands tall. Come minions of the Scourge and face the Light's might!");
    }

    void JustDied(Unit* /*pWho*/) override
    {
        DespawnAdds();
    }

    void SetPhase(Phase phase)
    {
        m_Phase = phase;
    }

    Phase IsPhase() const
    {
        return m_Phase;
    }

    void CastHolyLight(const uint32& uiDiff, const uint32& uiMinTimer, const uint32& uiMaxTimer) // TODO: Doesn't cast, it's instant atm
    {
        if (m_uiHolyLight_Timer < uiDiff)
        {
            const int32 iMaxHealth{ int32(m_creature->GetMaxHealth()) };
            m_creature->CastCustomSpell(m_creature, SPELL_HOLY_LIGHT, &iMaxHealth, nullptr, nullptr, true);

            m_uiHolyLight_Timer = urand(uiMinTimer, uiMaxTimer);
        }
        else
        {
            m_uiHolyLight_Timer -= uiDiff;
        }
    }

    void DoHolyShock(const uint32& uiDiff, const uint32& uiTimer)
    {
        if (m_uiHolyShock_Timer < uiDiff)
        {
            if (Unit* pVictim{ m_creature->SelectAttackingTarget(ATTACKING_TARGET_BOTTOMAGGRO, 0) })
            {
                const int32 iDamage{ irand(3000, 3500) };
                m_creature->CastCustomSpell(pVictim, SPELL_HOLY_SHOCK, &iDamage, nullptr, nullptr, true);

                m_uiHolyShock_Timer = uiTimer;
            }
        }
        else
        {
            m_uiHolyShock_Timer -= uiDiff;
        }
    }

    // Holy Strike 17284 costs 75 mana and Dathrohan has none (creature_template 2000092 mana 0).
    // CreatureAI::CanCastSpell refuses it on power (CAST_FAIL_POWER), where Spell::CheckPower lets a creature
    // without mana cast. A creature without mana therefore skips the AI's pre-check (CF_FORCE_CAST);
    // Spell::CheckCast still checks range, LOS and his state. A failed cast waits the 10 s.
    void DoHolyStrike(const uint32& uiDiff, const uint32& uiTimer)
    {
        if (m_uiHolyStrike_Timer < uiDiff)
        {
            const uint32 castFlags{ m_creature->GetCreateMana() ? 0u : uint32(CF_FORCE_CAST) };
            if (DoCastSpellIfCan(m_creature->GetVictim(), SPELL_HOLY_STRIKE, castFlags) == CAST_OK)
            {
                m_uiHolyStrike_Timer = uiTimer;
            }
        }
        else
        {
            m_uiHolyStrike_Timer -= uiDiff;
        }
    }

    // A spirit is unsummoned only when it is a temporary summon: the cast below is unchecked.
    void SummonAdds()
    {
        for (uint8 i{ 0 }; i < NUMBER_OF_ADDS; ++i)
        {
            if (Creature* pFallenSpirit{ m_creature->SummonCreature(NPC_FALLEN_SPIRIT,
                vfSpawnPoints[i].m_fX,
                vfSpawnPoints[i].m_fY,
                vfSpawnPoints[i].m_fZ,
                vfSpawnPoints[i].m_fO,TEMPSUMMON_MANUAL_DESPAWN) })
            {
                m_lFallenSpirits.push_back(pFallenSpirit->GetObjectGuid());

                pFallenSpirit->GetMotionMaster()->MoveChase(m_creature);
            }
        }
    }

    void DespawnAdds()
    {
        if (!m_lFallenSpirits.empty())
        {
            if (const auto map{ m_creature->GetMap() })
            {
                for (const auto& guid : m_lFallenSpirits)
                {
                    if (Creature* pCreature{ map->GetCreature(guid) })
                    {
                        if (pCreature->IsTemporarySummon())
                        {
                            static_cast<TemporarySummon*>(pCreature)->UnSummon();
                        }
                    }
                }

                m_lFallenSpirits.clear();
            }
        }
    }

    void UpdateAI(const uint32 uiDiff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (IsPhase() == Phase::ONE)
        {
            CastHolyLight(uiDiff, 15000, 30000);
            DoHolyShock(uiDiff, 20000);
            DoHolyStrike(uiDiff, 10000);

            if (m_creature->HealthBelowPct(75))
            {
                m_creature->MonsterSay(66109);
                SummonAdds();
                SetPhase(Phase::TWO);
            }
        }

        DoMeleeAttackIfReady();
    }
};

CreatureAI* GetAI_boss_sc_attunement(Creature* pCreature)
{
    return new boss_sc_attunementAI(pCreature);
}


static constexpr uint32 NPC_HIGHLORD_MOGRAINE{ 2000093 };
static constexpr uint32 NPC_SIR_ZELIEK{ 2000094 };
static constexpr uint32 NPC_THANE_KORTHAZZ{ 2000095 };
static constexpr uint32 NPC_LADY_BLAUMEUX{ 2000096 };

static constexpr uint32 SPELL_KNOCKBACK{ 28438 };

struct npc_horsemen_spiritAI : public ScriptedAI
{
    explicit npc_horsemen_spiritAI(Creature* pCreature) : ScriptedAI(pCreature)
    {
        npc_horsemen_spiritAI::Reset();
    }

    uint32 m_uiKnockback_Timer{};

    void Reset() override
    {
        m_uiKnockback_Timer = 500;

        // TODO: Make them non-attackable, non-targetable and ignore any aggro
    }

    void DespawnHorsemen(const uint32& uiDiff)
    {
        // TODO: Despawn Horsemen after 15s
    }

    void DoKnockback(const uint32& uiDiff)
    {
        if (m_uiKnockback_Timer < uiDiff)
        {
            Map::PlayerList const& PlayerList{ m_creature->GetMap()->GetPlayers() };
            if (!PlayerList.isEmpty())
            {
                for (const auto& itr : PlayerList)
                {
                    if (Player* pPlayer{ itr.getSource() })
                    {
                        if ((m_creature->GetDistance3dToCenter(pPlayer) < 3.f) && pPlayer->IsAlive() && !pPlayer->IsGameMaster())
                        {
                            if (DoCastSpellIfCan(m_creature, SPELL_KNOCKBACK) == CAST_OK)
                            {
                                // Do we want to do something?
                            }
                        }
                    }
                }
            }

            m_uiKnockback_Timer = 500;
        }
        else
        {
            m_uiKnockback_Timer -= uiDiff;
        }
    }

    void UpdateAI(const uint32 uiDiff) override
    {
        DoKnockback(uiDiff);
    }
};

CreatureAI* GetAI_npc_horsemen_spirit(Creature* pCreature)
{
    return new npc_horsemen_spiritAI(pCreature);
}


void AddSC_boss_sc_attunement()
{
    Script* newscript{};

    newscript = new Script;
    newscript->Name = "duplicate_dathrohan_balnazzar";
    newscript->GetAI = &GetAI_boss_sc_attunement;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "npc_horsemen_spirit";
    newscript->GetAI = &GetAI_npc_horsemen_spirit;
    newscript->RegisterSelf();
}

} // namespace mod_stratholme
