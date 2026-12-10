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

/* ScriptData
SDName: Thunder_Bluff
SD%Complete: 100
SDComment: Quest support: 925
SDCategory: Thunder Bluff
EndScriptData */

#include "scriptPCH.h"

// Turtle
#define PLAINSRUNNING_QUEST 3581
#define SPIRIT_OF_THE_WIND 16618

bool GossipHello_npc_saern_priderunner(Player* pPlayer, Creature* pCreature)
{
    if (pPlayer->GetQuestStatus(PLAINSRUNNING_QUEST) == QUEST_STATUS_COMPLETE)
    {
        pPlayer->PrepareQuestMenu(pCreature->GetGUID());
        pPlayer->SEND_GOSSIP_MENU(90151, pCreature->GetGUID());
    }
    else if (pPlayer->GetQuestStatus(PLAINSRUNNING_QUEST) == QUEST_STATUS_FAILED)
        pPlayer->SEND_GOSSIP_MENU(90150, pCreature->GetGUID());
    return true;
}

void AddSC_thunder_bluff()
{
    Script* newscript;

    newscript = new Script;
    newscript->Name = "npc_saern_priderunner";
    newscript->pGossipHello = &GossipHello_npc_saern_priderunner;
    newscript->RegisterSelf();
}
