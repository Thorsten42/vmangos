// SPDX-License-Identifier: GPL-2.0-or-later
#include "scriptPCH.h"
#include "instance_onyxia_lair.h"
#include <sstream>
#include <string>
#include <vector>

namespace mod_onyxias_lair
{


#define MAX_ENCOUNTER 1

enum
{
    GO_WHELP_SPAWNER = 176510,
    SPELL_SUMMON_WHELP = 17646,
};

struct instance_onyxia_lair : public ScriptedInstance
{
    instance_onyxia_lair(Map* pMap) : ScriptedInstance(pMap)
    {
        Initialize();
    };
    uint32 m_auiEncounter[MAX_ENCOUNTER];
    std::string m_strInstData;

    void Initialize() override
    {
        memset(&m_auiEncounter, 0, sizeof(m_auiEncounter));
    }

    bool IsEncounterInProgress() const override
    {
        for (uint32 i : m_auiEncounter)
            if (i == IN_PROGRESS)
                return true;

        return false;
    }

    uint32 GetData(uint32 identifier) override
    {
        switch (identifier)
        {
            case DATA_ONYXIA_EVENT:
                return m_auiEncounter[0];
        }
        return 0;
    }

    void SetData(uint32 uiType, uint32 uiData) override
    {
        switch (uiType)
        {
            case DATA_ONYXIA_EVENT:
                if (m_auiEncounter[0] == uiData)
                    return;
                m_auiEncounter[0] = uiData;
                break;
            default:
                return;
        }

        // saved in the generic store's layout (type k is token k), so a save made with the module
        // loaded or unloaded loads on either side
        OUT_SAVE_INST_DATA;
        m_strInstData = GenSaveDataByType({ { DATA_ONYXIA_EVENT, m_auiEncounter[0] } });
        SaveToDB();
        OUT_SAVE_INST_DATA_COMPLETE;
    }

    const char* Save() override { return m_strInstData.c_str(); }

    void Load(const char* chrIn) override
    {
        if (!chrIn)
        {
            OUT_LOAD_INST_DATA_FAIL;
            return;
        }

        OUT_LOAD_INST_DATA(chrIn);

        // a marked string is read by type; an unmarked one by position, token k = type k
        std::vector<uint32> byType;
        std::vector<uint64> tail;
        if (!LoadSaveDataByType(chrIn, byType, tail))
        {
            std::istringstream loadStream(chrIn);
            uint32 uiValue;
            while (byType.size() <= DATA_ONYXIA_EVENT && (loadStream >> uiValue))
                byType.push_back(uiValue);
        }
        m_auiEncounter[0] = DATA_ONYXIA_EVENT < byType.size() ? byType[DATA_ONYXIA_EVENT] : NOT_STARTED;

        // a fight the instance closed on is not going on when it opens again
        if (m_auiEncounter[0] == IN_PROGRESS)
            m_auiEncounter[0] = NOT_STARTED;

        // Save() returns m_strInstData: refill it, or a save before the next SetData would store ""
        m_strInstData = GenSaveDataByType({ { DATA_ONYXIA_EVENT, m_auiEncounter[0] } });

        OUT_LOAD_INST_DATA_COMPLETE;
    }

    void OnObjectCreate(GameObject* pGo) override
    {
        switch (pGo->GetEntry())
        {
            case GO_WHELP_SPAWNER:
                pGo->CastSpell(pGo->GetPositionX(), pGo->GetPositionY(), pGo->GetPositionZ(), SPELL_SUMMON_WHELP, true);
                break;
        }
    }
};

InstanceData* GetInstanceData_instance_onyxia_lair(Map* pMap)
{
    return new instance_onyxia_lair(pMap);
}

void AddSC_instance_onyxia_lair()
{
    Script *newscript;

    newscript = new Script;
    newscript->Name = "instance_onyxia_lair";
    newscript->GetInstanceData = &GetInstanceData_instance_onyxia_lair;
    newscript->RegisterSelf();
}

} // namespace mod_onyxias_lair
