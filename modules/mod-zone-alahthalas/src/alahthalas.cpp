// SPDX-License-Identifier: GPL-2.0-or-later
#include "scriptPCH.h"

namespace mod_zone_alahthalas
{

enum
{
    NPC_VESTIA = 60666,
    NPC_FURIOUS_OGRE = 60430,
    NPC_TUWHAK = 60431,
    NPC_INVISIBLE_CONTROLLER = 10,
    NPC_BOWL_CREDIT = 60318,
    QUEST_SACRED_WATER = 40382
};

// The bowl is free for a player with the quest when no controller of an earlier use is within 40 yd of him: the controller
// lives 110 s, past the credit at 103 s, so a second use cannot start while one runs.
static bool IsBowlFree(Player* pPlayer)
{
    return pPlayer->GetQuestStatus(QUEST_SACRED_WATER) == QUEST_STATUS_INCOMPLETE && !pPlayer->FindNearestCreature(NPC_INVISIBLE_CONTROLLER, 40.0F);
}

bool GOHello_go_sacred_water(Player* pPlayer, GameObject* pGo)
{
    if (pGo->GetEntry() == 2010815 && IsBowlFree(pPlayer))
    {
        pPlayer->ADD_GOSSIP_ITEM(GOSSIP_ICON_DOT, "Use Bowl of Sacred Water.", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
        pPlayer->SEND_GOSSIP_MENU(100304, pGo->GetGUID());
    }
    return true;
}

bool GOSelect_go_sacred_water(Player* pPlayer, GameObject* pGo, uint32 sender, uint32 action)
{
    if (action == GOSSIP_ACTION_INFO_DEF + 1)
    {
        if (pGo->GetEntry() == 2010815)
        {
            if (!IsBowlFree(pPlayer))
            {
                pPlayer->CLOSE_GOSSIP_MENU();
                return false;
            }

            // an active controller keeps the bowl's cells updated for the whole event, with or without a player near
            pGo->SummonCreature(NPC_INVISIBLE_CONTROLLER, pGo->GetPositionX(), pGo->GetPositionY(), pGo->GetPositionZ(), pGo->GetOrientation(), TEMPSUMMON_TIMED_COMBAT_OR_CORPSE_DESPAWN, 110 * IN_MILLISECONDS, true);

            Creature* vestia = pGo->SummonCreature(NPC_VESTIA, -4496.34F, 1281.63F, 127.91F, 4.25F, TEMPSUMMON_TIMED_DESPAWN, 180 * IN_MILLISECONDS);
            if (!vestia)
            {
                pPlayer->CLOSE_GOSSIP_MENU();
                return false;
            }

            vestia->m_Events.AddLambdaEventAtOffset([vestia]()
                {
                    if (vestia)
                    {
                        vestia->SetWalk(true);
                        vestia->GetMotionMaster()->MovePoint(0, -4505.66F, 1265.37F, 127.57F);
                    }
                }, 5000);
            vestia->m_Events.AddLambdaEventAtOffset([vestia]()
                {
                    if (vestia)
                    {
                        vestia->CastSpell(vestia, 23017, false); // Arcane Channeling
                        vestia->MonsterSay("This is it, keep me safe!");
                    }
                }, 13000);
            pGo->m_Events.AddLambdaEventAtOffset([pGo]()
                {
                    if (Creature* pOgre1 = pGo->SummonCreature(NPC_FURIOUS_OGRE, -4496.34F, 1281.63F, 127.91F, 4.25F, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 2 * MINUTE * IN_MILLISECONDS))
                        if (Player* pPlayer = pOgre1->FindNearestHostilePlayer(50.0f))
                            pOgre1->AI()->AttackStart(pPlayer);
                }, 15000);
            pGo->m_Events.AddLambdaEventAtOffset([pGo]()
                {
                    if (Creature* pOgre2 = pGo->SummonCreature(NPC_FURIOUS_OGRE, -4496.34F, 1281.63F, 127.91F, 4.25F, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 2 * MINUTE * IN_MILLISECONDS))
                        if (Player* pPlayer = pOgre2->FindNearestHostilePlayer(50.0f))
                            pOgre2->AI()->AttackStart(pPlayer);
                }, 30000);
            vestia->m_Events.AddLambdaEventAtOffset([vestia]()
                {
                    vestia->CastSpell(vestia, 23017, false); // Arcane Channeling
                    vestia->MonsterSay("Mother moon, I call upon you to restore this sacred water, our negligence caused this defilement to happen and we humbly beg your forgiveness.");
                }, 31000);
            pGo->m_Events.AddLambdaEventAtOffset([pGo]()
                {
                    if (Creature* pOgre3 = pGo->SummonCreature(NPC_FURIOUS_OGRE, -4496.34F, 1281.63F, 127.91F, 4.25F, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 2 * MINUTE * IN_MILLISECONDS))
                        if (Player* pPlayer = pOgre3->FindNearestHostilePlayer(50.0f))
                            pOgre3->AI()->AttackStart(pPlayer);
                }, 45000);
            vestia->m_Events.AddLambdaEventAtOffset([vestia]()
                {
                    if (vestia)
                    {
                        vestia->CastSpell(vestia, 23017, false); // Arcane Channeling
                        vestia->MonsterSay("Bless us with the light of the moon and restore these waters to their former glory so that your love can be shared even to our wayward kin!");
                    }
                }, 46000);
            pGo->m_Events.AddLambdaEventAtOffset([pGo]()
                {
                    if (Creature* pTuwhak = pGo->SummonCreature(NPC_TUWHAK, -4496.34F, 1281.63F, 127.91F, 4.25F, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 2 * MINUTE * IN_MILLISECONDS))
                    {
                        pTuwhak->MonsterYell("Tu'whak smack tiny people! Leave Tu'whak toilet alone!");
                        if (Player* pPlayer = pTuwhak->FindNearestHostilePlayer(50.0f))
                            pTuwhak->AI()->AttackStart(pPlayer);
                    }
                }, 60000);
            vestia->m_Events.AddLambdaEventAtOffset([vestia]()
                {
                    vestia->CastSpell(vestia, 1449, false);
                }, 100000);
            // the credit runs from the bowl's queue with the user's guid: it does not depend on his own event queue, and it
            // reaches the members of his group inside the group reward distance only
            pGo->m_Events.AddLambdaEventAtOffset([pGo, playerGuid = pPlayer->GetObjectGuid()]()
                {
                    Player* player = pGo->GetMap()->GetPlayer(playerGuid);
                    if (!player)
                        return;

                    Creature* vestia = player->FindNearestCreature(NPC_VESTIA, 30.0F);
                    if (vestia)
                    {
                        vestia->HandleEmote(EMOTE_ONESHOT_KNEEL);
                        vestia->MonsterSay("It is done. Please go back to Feathermoon Stronghold. I shall meet you there.");
                    }
                    player->RewardPlayerAndGroupAtEvent(NPC_BOWL_CREDIT, player);
                }, 103000);
        }
    }
    pPlayer->CLOSE_GOSSIP_MENU();
    return false;
}

enum
{
    NPC_FELSTONE_GUARDINA_1 = 60426,
    NPC_FELSTONE_GUARDINA_2 = 60427,
    NPC_DRALOX_FELSTAR = 60425,
    QUEST_BREAKING_THE_FELSTAR = 40377,
    GO_CORRUPTED_FELSTONE = 2010883,
    NPC_EVENT_TRIGGER = 604250,
    NPC_HELPER = 60429,
    FELSTONE_PHASE_LIMIT = 600,     // seconds a wave or Dra'lox may stand before the event resets
    FELSTONE_PLAYER_RANGE = 100     // yards from the trigger in which a player with the quest keeps the event going
};

static float firstWaveCoords[2][5] =
{
    {NPC_FELSTONE_GUARDINA_1, 3549.72f, -1560.13f, 169.80f, 3.85f},
    {NPC_FELSTONE_GUARDINA_2, 3558.34f, -1567.86f, 172.00f, 3.37f}
};

static float secondWaveCoords[2][5] =
{
    {NPC_FELSTONE_GUARDINA_1, 3558.34f, -1567.86f, 172.00f, 3.37f},
    {NPC_FELSTONE_GUARDINA_2, 3549.72f, -1560.13f, 169.80f, 3.85f}
};

static float lastWaveCoords[3][5] =
{
    {NPC_HELPER, 3515.17f, -1600.66f, 169.37f, 2.76f},
    {NPC_HELPER, 3533.07f, -1603.13f, 172.10f, 1.40f},
    {NPC_HELPER, 3526.66f, -1601.96f, 170.83f, 1.73f},
};

/*####
# npc_triggerQuest40377
####*/

// The event's phases: 1 and 2 the guardian waves, 3 Dra'lox. Once a second the trigger moves on when the phase's units are
// gone, and resets when no living player with the quest is within 100 yd or a phase has stood 600 s. The wave units and
// Dra'lox are summoned active, so the trigger's cells keep updating while they stand.
struct npc_triggerQuest40377AI : public ScriptedAI
{
    explicit npc_triggerQuest40377AI(Creature* pCreature) : ScriptedAI(pCreature), m_phase(0), m_helpersCalled(false), m_checkTimer(1000), m_phaseSeconds(0) {}

    uint32 m_phase;
    bool m_helpersCalled;
    uint32 m_checkTimer;
    uint32 m_phaseSeconds;
    ObjectGuid m_starterGuid;
    GuidList m_waveGuids;
    GuidList m_helperGuids;
    ObjectGuid m_draloxGuid;

    void Reset() override {}

    bool IsEventActive() const { return m_phase != 0; }

    // the player who started the event, while he is alive with the quest incomplete
    Player* GetStarter()
    {
        Player* pPlayer = m_creature->GetMap()->GetPlayer(m_starterGuid);
        if (pPlayer && pPlayer->IsAlive() && pPlayer->IsCurrentQuest(QUEST_BREAKING_THE_FELSTAR, 1))
            return pPlayer;
        return nullptr;
    }

    bool IsQuestPlayerNear()
    {
        for (auto const& ref : m_creature->GetMap()->GetPlayers())
        {
            Player* pPlayer = ref.getSource();
            if (pPlayer && pPlayer->IsAlive() && pPlayer->IsCurrentQuest(QUEST_BREAKING_THE_FELSTAR, 0) && m_creature->IsWithinDistInMap(pPlayer, float(FELSTONE_PLAYER_RANGE)))
                return true;
        }
        return false;
    }

    // a phase goes on with the starter of the last one only while he is in the world (on any map); one who has logged out
    // is forgotten, so the waves after his return do not seek him
    void KeepStarterIfInWorld()
    {
        if (!ObjectAccessor::FindPlayer(m_starterGuid))
            m_starterGuid.Clear();
    }

    void SummonWave(float (&coords)[2][5])
    {
        KeepStarterIfInWorld();
        m_waveGuids.clear();
        Player* pStarter = GetStarter();
        for (auto const& coord : coords)
        {
            if (Creature* pSummoned = m_creature->SummonCreature(uint32(coord[0]), coord[1], coord[2], coord[3], coord[4], TEMPSUMMON_CORPSE_DESPAWN, 0, true))
            {
                m_waveGuids.push_back(pSummoned->GetObjectGuid());
                if (pStarter)
                    pSummoned->AI()->AttackStart(pStarter);
            }
        }
    }

    bool IsWaveDead()
    {
        for (auto const& guid : m_waveGuids)
            if (Creature* pSummoned = m_creature->GetMap()->GetCreature(guid))
                if (pSummoned->IsAlive())
                    return false;
        return true;
    }

    void StartEvent(Player* pPlayer)
    {
        m_starterGuid = pPlayer->GetObjectGuid();
        m_phase = 1;
        m_phaseSeconds = 0;
        m_checkTimer = 1000;
        m_helpersCalled = false;
        SummonWave(firstWaveCoords);
    }

    void StartDralox()
    {
        KeepStarterIfInWorld();
        m_phase = 3;
        m_phaseSeconds = 0;
        m_waveGuids.clear();
        Creature* pDralox = m_creature->SummonCreature(NPC_DRALOX_FELSTAR, 3553.80F, -1561.09F, 170.19F, 4.09F, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 9 * IN_MILLISECONDS, true);
        if (!pDralox)
        {
            EndEvent();
            return;
        }

        m_draloxGuid = pDralox->GetObjectGuid();
        if (Player* pStarter = GetStarter())
        {
            pDralox->AI()->AttackStart(pStarter);
            pDralox->MonsterSay("Get away from that Felstone! It is crucial to my plans!");
        }
    }

    // Dra'lox's health is below 75 %: the three helpers come, once per event
    void CallHelpers(Creature* pDralox)
    {
        if (m_phase != 3 || m_helpersCalled)
            return;

        m_helpersCalled = true;
        for (uint32 i = 0; i < 3; ++i)
        {
            if (Creature* pSummoned = m_creature->SummonCreature(NPC_HELPER, lastWaveCoords[i][1], lastWaveCoords[i][2], lastWaveCoords[i][3], lastWaveCoords[i][4], TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 120 * IN_MILLISECONDS))
            {
                m_helperGuids.push_back(pSummoned->GetObjectGuid());
                pSummoned->AI()->AttackStart(pDralox);
                if (i == 0)
                    pSummoned->MonsterSay("You do not stand alone friend! Let's take this creature down!");
            }
        }
    }

    void EndEvent()
    {
        m_waveGuids.push_back(m_draloxGuid);
        for (auto const& guid : m_waveGuids)
            if (Creature* pSummoned = m_creature->GetMap()->GetCreature(guid))
                pSummoned->DespawnOrUnsummon();

        if (Creature* pHelper = m_creature->FindNearestCreature(NPC_HELPER, 200.0f))
            pHelper->MonsterSay("We will warn the Sentinels about the Felstone, go now!");
        for (auto const& guid : m_helperGuids)
            if (Creature* pHelper = m_creature->GetMap()->GetCreature(guid))
                pHelper->DespawnOrUnsummon(5000);

        m_phase = 0;
        m_phaseSeconds = 0;
        m_helpersCalled = false;
        m_starterGuid.Clear();
        m_draloxGuid.Clear();
        m_waveGuids.clear();
        m_helperGuids.clear();
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_phase)
            return;

        if (m_checkTimer > diff)
        {
            m_checkTimer -= diff;
            return;
        }
        m_checkTimer = 1000;

        if (++m_phaseSeconds > FELSTONE_PHASE_LIMIT || !IsQuestPlayerNear())
        {
            EndEvent();
            return;
        }

        switch (m_phase)
        {
            case 1:
                if (IsWaveDead())
                {
                    m_phase = 2;
                    m_phaseSeconds = 0;
                    SummonWave(secondWaveCoords);
                }
                break;
            case 2:
                if (IsWaveDead())
                    StartDralox();
                break;
            case 3:
                // Dra'lox's corpse goes 9 s after his death
                if (!m_creature->GetMap()->GetCreature(m_draloxGuid))
                    EndEvent();
                break;
        }
    }
};

CreatureAI* GetAI_npc_triggerQuest40377(Creature* pCreature)
{
    return new npc_triggerQuest40377AI(pCreature);
}

bool GOHello_go_felstone(Player* pPlayer, GameObject* pGo)
{
    if (pGo->GetEntry() == GO_CORRUPTED_FELSTONE)
    {
        if (pPlayer->GetQuestStatus(QUEST_BREAKING_THE_FELSTAR) == QUEST_STATUS_INCOMPLETE)
        {
            pPlayer->ADD_GOSSIP_ITEM(GOSSIP_ICON_DOT, "Inspect Felstone.", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
            pPlayer->SEND_GOSSIP_MENU(100304, pGo->GetGUID());
        }
    }
    return true;
}

bool GOSelect_go_felstone(Player* pPlayer, GameObject* pGo, uint32 sender, uint32 action)
{
    if (action == GOSSIP_ACTION_INFO_DEF + 1)
    {
        if (Creature* pCreature = pPlayer->FindNearestCreature(NPC_EVENT_TRIGGER, 100.0f))
        {
            if (npc_triggerQuest40377AI* pTriggerAI = dynamic_cast<npc_triggerQuest40377AI*>(pCreature->AI()))
            {
                if (pTriggerAI->IsEventActive())
                {
                    pPlayer->GetSession()->SendNotification("Event in progress!");
                    return false;
                }

                if (pGo->GetEntry() == GO_CORRUPTED_FELSTONE)
                {
                    pTriggerAI->StartEvent(pPlayer);
                }
            }
        }
    }
    pPlayer->CLOSE_GOSSIP_MENU();
    return false;
}

struct npc_dralox_felstarAI : public ScriptedAI
{
    npc_dralox_felstarAI(Creature* c) : ScriptedAI(c) { Reset(); }

    void Reset() {}
    void UpdateAI(const uint32 diff)
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        // below 75 % the trigger calls the helpers; it calls them once per event
        if (m_creature->GetHealthPercent() < 75.0f)
        {
            if (Creature* pCreature = m_creature->FindNearestCreature(NPC_EVENT_TRIGGER, 100.0f))
            {
                if (npc_triggerQuest40377AI* pTriggerAI = dynamic_cast<npc_triggerQuest40377AI*>(pCreature->AI()))
                    pTriggerAI->CallHelpers(m_creature);
            }
        }
        DoMeleeAttackIfReady();
    }
    void JustDied(Unit*) override
    {
        m_creature->MonsterSay("NO! Thousands of years of planning!");
    }
    void EnterCombat() {}
};

CreatureAI* GetAI_npc_dralox_felstar(Creature* _Creature) { return new npc_dralox_felstarAI(_Creature); }

bool QuestRewarded_npc_bolvar(Player* pPlayer, Creature* bolvar, Quest const* pQuest)
{
    if (!bolvar) return false;

    if (pQuest->GetQuestId() == 40379 && !pPlayer->FindNearestCreature(60667, 30.0F))
    {
        Creature* anduin = bolvar->FindNearestCreature(1747, 30.0F);        
        if (!anduin)
            return false;
        Creature* vereesa = bolvar->SummonCreature(60667, -8443.82F, 336.08F, 122.16F, 5.40F, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 50 * IN_MILLISECONDS);
        if (!vereesa)
            return false;

        bolvar->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);

        anduin->m_Events.AddLambdaEventAtOffset([anduin]() 
            {
            anduin->MonsterSay("Vereesa Windrunner, do your promise that from this day forward your people will join the Alliance and fight for it no matter the hardships it may bring?");
            anduin->HandleEmote(EMOTE_ONESHOT_TALK);
            }, 2000);
        vereesa->m_Events.AddLambdaEventAtOffset([vereesa]() 
            {
            vereesa->MonsterSay("Arrogance and isolation doomed my people once before, we thought ourselves invincible, and that was our undoing. We will not repeat the mistakes of the past. From this day, the Quel'Dorei will stand as one with the Alliance.");
            vereesa->HandleEmote(EMOTE_ONESHOT_KNEEL);
            }, 15000);
        anduin->m_Events.AddLambdaEventAtOffset([anduin]() 
            {
            anduin->MonsterSay("Well spoken. Well-spoken. Then it is my honor to officially proclaim the Quel'dorei of Alah'thalas a full-fledged member of the Grand Alliance!");
            anduin->HandleEmote(EMOTE_ONESHOT_APPLAUD);
            }, 30000);
        vereesa->m_Events.AddLambdaEventAtOffset([vereesa]() 
            {
            vereesa->MonsterSay("The honor is mine, and on behalf of my people I thank you all.");
            vereesa->HandleEmote(EMOTE_ONESHOT_TALK);
            }, 45000);
        bolvar->m_Events.AddLambdaEventAtOffset([bolvar]() 
            {
            bolvar->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER); 
            }, 50000);
    }
    return true;
}

