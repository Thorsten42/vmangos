/* Timbermaw Hold, the 20 player raid of the 1.18.1 client.
 *
 * Written for this core: TortoiseWoW has the creatures and the loot, but no script. What the
 * enemies do and when comes from a combat log of the original fights, from the spell data and
 * from the client's quest texts. Values without such a source are marked "estimated".
 */

#include "scriptPCH.h"
#include "timbermaw_hold.h"

enum
{
    SPELL_ESSENCE_OF_PURIFICATION = 34764,
    SPELL_ETERNAL_ESSENCE         = 34765,

    // The clearing "Heart of the Nightmare" behind the barrier.
    MAP_TIMBERMAW_HOLD            = 819
};

// estimated: the middle of the clearing, where the client's raid map has its mark
static Position const HEART_OF_THE_NIGHTMARE = { -7559.0f, -3696.0f, 376.0f, 3.75f };

instance_timbermaw_hold::instance_timbermaw_hold(Map* map) : ScriptedInstance(map)
{
    instance_timbermaw_hold::Initialize();
}

void instance_timbermaw_hold::Initialize()
{
    memset(&m_encounters, 0, sizeof(m_encounters));
}

bool instance_timbermaw_hold::IsEncounterInProgress() const
{
    for (uint32 i = 0; i < TYPE_BRAZIER_FIRST; ++i)
        if (m_encounters[i] == IN_PROGRESS)
            return true;
    return false;
}

void instance_timbermaw_hold::OnCreatureCreate(Creature* creature)
{
    uint32 encounter = MAX_ENCOUNTER;
    switch (creature->GetEntry())
    {
        case NPC_KARRSH:          encounter = TYPE_KARRSH;   break;
        case NPC_ROTGROWL:
        case NPC_KODIAK:          encounter = TYPE_ROTGROWL; break;
        case NPC_LOKTANAG:        encounter = TYPE_LOKTANAG; break;
        case NPC_ORMANOS:         encounter = TYPE_ORMANOS;  break;
        case NPC_KRONN:           encounter = TYPE_KRONN;    break;
        case NPC_PARTATH:
        case NPC_ILLUMINATOR:     encounter = TYPE_PARTATH;  break;
        case NPC_TRIOCH:          encounter = TYPE_TRIOCH;   break;
        case NPC_SELENAXX:
        case NPC_CORRUPTED_GEODE: encounter = TYPE_SELENAXX; break;
        case NPC_URSOL:           encounter = TYPE_URSOL;    break;
        case NPC_PEROTHARN:       encounter = TYPE_PEROTHARN; break;
        default:                  return;
    }

    m_mNpcEntryGuidStore[creature->GetEntry()] = creature->GetObjectGuid();
    if (m_encounters[encounter] == DONE)
        creature->AddObjectToRemoveList();
}

void instance_timbermaw_hold::OnObjectCreate(GameObject* go)
{
    uint32 const entry = go->GetEntry();
    if (entry >= GO_BRAZIER_FIRST && entry < GO_BRAZIER_FIRST + MAX_BRAZIER)
    {
        m_mGoEntryGuidStore[entry] = go->GetObjectGuid();
        if (m_encounters[TYPE_BRAZIER_FIRST + entry - GO_BRAZIER_FIRST] == DONE)
        {
            go->SetGoState(GO_STATE_ACTIVE);
            go->SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_NO_INTERACT);
        }
    }
    else if (entry == GO_BARRIER_OF_URSOL)
    {
        m_mGoEntryGuidStore[entry] = go->GetObjectGuid();
        if (AreBraziersDoused())
            go->SetGoState(GO_STATE_ACTIVE);
    }
}

void instance_timbermaw_hold::SetData(uint32 type, uint32 data)
{
    if (type >= MAX_ENCOUNTER)
        return;

    m_encounters[type] = data;
    if (data != DONE)
        return;

    OUT_SAVE_INST_DATA;
    m_saveData = GenSaveData(m_encounters, MAX_ENCOUNTER - 1);
    SaveToDB();
    OUT_SAVE_INST_DATA_COMPLETE;

    if (type < TYPE_BRAZIER_FIRST)
        UpdateBarrier();                                    // an essence may have come before the last guardian
}

uint32 instance_timbermaw_hold::GetData(uint32 type)
{
    return type < MAX_ENCOUNTER ? m_encounters[type] : 0;
}

void instance_timbermaw_hold::Load(char const* data)
{
    if (!data)
    {
        OUT_LOAD_INST_DATA_FAIL;
        return;
    }

    OUT_LOAD_INST_DATA(data);
    LoadSaveData(data, m_encounters, MAX_ENCOUNTER - 1);
    for (uint32& encounter : m_encounters)
        if (encounter != DONE)
            encounter = NOT_STARTED;
    m_saveData = data;
    OUT_LOAD_INST_DATA_COMPLETE;
}

bool instance_timbermaw_hold::AreBraziersDoused() const
{
    for (uint32 i = 0; i < MAX_BRAZIER; ++i)
        if (m_encounters[TYPE_BRAZIER_FIRST + i] != DONE)
            return false;
    return true;
}

// Each brazier belongs to the boss beside it: Karrsh, Rotgrowl, Kronn and Partath.
static uint32 const BRAZIER_GUARDS[MAX_BRAZIER] = { TYPE_KARRSH, TYPE_ROTGROWL, TYPE_KRONN, TYPE_PARTATH };

bool instance_timbermaw_hold::CanDouseBrazier(GameObject const* go) const
{
    uint32 const brazier = go->GetEntry() - GO_BRAZIER_FIRST;
    return brazier < MAX_BRAZIER && m_encounters[TYPE_BRAZIER_FIRST + brazier] != DONE && m_encounters[BRAZIER_GUARDS[brazier]] == DONE;
}

