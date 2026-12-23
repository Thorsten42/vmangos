// SPDX-License-Identifier: GPL-2.0-or-later
// Tortoise gameobject scripts that belong to spell/aura state: the Warsong Gulch flag pickup check and the
// Alterac Valley Ryson's All Seeing Eye, ported to the MCM core gameobject AI API.
#include "mod_spells_special.h"
#include "BattleGround.h"

namespace mod_spells_special
{
namespace
{
enum FlagSpellsWS
{
    AT_SILVERWING_FLAG   = 3646,
    AT_WARSONG_FLAG      = 3647,

    AURA_WARSONG_FLAG    = 23333,
    AURA_SILVERWING_FLAG = 23335,

    GO_SILVERWING_FLAG   = 179830,
    GO_WARSONG_FLAG      = 179831,
};

// Tortoise battleground.cpp:212
struct go_wsg_flagAI : public GameObjectAI
{
    go_wsg_flagAI(GameObject * pGo) : GameObjectAI(pGo)
    {
        m_checkForPlayerTimer = 0;
    }

    uint32 m_checkForPlayerTimer;

    void UpdateAI(uint32 const diff) override
    {
        if (m_checkForPlayerTimer < diff)
        {
            Map* pMap = me->FindMap();
            if (!pMap)
                return;

            Map::PlayerList const& playerList = pMap->GetPlayers();
            for (const auto& itr : playerList)
            {
                Player* pPlayer = itr.getSource();
                if (!pPlayer || !pPlayer->IsWithinDistInMap(me, 3.0f))
                    continue;

                BattleGround* bg = pPlayer->GetBattleGround();
                if (!bg)
                    continue;

                switch (me->GetEntry())
                {
                    case GO_SILVERWING_FLAG:
                        if (pPlayer->HasAura(AURA_WARSONG_FLAG))
                            bg->HandleAreaTrigger(pPlayer, AT_SILVERWING_FLAG);
                        break;
                    case GO_WARSONG_FLAG:
                        if (pPlayer->HasAura(AURA_SILVERWING_FLAG))
                            bg->HandleAreaTrigger(pPlayer, AT_WARSONG_FLAG);
                        break;
                    default:
                        sLog.outError("WSG flag script assigned to wrong gobject.");
                        break;
                }
            }
            m_checkForPlayerTimer = 1000;
        }
        else
            m_checkForPlayerTimer -= diff;
    }
};

GameObjectAI* GetAIgo_wsg_flag(GameObject* pGo)
{
    return new go_wsg_flagAI(pGo);
}

// Tortoise battleground_alterac.cpp:3986
class go_av_ryson_eyeAI : public GameObjectAI
{
public:
    go_av_ryson_eyeAI(GameObject* gobj) : GameObjectAI(gobj)
    {
    }

    bool OnUse(Unit* user) override
    {
        GameObjectAI::OnUse(user);

        if (me->GetGUIDLow() == 407741)
            DoOrSimulateScriptTextForMap(9034, 14021, me->GetMap(), nullptr, user);

        me->DestroyForNearbyPlayers();
        GameObject* go = me;
        me->m_Events.AddLambdaEventAtOffset([go]()
        {
            go->DeleteLater();
        }, 1000);

        return false;
    }
};

GameObjectAI* GetAI_go_av_ryson_eye(GameObject* gobj)
{
    return new go_av_ryson_eyeAI(gobj);
}

void RegisterGameObjectAI(char const* name, GameObjectAI* (*getter)(GameObject*))
{
    Script* script = new Script;
    script->Name = name;
    script->GOGetAI = getter;
    script->RegisterSelf();
}
}

void RegisterGoScripts()
{
    RegisterGameObjectAI("go_wsg_flag", &GetAIgo_wsg_flag);
    RegisterGameObjectAI("go_av_ryson_eye", &GetAI_go_av_ryson_eye);
}
}