bool QuestRewarded_npc_alunasha(Player* pPlayer, Creature* alunasha, Quest const* pQuest)
{
    if (!alunasha) return false;

    if (pQuest->GetQuestId() == 40384 && !pPlayer->FindNearestCreature(NPC_INVISIBLE_CONTROLLER, 50.0F))
    {
        Creature* controller = alunasha->SummonCreature(NPC_INVISIBLE_CONTROLLER, alunasha->GetPositionX(), alunasha->GetPositionY(), alunasha->GetPositionZ(), alunasha->GetOrientation(), TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 44 * IN_MILLISECONDS);
        if (!controller)
            return false;
        Creature* vereesa = alunasha->SummonCreature(60667, 4272.49F, -2815.05F, 82.31F, 2.62F, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 44 * IN_MILLISECONDS);
        if (!vereesa)
            return false;
        Creature* tyrande = alunasha->SummonCreature(60669, 4273.26F, -2807.21F, 82.31F, 3.48F, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 44 * IN_MILLISECONDS);
        if (!tyrande)
            return false;
        Creature* citizen= alunasha->FindNearestCreature(60436, 50.0F);
        if (!citizen)
            return false;

        alunasha->m_Events.AddLambdaEventAtOffset([alunasha]()
            {
                alunasha->MonsterYell("Mother Moon, we pray to you! Give these wayward children the blessing of your light and show them the path to your love! Let this water become the foundation for this Moonwell. Let its power bring harmony to both body and mind of those who bask in its light.");
                alunasha->HandleEmote(EMOTE_ONESHOT_TALK);
            }, 4000);

        alunasha->m_Events.AddLambdaEventAtOffset([alunasha]()
            {
                alunasha->CastSpell(alunasha, 13236, false);
            }, 5000);

        alunasha->m_Events.AddLambdaEventAtOffset([alunasha]()
            {
                alunasha->SummonGameObject(2010879, alunasha->GetPositionX()+6.05F, alunasha->GetPositionY()-0.31F, alunasha->GetPositionZ(), alunasha->GetOrientation(), 0.0f, 0.0f, 0.0f, 0.0f, 4, true);
                alunasha->SummonGameObject(1000233, alunasha->GetPositionX()+6.05F, alunasha->GetPositionY()-0.31F, alunasha->GetPositionZ(), alunasha->GetOrientation(), 0.0f, 0.0f, 0.0f, 0.0f, 8, true);
            }, 10000);

        alunasha->m_Events.AddLambdaEventAtOffset([alunasha]()
            {
                alunasha->SummonGameObject(2010880, alunasha->GetPositionX()+6.05F, alunasha->GetPositionY()-0.31F, alunasha->GetPositionZ(), alunasha->GetOrientation(), 0.0f, 0.0f, 0.0f, 0.0f, 30, true);
            }, 14000);

        alunasha->m_Events.AddLambdaEventAtOffset([alunasha]()
            {
                alunasha->CastSpell(alunasha, 5906, false);
            }, 18000);

        citizen->m_Events.AddLambdaEventAtOffset([citizen]()
            {
                citizen->MonsterSay("I feel...Renewed? Can the goddess do this?, Finally I can focus on casting better spells., This reminds me of the Sunwell.");
                citizen->HandleEmote(EMOTE_ONESHOT_TALK);
            }, 25000);

        vereesa->m_Events.AddLambdaEventAtOffset([vereesa]()
            {
                vereesa->MonsterSay("I feel so light. My mind is free from having to focus on not losing myself. I wish to thank you for all you have done. Know that you will always be considered a close friend of Quel'Dorei, and while we may not know what awaits us, I hope that we can call on you if the need arises.");
                vereesa->HandleEmote(EMOTE_ONESHOT_TALK);
            }, 30000);
    }
    return true;
}

