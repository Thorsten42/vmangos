// SPDX-License-Identifier: GPL-2.0-or-later
#include "scriptPCH.h"

namespace mod_stormwind_vaults
{

using namespace std;

template <typename Functor>
void DoAfterTime(Player* player, uint32 p_time, Functor&& function)
{
    player->m_Events.AddEvent(new LambdaBasicEvent<Functor>(std::move(function)), player->m_Events.CalculateTime(p_time));
}

enum mob_entries
{
    NPC_VAULT_RAT = 93106,
    NPC_MADDENED_GUARD = 60597,
    NPC_BLACK_BRIDE = 80850,
    NPC_THAMGARR = 80852,
    NPC_AZOSH_GRIMFLAME = 80853,
    NPC_DAMIAN = 80854,
    NPC_ARCTIRAS = 93107,
};

enum object_entries
{
    GO_RAT_DOOR_ONE = 3000275,
    GO_RAT_DOOR_TWO = 3000276,
    GO_VAULT_DOOR = 4000509,
};

// What the instance saves, by type (ScriptedInstance::GenSaveDataByType): token k is type k, so the generic
// store reads the same numbers as its slots when the module is off (map 35's instance_data_slot).
enum vault_data_types
{
    TYPE_VAULT_DOOR  = 0, // 1: the Vault Door's rule is met (the four down, or Arc'tiras down)
    // 1 is the rows' rat_trap_step; the C++ trap keeps its step in its GameObjectAI, unsaved
    TYPE_BLACK_BRIDE = 2, // 1: dead
    TYPE_THAMGRARR   = 3,
    TYPE_ASZOSH      = 4,
    TYPE_DAMIAN      = 5,
};

const string dialog_lines[3] = { 
    "Do you hear them?! In the walls... They're always watching!",
    "What even are you?! The watchers sent you, you're going to rip us apart!",
    "There is no leaving, not for any of us, they block our escape..."
};

struct instance_stormwind_vault : public ScriptedInstance
{
    explicit instance_stormwind_vault(Map* p_Map) : ScriptedInstance(p_Map)
    {
        Initialize();
    };

    bool bride_killed;
    bool thamgrarr_killed;
    bool aszosh_killed;
    bool damian_killed;
    bool m_vaultDoorOpen;
    ObjectGuid m_vaultDoorGuid;
    std::string m_strInstData;

    void Initialize() override
    {
        bride_killed = false;
        thamgrarr_killed = false;
        aszosh_killed = false;
        damian_killed = false;
        m_vaultDoorOpen = false;
    }

    std::string BuildVaultData() const
    {
        return GenSaveDataByType({
            { TYPE_VAULT_DOOR,  m_vaultDoorOpen ? 1u : 0u },
            { TYPE_BLACK_BRIDE, bride_killed ? 1u : 0u },
            { TYPE_THAMGRARR,   thamgrarr_killed ? 1u : 0u },
            { TYPE_ASZOSH,      aszosh_killed ? 1u : 0u },
            { TYPE_DAMIAN,      damian_killed ? 1u : 0u } });
    }

    void SaveVaultData()
    {
        OUT_SAVE_INST_DATA;
        m_strInstData = BuildVaultData();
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

        // Only the typed layout is read; any other string leaves all shut.
        std::vector<uint32> byType;
        std::vector<uint64> tail;
        if (LoadSaveDataByType(chrIn, byType, tail))
        {
            auto const isSet = [&byType](uint32 type) { return type < byType.size() && byType[type] != 0; };
            m_vaultDoorOpen = isSet(TYPE_VAULT_DOOR);
            bride_killed = isSet(TYPE_BLACK_BRIDE);
            thamgrarr_killed = isSet(TYPE_THAMGRARR);
            aszosh_killed = isSet(TYPE_ASZOSH);
            damian_killed = isSet(TYPE_DAMIAN);
        }

        // Save() returns m_strInstData: refill it, or a save before the next death would store "" over the loaded one.
        m_strInstData = BuildVaultData();

        OUT_LOAD_INST_DATA_COMPLETE;
    }

    void OnObjectCreate(GameObject* pGo) override
    {
        switch (pGo->GetEntry())
        {
            case GO_VAULT_DOOR:
                m_vaultDoorGuid = pGo->GetObjectGuid();
                // Load() ran before the grids: a door the deaths opened stands open again.
                if (m_vaultDoorOpen)
                    pGo->SetGoState(GO_STATE_ACTIVE);
                break;
        }
    }

    void OnCreatureEnterCombat(Creature* pCreature) override
    {
        switch (pCreature->GetEntry())
        {
            case NPC_MADDENED_GUARD:
            {
                int32 line = urand(0, 2);
                int32 chance = urand(0, 100);
                if (chance > 70)
                    pCreature->PMonsterSay("%s", dialog_lines[line].c_str());
                break;
            }
            case NPC_ARCTIRAS:
            {
                if (GameObject* pDoor = GetMap()->GetGameObject(m_vaultDoorGuid))
                    pDoor->SetGoState(GO_STATE_READY);
                break;
            }
        }
    }

