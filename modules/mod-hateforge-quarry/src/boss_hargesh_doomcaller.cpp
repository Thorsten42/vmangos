// SPDX-License-Identifier: GPL-2.0-or-later

#include "scriptPCH.h"

namespace mod_hateforge_quarry
{



struct Location
{
    float m_fX{}, m_fY{}, m_fZ{}, m_fO{};
};

static const Location vfSpawnPoint[] =
{
    { -8300.825195f, -3735.292725f, 138.12f, 6.020778f },
    { -8283.150391f, -3740.716309f, 137.77f, 2.820284f }
};

static constexpr uint32 NPC_HARGESH_DOOMCALLER{ 60737 };
static constexpr uint32 NPC_FACELESS_TERROR{ 60738 };

static constexpr uint32 SPELL_IMMOLATE{ 11668 };
static constexpr uint32 SPELL_SHADOW_BOLT_VOLLEY{ 27646 };
static constexpr uint32 SPELL_SHADOW_BOLT{ 12739 };
static constexpr uint32 SPELL_IMMUNE_ALL{ 29230 };
static constexpr uint32 SPELL_SHADOW_CHANNELING{ 12380 };

static constexpr int32 VOICE_SCRIPT_AGGRO{ -1999959 };
static constexpr int32 VOICE_SCRIPT_PHASE2{ -1999960 };
static constexpr int32 VOICE_SCRIPT_DIED{ -1999961 };


class boss_hargesh_doomcallerAI : public ScriptedAI
{
public:
    explicit boss_hargesh_doomcallerAI(Creature* pCreature) : ScriptedAI(pCreature)
    {
        boss_hargesh_doomcallerAI::Reset();
    }

private:

    bool m_bPhaseTwo{};
    bool m_bAddsAreDead{};

    uint32 m_uiImmolate_Timer{};
    uint32 m_uiShadowBoltVolley_Timer{};
    uint32 m_uiShadowBolt_Timer{};
    uint32 m_uiCheckIfAddsAreDead_Timer{};

    std::vector<ObjectGuid> m_vFacelessTerror;

public:
    void Reset() override
    {
        m_uiImmolate_Timer = 30000;
        m_uiShadowBoltVolley_Timer = 60000;
        m_uiShadowBolt_Timer = 10000;
        m_uiCheckIfAddsAreDead_Timer = 500;

        m_bPhaseTwo = false;
        m_bAddsAreDead = false;

        m_creature->RemoveAurasDueToSpell(SPELL_IMMUNE_ALL);

        DespawnFacelessTerror();
    }

    void Aggro(Unit* /*pWho*/) override
    {
        DoScriptText(VOICE_SCRIPT_AGGRO, m_creature);
    }

    void JustDied(Unit* /*pKiller*/) override
    {
        DoScriptText(VOICE_SCRIPT_DIED, m_creature);
        DespawnFacelessTerror();
    }

    void EnterEvadeMode() override
    {
        m_creature->RemoveAurasDueToSpell(SPELL_SHADOW_CHANNELING);
        m_creature->RemoveAurasDueToSpell(SPELL_IMMUNE_ALL);
        m_creature->SetRooted(false);
        m_creature->ClearUnitState(UNIT_STAT_ROOT);

        ScriptedAI::EnterEvadeMode();
    }

    void CastImmolate(const uint32& uiDiff)
    {
        if (m_uiImmolate_Timer < uiDiff)
        {
            if (DoCastSpellIfCan(m_creature->GetVictim(), SPELL_IMMOLATE) == CanCastResult::CAST_OK)
            {
                m_uiImmolate_Timer = 30000;
            }
        }
        else
        {
            m_uiImmolate_Timer -= uiDiff;
        }
    }

    void CastShadowBoltVolley(const uint32& uiDiff)
    {
        if (m_uiShadowBoltVolley_Timer < uiDiff)
        {
            if (DoCastSpellIfCan(m_creature->GetVictim(), SPELL_SHADOW_BOLT_VOLLEY) == CanCastResult::CAST_OK)
            {
                m_uiShadowBoltVolley_Timer = 90000;
            }
        }
        else
        {
            m_uiShadowBoltVolley_Timer -= uiDiff;
        }
    }

    void CastShadowBolt(const uint32& uiDiff)
    {
        if (m_uiShadowBolt_Timer < uiDiff)
        {
            if (DoCastSpellIfCan(m_creature->GetVictim(), SPELL_SHADOW_BOLT) == CanCastResult::CAST_OK)
            {
                m_uiShadowBolt_Timer = 10000;
            }
        }
        else
        {
            m_uiShadowBolt_Timer -= uiDiff;
        }
    }

    void PhaseTwo()
    {
        // Once: the immunity, root and channel are cast a single time, whether or not a Terror finds a target.
        m_bPhaseTwo = true;

        m_creature->CastSpell(m_creature, SPELL_IMMUNE_ALL, true);

        m_creature->ClearTarget();
        m_creature->StopMoving();
        m_creature->AddUnitState(UNIT_STAT_ROOT);
        m_creature->SetRooted(true);

        m_creature->CastSpell(m_creature, SPELL_SHADOW_CHANNELING, true);

        // One Terror on each spawn point, each attacking a random unit of his threat list (one in the fight).
        for (const auto& spawnPoint : vfSpawnPoint)
        {
            if (Creature* pFacelessTerror{ m_creature->SummonCreature(NPC_FACELESS_TERROR,
                spawnPoint.m_fX, spawnPoint.m_fY, spawnPoint.m_fZ, spawnPoint.m_fO, TEMPSUMMON_MANUAL_DESPAWN) })
            {
                if (Unit* pTarget{ m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0) })
                {
                    pFacelessTerror->AI()->AttackStart(pTarget);
                }

                m_vFacelessTerror.push_back(pFacelessTerror->GetObjectGuid());
            }
        }

