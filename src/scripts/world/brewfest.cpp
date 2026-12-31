/*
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
#include "ScriptObjects.h"

enum BrewfestQuests
{
    QUEST_SHUT_UP_AND_DANCE_WITH_ME = 41569,
    QUEST_MURDER_ON_THE_DANCEFLOOR  = 41570,
    QUEST_DANCE_THE_NIGHT_AWAY      = 41571,
};

static float const BREWFEST_DANCE_RANGE = 10.0f;

// The three dance quests of 1.18.1's Brewfest: /dance with a player of the right race while drunk.
class player_brewfest_dance : public PlayerScript
{
    public:
        player_brewfest_dance() : PlayerScript("player_brewfest_dance", { PLAYERHOOK_ON_TEXT_EMOTE }) {}

        void OnTextEmote(Player* pPlayer, uint32 textEmote, uint32 /*emoteNum*/, ObjectGuid guid) override
        {
            if (textEmote != TEXTEMOTE_DANCE || !guid.IsPlayer() || guid == pPlayer->GetObjectGuid())
                return;

            if (Player::GetDrunkenstateByValue(pPlayer->GetDrunkValue()) < DRUNKEN_DRUNK)
                return;

            Player* pPartner = pPlayer->GetMap()->GetPlayer(guid);
            if (!pPartner || !pPartner->IsAlive() || !pPlayer->IsWithinDistInMap(pPartner, BREWFEST_DANCE_RANGE))
                return;

            uint32 const questId = GetQuestForPartner(pPartner->GetRace());
            if (questId && pPlayer->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
                pPlayer->AreaExploredOrEventHappens(questId);
        }

    private:
        static uint32 GetQuestForPartner(uint8 race)
        {
            switch (race)
            {
                case RACE_HUMAN:
                case RACE_ORC:
                case RACE_TROLL:
                case RACE_DWARF:
                    return QUEST_SHUT_UP_AND_DANCE_WITH_ME;
                case RACE_NIGHTELF:
                case RACE_TAUREN:
                case RACE_UNDEAD:
                case RACE_GNOME:
                    return QUEST_MURDER_ON_THE_DANCEFLOOR;
                case RACE_HIGH_ELF:
                case RACE_GOBLIN:
                    return QUEST_DANCE_THE_NIGHT_AWAY;
            }
            return 0;
        }
};

void AddSC_brewfest()
{
    new player_brewfest_dance();
}
