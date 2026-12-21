// SPDX-License-Identifier: GPL-2.0-or-later
#include "scriptPCH.h"
#include "dragonmaw_retreat.h"
#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

namespace mod_dragonmaw_retreat
{


struct instance_dragonmaw_retreat : public ScriptedInstance
{
    explicit instance_dragonmaw_retreat(Map* pMap) : ScriptedInstance(pMap)
    {
        Initialize();
    }

    ObjectGuid m_searistraszGuid;
    // The Enchanters seen dying since the instance was loaded; the count is what is saved.
    std::vector<ObjectGuid> m_vDeadDragonmawEnchanters;
    uint32 m_uiDragonmawEnchantersDead;
    std::string m_strInstData;

    void Initialize() override
    {
        m_searistraszGuid.Clear();
        m_vDeadDragonmawEnchanters.clear();
        m_uiDragonmawEnchantersDead = 0;
    }

    void OnCreatureCreate(Creature* pCreature) override
    {
        if (pCreature->GetEntry() == NPC_SEARISTRASZ)
            m_searistraszGuid = pCreature->GetObjectGuid();
    }

    void OnCreatureDeath(Creature* pCreature) override
    {
        if (pCreature->GetEntry() == NPC_DRAGONMAW_ENCHANTER)
        {
            MarkDragonmawEnchanterDead(pCreature->GetObjectGuid());

            if (GetDragonmawEnchantersDeadCount() >= MAX_DRAGONMAW_ENCHANTERS)
            {
                if (Creature* pSearistrasz = GetSearistrasz())
                {
                    if (pSearistrasz->HasAura(SPELL_ENCHANTING_FLAMES))
                        DoScriptText(SAY_DRAGONMAW_SEARISTRASZ_FLAME_REMOVED, pSearistrasz);

                    pSearistrasz->RemoveAurasDueToSpell(SPELL_ENCHANTING_FLAMES);
                }
            }
        }
    }

    uint32 GetData(uint32 uiType) override
    {
        if (uiType == DATA_DRAGONMAW_ENCHANTERS_DEAD)
            return GetDragonmawEnchantersDeadCount();

        return 0;
    }

    // The count is saved as the generic store's slot 2 ("0 0 N T"), the slot the rows count in,
    // so a save made with the module loaded or unloaded loads on either side.
    void SaveDragonmawEnchantersDead()
    {
        OUT_SAVE_INST_DATA;
        m_strInstData = GenSaveDataByType({ { DATA_DRAGONMAW_ENCHANTERS_DEAD, m_uiDragonmawEnchantersDead } });
        SaveToDB();
        OUT_SAVE_INST_DATA_COMPLETE;
    }

    const char* Save() override { return m_strInstData.c_str(); }

    // Runs before the grids load: Searistrasz's first Reset reads the loaded count.
    void Load(const char* chrIn) override
    {
        if (!chrIn)
        {
            OUT_LOAD_INST_DATA_FAIL;
            return;
        }

        OUT_LOAD_INST_DATA(chrIn);

        // A marked string is read by type; an unmarked one (an older generic store) by position, slot k = type k.
        std::vector<uint32> t;
        std::vector<uint64> tail;
        if (!LoadSaveDataByType(chrIn, t, tail))
        {
            std::istringstream loadStream(chrIn);
            uint32 uiValue;
            while (t.size() <= DATA_DRAGONMAW_ENCHANTERS_DEAD && (loadStream >> uiValue))
                t.push_back(uiValue);
        }
        m_uiDragonmawEnchantersDead = DATA_DRAGONMAW_ENCHANTERS_DEAD < t.size() ? t[DATA_DRAGONMAW_ENCHANTERS_DEAD] : 0;

        // Save() returns m_strInstData: refill it, or a save before the next death would store "" over the loaded one.
        m_strInstData = GenSaveDataByType({ { DATA_DRAGONMAW_ENCHANTERS_DEAD, m_uiDragonmawEnchantersDead } });

        OUT_LOAD_INST_DATA_COMPLETE;
    }

    Creature* GetSearistrasz()
    {
        return !m_searistraszGuid.IsEmpty() ? instance->GetCreature(m_searistraszGuid) : nullptr;
    }

    void MarkDragonmawEnchanterDead(ObjectGuid guid)
    {
        if (std::find(m_vDeadDragonmawEnchanters.begin(), m_vDeadDragonmawEnchanters.end(), guid) == m_vDeadDragonmawEnchanters.end())
        {
            m_vDeadDragonmawEnchanters.push_back(guid);
            ++m_uiDragonmawEnchantersDead;
            SaveDragonmawEnchantersDead();
        }
    }

    uint32 GetDragonmawEnchantersDeadCount() const
    {
        return m_uiDragonmawEnchantersDead;
    }
};

InstanceData* GetInstanceData_instance_dragonmaw_retreat(Map* pMap)
{
    return new instance_dragonmaw_retreat(pMap);
}

void AddSC_instance_dragonmaw_retreat()
{
    Script* pNewscript = new Script;
    pNewscript->Name = "instance_dragonmaw_retreat";
    pNewscript->GetInstanceData = &GetInstanceData_instance_dragonmaw_retreat;
    pNewscript->RegisterSelf();
}

} // namespace mod_dragonmaw_retreat