bool QuestRewarded_npc_tyrande(Player* pPlayer, Creature* tyrande, Quest const* pQuest)
{
    if (!tyrande) return false;

    if (pQuest->GetQuestId() == 40383 && !pPlayer->FindNearestCreature(NPC_INVISIBLE_CONTROLLER, 50.0F))
    {
        tyrande->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);

        Creature* controller = tyrande->SummonCreature(NPC_INVISIBLE_CONTROLLER, tyrande->GetPositionX(), tyrande->GetPositionY(), tyrande->GetPositionZ(), tyrande->GetOrientation(), TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 160 * IN_MILLISECONDS);
        if (!controller)
            return false;
        Creature* vestia = tyrande->SummonCreature(60666, 9667.24F, 2527.82F, 1360.00F, 3.77F, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 160 * IN_MILLISECONDS);
        if (!vestia)
            return false;
        Creature* vereesa = tyrande->SummonCreature(60667, 9671.61F, 2524.67F, 1360.00F, 3.15F, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 160 * IN_MILLISECONDS);
        if (!vereesa)
            return false;

        vestia->m_Events.AddLambdaEventAtOffset([vestia]()
            {
                vestia->MonsterSay("High Priestess, the adventurer beside me, has proven a valuable ally and has worked tirelessly in order to assist us in purifying the Moonwell of Elder'thalas. In return, he only asks that we consider building a Moonwell in Alah'Thalas. I even brought a container filled with sacred water.");
                vestia->HandleEmote(EMOTE_ONESHOT_TALK);
            }, 1000);

        tyrande->m_Events.AddLambdaEventAtOffset([tyrande]()
            {
                tyrande->MonsterSay("I must stop you there Priestess. I thank you for your service on behalf of my people and the Goddess. But I have not forgotten what their people have done. Their reckless use of magic led not only to numerous catastrophes but almost to the destruction of the entire world. I have accepted them into the Alliance because they are not their ancestors, but that does not mean I will turn over the sacred waters of the Goddess to them.");
                tyrande->HandleEmote(EMOTE_ONESHOT_TALK);
            }, 15000);

        vestia->m_Events.AddLambdaEventAtOffset([vestia]()
            {
                vestia->MonsterSay("High Priestess, please, the Quel'dorei have changed, they only seek.");
                vestia->HandleEmote(EMOTE_ONESHOT_TALK);
            }, 30000);

        tyrande->m_Events.AddLambdaEventAtOffset([tyrande]()
            {
                tyrande->MonsterSay("I have made my decision, Priestess. These waters will be used to establish a new Moonwell where it is needed.");
                tyrande->HandleEmote(EMOTE_ONESHOT_TALK);
            }, 35000);

        vereesa->m_Events.AddLambdaEventAtOffset([vereesa]()
            {
                vereesa->MonsterSay("Pardon me, High Priestess.");
                vereesa->HandleEmote(EMOTE_ONESHOT_TALK);
            }, 40000);

        vereesa->m_Events.AddLambdaEventAtOffset([vereesa]()
            {
                vereesa->MonsterSay("I come on behalf of my people. I can no longer let others do the talking for me.");
                vereesa->HandleEmote(EMOTE_ONESHOT_BOW);
            }, 45000);

        tyrande->m_Events.AddLambdaEventAtOffset([tyrande]()
            {
                tyrande->MonsterSay("There is nothing to talk about, child.");
                tyrande->HandleEmote(EMOTE_ONESHOT_TALK);
            }, 55000);

        vereesa->m_Events.AddLambdaEventAtOffset([vereesa]()
            {
                vereesa->MonsterSay("Ten thousand years ago, my ancestors did unspeakable things, but now they are dead. Our kingdom has perished, along with our old ways. The mistakes they made haunt us to this day. We need a font of magic, not to use it, but to help us heal. If it helps, then the Sisterhood can manage the well.");
                vereesa->HandleEmote(EMOTE_ONESHOT_TALK);
            }, 60000);

        tyrande->m_Events.AddLambdaEventAtOffset([tyrande]()
            {
                tyrande->MonsterSay("You would give us authority over something in your homeland? And what prevents you from betraying us and taking the well? I sympathize with your people's loss and condition, but the Moonwell is sacred to us.");
                tyrande->HandleEmote(EMOTE_ONESHOT_TALK);
            }, 75000);

        vereesa->m_Events.AddLambdaEventAtOffset([vereesa]()
            {
                vereesa->MonsterSay("High Priestess, please! We are both parts of the Alliance, but more than that, we are kin. We have been arrogant in our ways, and we have paid for it dearly. We only seek one chance, a chance to prove that we can be better.");
                vereesa->HandleEmote(EMOTE_ONESHOT_TALK);
            }, 90000);

        vereesa->m_Events.AddLambdaEventAtOffset([vereesa]()
            {
                vereesa->MonsterSay("My people are dying, there are so few of us left, and this curse is slowly devouring us. I need your help to secure the future for them, for, without it, we will slowly succumb to the curse and fade.");
                vereesa->HandleEmote(EMOTE_ONESHOT_KNEEL);
            }, 100000);

        tyrande->m_Events.AddLambdaEventAtOffset([tyrande]()
            {
                tyrande->MonsterSay("Rise. I... believe you Vereesa Windrunner. Your words and intentions sound sincere. A small guard of Sentinels and members of the Sisterhood will protect the well and ensure it is treated properly.");
                tyrande->HandleEmote(EMOTE_ONESHOT_TALK);
            }, 115000);

        vestia->m_Events.AddLambdaEventAtOffset([vestia]()
            {
                vestia->MonsterSay("Does that mean...?");
                vestia->HandleEmote(EMOTE_ONESHOT_TALK);
            }, 125000);

        tyrande->m_Events.AddLambdaEventAtOffset([tyrande]()
            {
                tyrande->MonsterSay("Yes Priestess. It means the next Moonwell is needed, in Alah'thalas. Perhaps in time, it will guide some of them back to Elune's light, but more importantly, it will give their people a second chance. You have done both of our people a great service. If Lady Vereesa Windrunner agrees, then I would like you to be present at the creation of the Moonwell. I shall send Priestess Alunasha to establish the well. She has shown sympathy to the plight of the Quel'dorei.");
                tyrande->HandleEmote(EMOTE_ONESHOT_TALK);
            }, 130000);

        vereesa->m_Events.AddLambdaEventAtOffset([vereesa]()
            {
                vereesa->MonsterSay("I do not object, $N's aid has been fundamental to the survival of Alah'thalas. Thank you, High Priestess.");
                vereesa->HandleEmote(EMOTE_ONESHOT_TALK);
            }, 145000);

        tyrande->m_Events.AddLambdaEventAtOffset([tyrande]()
            {
                tyrande->MonsterSay("You may go now, Lady Windrunner. We shall meet again. Great. ");
                tyrande->HandleEmote(EMOTE_ONESHOT_TALK);
                tyrande->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);
            }, 155000);
    }
    return true;
}

void AddSC_alahthalas()
{
    Script* newscript;

    newscript = new Script;
    newscript->Name = "npc_tyrande";
    newscript->pQuestRewardedNPC = &QuestRewarded_npc_tyrande;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "npc_alunasha";
    newscript->pQuestRewardedNPC = &QuestRewarded_npc_alunasha;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "npc_bolvar";
    newscript->pQuestRewardedNPC = &QuestRewarded_npc_bolvar;
    newscript->RegisterSelf();
	
	newscript = new Script;
    newscript->Name = "go_sacred_water";
    newscript->pGOHello = &GOHello_go_sacred_water;
    newscript->pGOGossipSelect = &GOSelect_go_sacred_water;
    newscript->RegisterSelf();	
	
    newscript = new Script;
    newscript->Name = "npc_dralox_felstar";
    newscript->GetAI = &GetAI_npc_dralox_felstar;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "go_felstone";
    newscript->pGOHello = &GOHello_go_felstone;
    newscript->pGOGossipSelect = &GOSelect_go_felstone;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "npc_triggerQuest40377";
    newscript->GetAI = &GetAI_npc_triggerQuest40377;
    newscript->RegisterSelf();

}

} // namespace mod_zone_alahthalas
