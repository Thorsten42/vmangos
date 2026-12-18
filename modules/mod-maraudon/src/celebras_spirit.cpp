/* Copyright (C) 2006 - 2009 ScriptDev2 <https://scriptdev2.svn.sourceforge.net/>
 * This program is free software licensed under GPL version 2
 * Please see the included DOCS/LICENSE.TXT for more information */

// Celebras the Redeemed's escort and the book he reads: an escort paused on a book a player reads is more than
// rows say today.
#include "scriptPCH.h"

namespace mod_maraudon
{


namespace
{
const uint32 NPC_CELEBRAS_REDEEMED = 13716;
}

enum
{
    GO_CREATOR = 178560,
    GO_CELEBRAS_BLUE_AURA = 178964,
    GO_TOME = 178965,

    SAY_WP_1 = 8953,
    SAY_WP_3 = 8954,
    SAY_WP_5 = 8949,
    SAY_WP_6 = 8955,
    SAY_ACCEPT = 8952,
    SAY_PRE_READ = 8950,
    SAY_POST_READ = 8948,

    EMOTE_CHANNEL = 8951,

    QUEST_SCEPTER = 7046
};

struct celebrasSpiritAI : public npc_escortAI
{
    celebrasSpiritAI(Creature* pCreature) : npc_escortAI(pCreature)
    {
        m_pInstance = (ScriptedInstance*)pCreature->GetInstanceData();
        SetEscortPaused(true);
        ResetEvent();
    }

    ScriptedInstance* m_pInstance;
    uint8 m_uiPhase;
    uint32 Event_Timer;
    bool m_bBookRead;
    ObjectGuid m_tomeGuid;

    // npc_escortAI::EnterEvadeMode calls Reset on every evade, mid-escort too: the escort's own state (the phase,
    // its timer, the read book) must outlive a fight on the path, or an evade while paused at WP4 stalls him for
    // good. It is reset only where an escort begins: at a respawn and at the accept.
    void Reset() override {}

    void ResetEvent()
    {
        DespawnTome();
        m_uiPhase = 0;
        Event_Timer = 0;
        m_bBookRead = false;
    }

    // The tome is summoned with no lifetime; whatever ends the escort before the click takes it away, so a timeout
    // leaves no tome and a second escort never stands two on one spot.
    void DespawnTome()
    {
        if (!m_tomeGuid.IsEmpty())
            if (GameObject* pTome = m_creature->GetMap()->GetGameObject(m_tomeGuid))
                pTome->Delete();
        m_tomeGuid.Clear();
    }

    void JustRespawned() override
    {
        npc_escortAI::JustRespawned();
        ResetEvent();
    }

    // Also the core's player-gone path: JustDied(nullptr), then ResetEscort.
    void JustDied(Unit* pKiller) override
    {
        DespawnTome();
        npc_escortAI::JustDied(pKiller);
    }

    void WaypointReached(uint32 i) override
    {
        std::list<GameObject*> scepterList;
        switch (i)
        {
            case 0:
                m_creature->SetOrientation(5.342044f);
                m_creature->SetHomePosition(m_creature->GetPositionX(), m_creature->GetPositionY(), m_creature->GetPositionZ(), m_creature->GetOrientation());
                break;

            case 1:
                DoScriptText(SAY_WP_1, m_creature);
                SetRun(false);
                break;

            case 3:
                if (Player* pPlayer = GetPlayerForEscort())
                    DoScriptText(SAY_WP_3, m_creature, pPlayer);
                Event_Timer = 4000;
                break;

            case 4:
                m_creature->SetOrientation(3.009412f);
                SetEscortPaused(true);
                break;

            case 5:
                // The stone's one Blue Aura: the DB spawn (1262070, spawned by script only) shown for 6 min, which
                // outlives WP9; no second aura is summoned.
                if (GameObject* pGo = m_creature->FindNearestGameObject(GO_CELEBRAS_BLUE_AURA, 250.0f))
                {
                    pGo->SetRespawnTime(6*MINUTE);
                    pGo->Refresh();
                }
                DoScriptText(SAY_WP_5, m_creature);
                break;

            case 6:
                DoScriptText(SAY_WP_6, m_creature);

                GetGameObjectListWithEntryInGrid(scepterList, m_creature, GO_CREATOR, 40.0f);
                for (const auto& it : scepterList)
                    it->UseDoorOrButton(0, false);
                scepterList.clear();

                break;
            case 13:
                Stop();
                Event_Timer = 3000;
                break;
        }
    }

