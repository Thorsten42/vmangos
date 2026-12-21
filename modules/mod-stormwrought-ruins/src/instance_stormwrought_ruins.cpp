// SPDX-License-Identifier: GPL-2.0-or-later
#include "scriptPCH.h"
#include "stormwrought_ruins.h"

namespace mod_stormwrought_ruins
{


struct instance_stormwrought_ruins : public ScriptedInstance
{
    explicit instance_stormwrought_ruins(Map* pMap) : ScriptedInstance(pMap)
    {
        Initialize();
    }

    ObjectGuid m_netherAltarGuid;
    ObjectGuid m_secretDoorGuid;
    bool m_abSecretDoorSwitches[4];

    void Initialize() override
    {
        m_netherAltarGuid.Clear();
        m_secretDoorGuid.Clear();

        for (bool& bSwitch : m_abSecretDoorSwitches)
            bSwitch = false;
    }

    void OnObjectCreate(GameObject* pGo) override
    {
        switch (pGo->GetDBTableGUIDLow())
        {
            case GO_SECRET_DOOR_GUID:
                m_secretDoorGuid = pGo->GetObjectGuid();
                break;
            case GO_NETHER_ALTAR_GUID:
                m_netherAltarGuid = pGo->GetObjectGuid();
                break;
        }
    }

    void SetData(uint32 uiType, uint32 uiData) override
    {
        if (uiType != DATA_SECRET_DOOR_ACTIVATED)
            return;

        switch (uiData)
        {
            case GO_SECRET_SWITCH_1_GUID:
                m_abSecretDoorSwitches[0] = true;
                break;
            case GO_SECRET_SWITCH_2_GUID:
                m_abSecretDoorSwitches[1] = true;
                break;
            case GO_SECRET_SWITCH_3_GUID:
                m_abSecretDoorSwitches[2] = true;
                break;
            case GO_SECRET_SWITCH_4_GUID:
                m_abSecretDoorSwitches[3] = true;
                break;
        }

        if (m_abSecretDoorSwitches[0] && m_abSecretDoorSwitches[1] && m_abSecretDoorSwitches[2] && m_abSecretDoorSwitches[3])
        {
            // The door opens from READY (1) to ALTERNATIVE (2), never to ACTIVE (0): test "still shut", so a
            // lever clicked again can never toggle an open door back (UseDoorOrButton closes what is not READY).
            if (GameObject* pDoor = instance->GetGameObject(m_secretDoorGuid))
                if (pDoor->GetGoState() == GO_STATE_READY)
                    pDoor->UseDoorOrButton(0, true);
        }
    }

    uint32 GetData(uint32 uiType) override
    {
        if (uiType == DATA_SECRET_DOOR_ACTIVATED)
            return m_abSecretDoorSwitches[0] && m_abSecretDoorSwitches[1] && m_abSecretDoorSwitches[2] && m_abSecretDoorSwitches[3];

        return 0;
    }

    uint64 GetData64(uint32 uiType) override
    {
        if (uiType == DATA_NETHER_ALTAR_GUID)
            return m_netherAltarGuid.GetRawValue();

        return 0;
    }
};

InstanceData* GetInstanceData_instance_stormwrought_ruins(Map* pMap)
{
    return new instance_stormwrought_ruins(pMap);
}

bool GOHello_go_stormwrought_secret_door(Player* /*pPlayer*/, GameObject* pGo)
{
    ScriptedInstance* pInstance = static_cast<ScriptedInstance*>(pGo->GetInstanceData());
    if (!pInstance)
        return true;

    switch (pGo->GetDBTableGUIDLow())
    {
        case GO_SECRET_SWITCH_1_GUID:
        case GO_SECRET_SWITCH_2_GUID:
        case GO_SECRET_SWITCH_3_GUID:
        case GO_SECRET_SWITCH_4_GUID:
            // A lever goes from READY (1) to ALTERNATIVE (2) as the door does: only a lever still READY moves.
            if (pGo->GetGoState() == GO_STATE_READY)
                pGo->UseDoorOrButton(0, true);
            pInstance->SetData(DATA_SECRET_DOOR_ACTIVATED, pGo->GetDBTableGUIDLow());
            return true;
        case GO_SECRET_DOOR_GUID:
            return true;
    }

    return false;
}

void AddSC_instance_stormwrought_ruins()
{
    Script* pNewscript;

    pNewscript = new Script;
    pNewscript->Name = "instance_stormwrought_ruins";
    pNewscript->GetInstanceData = &GetInstanceData_instance_stormwrought_ruins;
    pNewscript->RegisterSelf();

    pNewscript = new Script;
    pNewscript->Name = "go_stormwrought_secret_door";
    pNewscript->pGOHello = &GOHello_go_stormwrought_secret_door;
    pNewscript->RegisterSelf();
}

} // namespace mod_stormwrought_ruins