        DoScriptText(VOICE_SCRIPT_PHASE2, m_creature);
    }

    void CheckIfAddsAreDead(const uint32& uiDiff)
    {
        if (m_uiCheckIfAddsAreDead_Timer < uiDiff)
        {
            if (const auto map{ m_creature->GetMap() })
            {
                // Counted afresh on every pass; a Terror gone from the map counts as dead.
                size_t uiDeadCounter{};

                for (const auto& guid : m_vFacelessTerror)
                {
                    Creature* pCreature{ map->GetCreature(guid) };
                    if (!pCreature || !pCreature->IsAlive())
                    {
                        ++uiDeadCounter;
                    }
                }

                if (!m_vFacelessTerror.empty() && uiDeadCounter == m_vFacelessTerror.size()) // Check if all summoned adds are dead
                {
                    m_creature->RemoveAurasDueToSpell(SPELL_SHADOW_CHANNELING);
                    m_creature->RemoveAurasDueToSpell(SPELL_IMMUNE_ALL);
                    m_creature->SetRooted(false);
                    m_creature->ClearUnitState(UNIT_STAT_ROOT);
                    m_creature->AddThreat(m_creature->GetVictim(), 10.f);

                    m_bAddsAreDead = true;
                }
            }

            m_uiCheckIfAddsAreDead_Timer = 500;
        }
        else
        {
            m_uiCheckIfAddsAreDead_Timer -= uiDiff;
        }
    }

    void DespawnFacelessTerror()
    {
        if (!m_vFacelessTerror.empty())
        {
            if (const auto map{ m_creature->GetMap() })
            {
                for (const auto& guid : m_vFacelessTerror)
                {
                    if (Creature* pCreature{ map->GetCreature(guid) })
                    {
                        if (TemporarySummon* tmpSumm{ static_cast<TemporarySummon*>(pCreature) })
                        {
                            tmpSumm->UnSummon();
                        }
                    }
                }

                m_vFacelessTerror.clear();
            }
        }
    }

    void UpdateAI(const uint32 uiDiff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (m_creature->GetPositionZ() < 135.f)
        {
            boss_hargesh_doomcallerAI::EnterEvadeMode();
            return;
        }

        if (!m_bPhaseTwo || m_bAddsAreDead)
        {
            CastImmolate(uiDiff);
            CastShadowBoltVolley(uiDiff);
            CastShadowBolt(uiDiff);
        }

        if (m_creature->HealthBelowPct(60) && !m_bPhaseTwo)
        {
            PhaseTwo();
        }

        if (!m_bAddsAreDead)
        {
            CheckIfAddsAreDead(uiDiff);
        }

        DoMeleeAttackIfReady();
    }
};

CreatureAI* GetAI_boss_hargesh_doomcaller(Creature* pCreature)
{
    return new boss_hargesh_doomcallerAI(pCreature);
}


class npc_faceless_terrorAI : public ScriptedAI
{
public:
    explicit npc_faceless_terrorAI(Creature* pCreature) : ScriptedAI(pCreature)
    {
        npc_faceless_terrorAI::Reset();
    }

private:
    bool m_bCalledEvade{};
    uint32 m_uiRaidWipeCheck_Timer{};

public:
    void Reset() override
    {
        m_bCalledEvade = false;
        m_uiRaidWipeCheck_Timer = 5000;
    }

    Creature* GetHargesh() const
    {
        if (!m_creature->IsTemporarySummon())
            return nullptr;

        if (Creature* pSummoner{ m_creature->GetMap()->GetCreature(static_cast<TemporarySummon*>(m_creature)->GetSummonerGuid()) })
        {
            if (pSummoner->GetEntry() == NPC_HARGESH_DOOMCALLER)
                return pSummoner;
        }

        return nullptr;
    }

    void CheckForRaidWipe(const uint32& uiDiff)
    {
        if (m_uiRaidWipeCheck_Timer < uiDiff)
        {
            // Raid wipe: Har'gesh evades only when no live player (GMs not counted) is left within 250 yd of him.
            if (Creature* pHargesh{ GetHargesh() })
            {
                if (pHargesh->IsAlive() && pHargesh->IsInCombat() && !pHargesh->FindNearestPlayer(250.f))
                {
                    // His own override, so the void's root and auras come off with the evade.
                    if (CreatureAI* pHargeshAI{ pHargesh->AI() })
                    {
                        pHargeshAI->EnterEvadeMode();
                        m_bCalledEvade = true;
                    }
                }
            }

            m_uiRaidWipeCheck_Timer = 5000;
        }
        else
        {
            m_uiRaidWipeCheck_Timer -= uiDiff;
        }
    }

    void UpdateAI(const uint32 uiDiff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
        {
            if (!m_bCalledEvade)
            {
                CheckForRaidWipe(uiDiff);
            }
        }
        else
        {
            DoMeleeAttackIfReady();
        }
    }
};

CreatureAI* GetAI_npc_faceless_terror(Creature* pCreature)
{
    return new npc_faceless_terrorAI(pCreature);
}


void AddSC_boss_hargesh_doomcaller()
{
    Script* pNewscript;

    pNewscript = new Script;
    pNewscript->Name = "boss_hargesh_doomcaller";
    pNewscript->GetAI = &GetAI_boss_hargesh_doomcaller;
    pNewscript->RegisterSelf();

    pNewscript = new Script;
    pNewscript->Name = "npc_faceless_terror";
    pNewscript->GetAI = &GetAI_npc_faceless_terror;
    pNewscript->RegisterSelf();
}

} // namespace mod_hateforge_quarry
