// SPDX-License-Identifier: GPL-2.0-or-later
// The Gong of Bethekk, taken out of boss_arlokk.cpp: it goes to mod-zulgurub and its rows (the gong's
// own event), while Arlokk and her prowlers stay in the core.
#include "scriptPCH.h"
#include "zulgurub.h"

namespace mod_zulgurub
{


bool GOHello_go_gong_of_bethekk(Player* pPlayer, GameObject* pGo)
{
    if (ScriptedInstance* pInstance = (ScriptedInstance*)pGo->GetInstanceData())
    {
        if (pInstance->GetData(TYPE_ARLOKK) == DONE || pInstance->GetData(TYPE_ARLOKK) == IN_PROGRESS)
            return true;

        pInstance->SetData(TYPE_ARLOKK, IN_PROGRESS);
    }

    return false;
}


void AddSC_zulgurub_gong()
{
    Script* newscript;

    newscript = new Script;
    newscript->Name = "go_gong_of_bethekk";
    newscript->pGOHello = &GOHello_go_gong_of_bethekk;
    newscript->RegisterSelf();
}

} // namespace mod_zulgurub