    void OnCreatureEvade(Creature* pCreature) override
    {
        switch (pCreature->GetEntry())
        {
            case NPC_ARCTIRAS:
                if (bride_killed && thamgrarr_killed && aszosh_killed && damian_killed)
                    if (GameObject* pDoor = GetMap()->GetGameObject(m_vaultDoorGuid))
                        pDoor->SetGoState(GO_STATE_ACTIVE);
                break;
        }
    }

    void OnCreatureDeath(Creature* boss) override
    {
        switch (boss->GetEntry())
        {
            case NPC_BLACK_BRIDE:
                bride_killed = true;
                break;
            case NPC_THAMGARR:
                thamgrarr_killed = true;
                break;
            case NPC_AZOSH_GRIMFLAME:
                aszosh_killed = true;
                break;
            case NPC_DAMIAN:
                damian_killed = true;
                break;
            case NPC_ARCTIRAS:
                // His death opens the way back out of his room.
                OpenVaultDoor();
                SaveVaultData();
                return;
            default:
                return;
        }

        // The Vault Door opens when the last of the four has died, not at the first.
        if (bride_killed && thamgrarr_killed && aszosh_killed && damian_killed)
            OpenVaultDoor();
        SaveVaultData();
    }

    void OpenVaultDoor()
    {
        m_vaultDoorOpen = true;
        if (GameObject* pDoor = GetMap()->GetGameObject(m_vaultDoorGuid))
            pDoor->SetGoState(GO_STATE_ACTIVE);
    }
};

InstanceData* GetInstanceData_instance_stormwind_vault(Map* p_Map) { return new instance_stormwind_vault(p_Map); }

struct stormwind_vault_rat_trap : public GameObjectAI
{
    explicit stormwind_vault_rat_trap(GameObject* pGo) : GameObjectAI(pGo)
    {
        m_uiStep = 0;
        m_uiUpdateTimer = 300;
    }

    uint32 m_uiStep;
    uint32 m_uiUpdateTimer;

    void UpdateAI(uint32 const uiDiff) override
    {
        if (m_uiUpdateTimer < uiDiff)
        {
            if (me->GetMapId() != 35)
            {
                me->MonsterYell("Object spawned on wrong map!");
                return;
            }

            switch (m_uiStep)
            {
                case 0: // Not Activated
                {
                    if (Player* pPlayer = me->FindNearestPlayer(5.0f))
                    {
                        pPlayer->PlayDirectMusic(8740);
                        pPlayer->NearTeleportTo(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), pPlayer->GetOrientation());
                        
                        if (GameObject* pDoor = me->FindNearestGameObject(GO_RAT_DOOR_ONE, 20.0F))
                            pDoor->SetGoState(GO_STATE_READY);
                        if (GameObject* pDoor = me->FindNearestGameObject(GO_RAT_DOOR_TWO, 20.0F))
                            pDoor->SetGoState(GO_STATE_READY);

                        m_uiStep = 1;
                        m_uiUpdateTimer = 1000;
                    }
                    else
                        m_uiUpdateTimer = 300;
                    break;
                }
                case 1: // Summon Mobs
                {
                    if (Player* pPlayer = me->FindNearestPlayer(5.0f))
                    {
                        for (int i = 0; i < 15; ++i)
                        {
                            if (Creature* pMob = pPlayer->SummonCreature(NPC_VAULT_RAT, pPlayer->GetPositionX() + urand(1, 4), pPlayer->GetPositionY() + urand(1, 4), pPlayer->GetPositionZ(), pPlayer->GetOrientation(), TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 350 * IN_MILLISECONDS))
                                pMob->AI()->AttackStart(pPlayer);
                        }
                    }
                    m_uiStep = 2;
                    m_uiUpdateTimer = 1000;
                    break;
                }
                case 2: // Wait For Clear
                {
                    if (!me->FindNearestPlayer(5.0f) || !me->FindNearestCreature(NPC_VAULT_RAT, 5.0f))
                    {
                        if (GameObject* pDoor = me->FindNearestGameObject(GO_RAT_DOOR_ONE, 20.0F))
                            pDoor->SetGoState(GO_STATE_ACTIVE);
                        if (GameObject* pDoor = me->FindNearestGameObject(GO_RAT_DOOR_TWO, 20.0F))
                            pDoor->SetGoState(GO_STATE_ACTIVE);
                        m_uiStep = 0;
                        m_uiUpdateTimer = 60 * MINUTE * IN_MILLISECONDS;
                    }
                    else
                        m_uiUpdateTimer = 1000;
                    break;
                }
            }
        }
        else
            m_uiUpdateTimer -= uiDiff;
    }
};

GameObjectAI* GetAI_stormwind_vault_rat_trap(GameObject* gameobject) { return new stormwind_vault_rat_trap(gameobject); }

void AddSC_instance_stormwind_vaults()
{
    Script* newscript;

    newscript = new Script;
    newscript->Name = "instance_stormwind_vault";
    newscript->GetInstanceData = &GetInstanceData_instance_stormwind_vault;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "stormwind_vault_rat_trap";
    newscript->GOGetAI = &GetAI_stormwind_vault_rat_trap;
    newscript->RegisterSelf();
}

} // namespace mod_stormwind_vaults