    void QuestAccepted(Player* pPlayer, Quest const* pQuest)
    {
        ResetEvent();
        DoScriptText(SAY_ACCEPT, m_creature);
        Start(true, pPlayer->GetGUID(), pQuest);
    }

    void JustStartedEscort() override
    {
        SetEscortPaused(true);
        Event_Timer = 5000;
        m_uiPhase = 1;
    }

    void BookRead()
    {
        m_bBookRead = true;
        m_tomeGuid.Clear();                                 // the click deleted it
        if (Event_Timer > 1000)
            Event_Timer = 1000;
    }

    void UpdateEscortAI(const uint32 uiDiff) override
    {
        if (Event_Timer && !m_creature->GetVictim())
        {
            if (Event_Timer <= uiDiff)
            {
                Event_Timer = 0;

                switch (m_uiPhase)
                {
                    case 1:
                        SetEscortPaused(false);
                        break;
                    case 2:
                        DoScriptText(SAY_PRE_READ, m_creature);
                        Event_Timer = 1000;
                        break;
                    case 3:
                        DespawnTome();
                        if (GameObject* pTome = m_creature->SummonGameObject(GO_TOME, 652.175f, 74.069f, -85.334327f, 5.6635f, 0, 0, 0, 0, -1, false))
                            m_tomeGuid = pTome->GetObjectGuid();
                        Event_Timer = 1000;
                        break;
                    case 4:
                        DoScriptText(EMOTE_CHANNEL, m_creature, 0, CHAT_TYPE_TEXT_EMOTE);
                        SetEscortPaused(true);
                        Event_Timer = m_bBookRead ? 1000 : 30000;
                        break;
                    case 5:
                        if (!m_bBookRead)
                        {
                            // timed out waiting for book to be read
                            DespawnTome();
                            ResetEscort();
                            return;
                        }

                        DoScriptText(SAY_POST_READ, m_creature);
                        Event_Timer = 1000;
                        break;
                    case 6:
                        SetEscortPaused(false);
                        break;
                    case 7:
                        m_creature->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER | UNIT_NPC_FLAG_GOSSIP);

                        if (Player* player = GetPlayerForEscort())
                        {
                            if (player->GetQuestStatus(QUEST_SCEPTER) == QUEST_STATUS_INCOMPLETE)
                            {
                                player->AreaExploredOrEventHappens(QUEST_SCEPTER);
                                player->PrepareGossipMenu(m_creature, m_creature->GetCreatureInfo()->gossip_menu_id);
                                player->SendPreparedGossip(m_creature);
                            }
                        }
                        break;
                }
                m_uiPhase++;
            }
            else
                Event_Timer -= uiDiff;
        }

        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        DoMeleeAttackIfReady();
    }
};

bool GOHello_go_book_celebras(Player* pPlayer, GameObject* pGo)
{
    if (pPlayer->GetQuestStatus(QUEST_SCEPTER) == QUEST_STATUS_INCOMPLETE)
    {
        pPlayer->Say("Shal myrinan ishnu daldorah...", 0);
        pGo->Delete();

        std::list<Creature*> celebrasList;
        GetCreatureListWithEntryInGrid(celebrasList, pPlayer, NPC_CELEBRAS_REDEEMED, 40.0f);
        for (const auto& it : celebrasList)
        {
            if (celebrasSpiritAI* pcelebrasSpirit = dynamic_cast<celebrasSpiritAI*>(it->AI()))
                pcelebrasSpirit->BookRead();
        }
        celebrasList.clear();
    }
    return true;
}

bool QuestAccept_celebras_spirit(Player* pPlayer, Creature* pQuestGiver, Quest const* pQuest)
{
    if (pQuest->GetQuestId() != QUEST_SCEPTER)
        return false;
    if (celebrasSpiritAI* pcelebrasSpirit = dynamic_cast<celebrasSpiritAI*>(pQuestGiver->AI()))
        pcelebrasSpirit->QuestAccepted(pPlayer, pQuest);
    return true;
}


CreatureAI* GetAI_celebras_spirit(Creature* pCreature)
{
    return new celebrasSpiritAI(pCreature);
}

void AddSC_celebras_spirit()
{
    Script *newscript;
    newscript = new Script;
    newscript->Name = "celebras_spirit";
    newscript->GetAI = &GetAI_celebras_spirit;
    newscript->pQuestAcceptNPC = &QuestAccept_celebras_spirit;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "go_book_celebras";
    newscript->pGOHello = &GOHello_go_book_celebras;
    newscript->RegisterSelf();
}

} // namespace mod_maraudon