void instance_timbermaw_hold::DouseBrazier(GameObject* go)
{
    if (!CanDouseBrazier(go))
        return;

    uint32 const brazier = go->GetEntry() - GO_BRAZIER_FIRST;
    SetData(TYPE_BRAZIER_FIRST + brazier, DONE);
    ShowDoused(brazier);
    UpdateBarrier();
}

void instance_timbermaw_hold::ShowDoused(uint32 brazier)
{
    if (GameObject* go = GetSingleGameObjectFromStorage(GO_BRAZIER_FIRST + brazier))
    {
        go->SetGoState(GO_STATE_ACTIVE);
        go->SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_NO_INTERACT);
    }
}

/* Every player owns one essence only, and bots own none. So a group with fewer than four real
 * players needs no more braziers than it has players (our own rule); the rest goes out with them
 * once all four guardians are dead. */
void instance_timbermaw_hold::UpdateBarrier()
{
    uint32 doused = 0;
    for (uint32 i = 0; i < MAX_BRAZIER; ++i)
    {
        if (m_encounters[BRAZIER_GUARDS[i]] != DONE)
            return;
        if (m_encounters[TYPE_BRAZIER_FIRST + i] == DONE)
            ++doused;
    }

    uint32 players = 0;
    for (auto const& ref : instance->GetPlayers())
        if (Player const* player = ref.getSource())
            if (IsRealPlayer(player))
                ++players;
    if (doused < std::min<uint32>(std::max<uint32>(players, 1), MAX_BRAZIER))
        return;

    for (uint32 i = 0; i < MAX_BRAZIER; ++i)
        if (m_encounters[TYPE_BRAZIER_FIRST + i] != DONE)
        {
            SetData(TYPE_BRAZIER_FIRST + i, DONE);
            ShowDoused(i);
        }
    if (GameObject* barrier = GetSingleGameObjectFromStorage(GO_BARRIER_OF_URSOL))
        barrier->SetGoState(GO_STATE_ACTIVE);
}

bool instance_timbermaw_hold::CanCallPerotharn(Player const* player) const
{
    if (m_encounters[TYPE_URSOL] != DONE || m_encounters[TYPE_PEROTHARN] == DONE)
        return false;
    auto const perotharn = m_mNpcEntryGuidStore.find(NPC_PEROTHARN);
    if (perotharn != m_mNpcEntryGuidStore.end() && instance->GetCreature(perotharn->second))
        return false;                                       // he stands there already

    Position const& heart = HEART_OF_THE_NIGHTMARE;
    return player->GetDistance(heart.x, heart.y, heart.z) <= 60.0f;
}

void instance_timbermaw_hold::CallPerotharn(Player* player)
{
    if (!CanCallPerotharn(player))
        return;

    Position const& heart = HEART_OF_THE_NIGHTMARE;
    player->SummonCreature(NPC_PEROTHARN, heart.x, heart.y, heart.z, heart.o, TEMPSUMMON_MANUAL_DESPAWN);
}

// 34764, 34765 - Essence of Purification: douses a brazier whose guardian is dead
struct spell_essence_of_purification : public SpellScript
{
    SpellCastResult OnCheckCast(Spell* spell, bool /*strict*/) const override
    {
        GameObject* brazier = spell->m_targets.getGOTarget();
        instance_timbermaw_hold* instance = GetInstance(spell);
        // refused before it costs the charge
        return brazier && instance && instance->CanDouseBrazier(brazier) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    bool OnSendLoot(Spell* spell, GameObject* target, uint32 /*lootType*/, LockType /*lockType*/) const override
    {
        if (instance_timbermaw_hold* instance = GetInstance(spell))
            instance->DouseBrazier(target);
        return true;
    }

    static instance_timbermaw_hold* GetInstance(Spell* spell)
    {
        WorldObject* caster = spell->m_casterUnit;
        if (!caster || caster->GetMapId() != MAP_TIMBERMAW_HOLD)
            return nullptr;
        return static_cast<instance_timbermaw_hold*>(caster->GetInstanceData());
    }
};

// 52047 - Torch of Purifying Embers: draws Peroth'arn out once Ursol is dead
struct spell_torch_of_purifying_embers : public SpellScript
{
    SpellCastResult OnCheckCast(Spell* spell, bool /*strict*/) const override
    {
        // refused at once and not after twenty seconds
        Player* player = spell->m_casterUnit ? spell->m_casterUnit->ToPlayer() : nullptr;
        instance_timbermaw_hold* instance = spell_essence_of_purification::GetInstance(spell);
        return player && instance && instance->CanCallPerotharn(player) ? SPELL_CAST_OK : SPELL_FAILED_NOT_HERE;
    }

    bool OnEffectExecute(Spell* spell, SpellEffectIndex /*effIdx*/) const override
    {
        if (Player* player = spell->m_casterUnit ? spell->m_casterUnit->ToPlayer() : nullptr)
            if (instance_timbermaw_hold* instance = spell_essence_of_purification::GetInstance(spell))
                instance->CallPerotharn(player);
        return false;
    }
};

static InstanceData* GetInstanceData_timbermaw_hold(Map* map)
{
    return new instance_timbermaw_hold(map);
}

void AddSC_instance_timbermaw_hold()
{
    Script* script = new Script;
    script->Name = "instance_timbermaw_hold";
    script->GetInstanceData = &GetInstanceData_timbermaw_hold;
    script->RegisterSelf();

    RegisterTimbermawSpell<spell_essence_of_purification>("spell_essence_of_purification");
    RegisterTimbermawSpell<spell_torch_of_purifying_embers>("spell_torch_of_purifying_embers");
}
