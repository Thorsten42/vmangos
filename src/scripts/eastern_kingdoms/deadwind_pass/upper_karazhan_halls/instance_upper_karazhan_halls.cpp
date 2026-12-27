/* Tower of Karazhan, the 40 player raid of the 1.18.1 client.
 *
 * TortoiseWoW has the bosses up to Kruul, but neither a way into the raid nor one through it. The
 * ways, and all that Rupturan and Mephistroth do, come from combat logs with positions and a
 * recording of the original raid. Values without such a source are marked "estimated".
 */

#include "scriptPCH.h"
#include "upper_karazhan_halls.h"
#include "Language.h"
#include "NullCreatureAI.h"

enum
{
    MAP_UPPER_KARAZHAN      = 814,
    ITEM_SCEPTER_OF_MEDIVH  = 41415,

    TEXT_ORB                = 9200007,                      // npc_text
    OPTION_ORB              = 9200008,                      // broadcast_text
    TEXT_PADAL              = 62030
};

// Just behind the southern corner of Kruul's platform, where recordings show the portal.
static Position const GATE_OF_DESOLATION = { -7234.0f, -2881.8f, 12.6f, 0.0f };

static Position const ROCK_OF_DESOLATION = { -6081.6f, -2358.3f, 56.1f, 4.0f };
static Position const SEAT_OF_DESOLATION = { -7016.0f, -2930.6f, 354.8f, 3.4f };

instance_upper_karazhan_halls::instance_upper_karazhan_halls(Map* map) : ScriptedInstance(map)
{
    instance_upper_karazhan_halls::Initialize();
}

void instance_upper_karazhan_halls::Initialize()
{
    memset(&m_encounters, 0, sizeof(m_encounters));
}

bool instance_upper_karazhan_halls::IsEncounterInProgress() const
{
    for (uint32 encounter : m_encounters)
        if (encounter == IN_PROGRESS)
            return true;
    return false;
}

static uint32 GetEncounter(uint32 entry)
{
    switch (entry)
    {
        case NPC_GNARLMOON:       return TYPE_GNARLMOON;
        case NPC_INCANTAGOS:      return TYPE_INCANTAGOS;
        case NPC_ANOMALUS:        return TYPE_ANOMALUS;
        case NPC_ECHO_OF_MEDIVH:  return TYPE_ECHO_OF_MEDIVH;
        case NPC_CHESS_KING:
        case NPC_CHESS_KNIGHT:
        case NPC_CHESS_ROOK:
        case NPC_CHESS_BISHOP:    return TYPE_KING;
        case NPC_SANV_TASDAL:     return TYPE_SANV_TASDAL;
        case NPC_CRUMBLING_EXILE:
        case NPC_RUPTURAN:        return TYPE_RUPTURAN;
        case NPC_KRUUL:           return TYPE_KRUUL;
        case NPC_MEPHISTROTH:     return TYPE_MEPHISTROTH;
        default:                  return MAX_ENCOUNTER;
    }
}

// The one whose death ends the encounter.
static bool IsBoss(uint32 entry)
{
    return entry != NPC_CHESS_KNIGHT && entry != NPC_CHESS_ROOK && entry != NPC_CHESS_BISHOP && entry != NPC_CRUMBLING_EXILE;
}

void instance_upper_karazhan_halls::OnCreatureCreate(Creature* creature)
{
    uint32 const encounter = GetEncounter(creature->GetEntry());
    if (encounter < MAX_ENCOUNTER && m_encounters[encounter] == DONE)
        creature->AddObjectToRemoveList();
}

void instance_upper_karazhan_halls::OnCreatureEnterCombat(Creature* creature)
{
    uint32 const encounter = GetEncounter(creature->GetEntry());
    if (encounter < MAX_ENCOUNTER && m_encounters[encounter] != DONE)
        SetData(encounter, IN_PROGRESS);
}

void instance_upper_karazhan_halls::OnCreatureEvade(Creature* creature)
{
    uint32 const encounter = GetEncounter(creature->GetEntry());
    if (encounter < MAX_ENCOUNTER && m_encounters[encounter] != DONE)
        SetData(encounter, FAIL);
}

void instance_upper_karazhan_halls::OnCreatureDeath(Creature* creature)
{
    uint32 const encounter = GetEncounter(creature->GetEntry());
    if (encounter >= MAX_ENCOUNTER || !IsBoss(creature->GetEntry()))
        return;
    SetData(encounter, DONE);
    if (encounter == TYPE_KRUUL)
        OpenGateOfDesolation(creature);
}

void instance_upper_karazhan_halls::OnPlayerEnter(Player* player)
{
    ScriptedInstance::OnPlayerEnter(player);
    if (m_encounters[TYPE_KRUUL] == DONE)
        OpenGateOfDesolation(player);                       // it is not saved
}

void instance_upper_karazhan_halls::OpenGateOfDesolation(WorldObject* summoner)
{
    if (instance->GetGameObject(m_gate))
        return;
    Position const& gate = GATE_OF_DESOLATION;
    instance->ForceLoadGridsAroundPosition(gate.x, gate.y);
    if (GameObject* go = summoner->SummonGameObject(GO_GATE_OF_DESOLATION, gate.x, gate.y, gate.z, gate.o, 0.0f, 0.0f, 0.0f, 0.0f, 0, false))
        m_gate = go->GetObjectGuid();
}

void instance_upper_karazhan_halls::SetData(uint32 type, uint32 data)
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
}

uint32 instance_upper_karazhan_halls::GetData(uint32 type)
{
    return type < MAX_ENCOUNTER ? m_encounters[type] : 0;
}

void instance_upper_karazhan_halls::Load(char const* data)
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

// Bots do not click on portals: those of the group that stand near come along (our own rule).
static void SendThrough(Player* player, Position const& to)
{
    std::list<Player*> companions;
    if (Group const* group = player->GetGroup())
    {
        std::list<Player*> nearby;
        player->GetAlivePlayerListInRange(player, nearby, 40.0f);
        for (Player* other : nearby)
            if (other != player && other->GetGroup() == group && !IsRealPlayer(other) && !other->IsInCombat())
                companions.push_back(other);
    }
    companions.push_back(player);
    for (Player* traveller : companions)
        traveller->NearTeleportTo(to.x, to.y, to.z, to.o);
}

static bool CanTravel(Player* player)
{
    if (player->GetMapId() != MAP_UPPER_KARAZHAN)
        return false;
    if (player->IsInCombat())
    {
        player->GetSession()->SendNotification(LANG_YOU_IN_COMBAT);
        return false;
    }
    return true;
}

static bool IsDone(Player const* player, uint32 encounter)
{
    InstanceData* data = player->GetInstanceData();
    return data && data->GetData(encounter) == DONE;
}

// One raider with the scepter opens the way for the whole raid.
static bool GOHello_medivhs_translocation_orb(Player* player, GameObject* go)
{
    if (!CanTravel(player))
        return true;
    if (IsDone(player, TYPE_ORB))
    {
        SendThrough(player, ROCK_OF_DESOLATION);
        return true;
    }
    player->PlayerTalkClass->ClearMenus();
    if (player->HasItemCount(ITEM_SCEPTER_OF_MEDIVH, 1))
        player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, OPTION_ORB, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
    player->SEND_GOSSIP_MENU(TEXT_ORB, go->GetObjectGuid());
    return true;
}

static bool GOSelect_medivhs_translocation_orb(Player* player, GameObject* /*go*/, uint32 /*sender*/, uint32 /*action*/)
{
    player->CLOSE_GOSSIP_MENU();
    if (!CanTravel(player) || !player->HasItemCount(ITEM_SCEPTER_OF_MEDIVH, 1))
        return true;
    if (InstanceData* data = player->GetInstanceData())
        data->SetData(TYPE_ORB, DONE);
    SendThrough(player, ROCK_OF_DESOLATION);
    return true;
}

// Pa'dal at the entrance brings raiders to the bosses that are dead. The places for the Echo, for
// Incantagos and for Gnarlmoon come from recordings, the others are estimated.
struct Rift
{
    uint32 encounter;
    uint32 option;                                          // broadcast_text
    Position to;
};

static Rift const RIFTS[] =
{
    { TYPE_KRUUL,          9200040, {  -7180.0f, -2878.3f,  13.5f, 3.1f } },
    { TYPE_SANV_TASDAL,    9200041, {  -6447.0f, -2726.0f,  22.5f, 3.9f } },
    { TYPE_ECHO_OF_MEDIVH, 9200042, { -11230.0f, -1700.0f, 290.6f, 0.7f } },
    { TYPE_ANOMALUS,       9200043, { -11318.7f, -1898.1f, 240.8f, 0.7f } },
    { TYPE_INCANTAGOS,     9200044, { -11334.2f, -1782.6f, 180.0f, 5.4f } },
    { TYPE_GNARLMOON,      9200045, { -11129.1f, -1876.7f, 165.8f, 3.8f } }
};

static uint32 const MAX_RIFTS = sizeof(RIFTS) / sizeof(RIFTS[0]);

static bool GossipHello_padal(Player* player, Creature* creature)
{
    for (uint32 i = 0; i < MAX_RIFTS; ++i)
        if (IsDone(player, RIFTS[i].encounter))
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, RIFTS[i].option, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + i);
    player->SEND_GOSSIP_MENU(TEXT_PADAL, creature->GetObjectGuid());
    return true;
}

static bool GossipSelect_padal(Player* player, Creature* /*creature*/, uint32 /*sender*/, uint32 action)
{
    player->CLOSE_GOSSIP_MENU();
    uint32 const rift = action - GOSSIP_ACTION_INFO_DEF;
    if (rift < MAX_RIFTS && IsDone(player, RIFTS[rift].encounter) && CanTravel(player))
        SendThrough(player, RIFTS[rift].to);
    return true;
}

static bool GOHello_gate_of_desolation(Player* player, GameObject* /*go*/)
{
    if (CanTravel(player))
        SendThrough(player, SEAT_OF_DESOLATION);
    return true;
}

enum
{
    SPELL_RESONATION_IMMUNITY = 52384
};

// The crystal of a Manascale Suppressor: friends around it are immune to all but arcane damage, the
// crystal itself is not.
struct npc_manascale_crystalAI : public NullCreatureAI
{
    explicit npc_manascale_crystalAI(Creature* creature) : NullCreatureAI(creature) {}

    bool m_shielding = false;

    void UpdateAI(uint32 const /*diff*/) override
    {
        if (m_shielding)
            return;
        m_shielding = true;
        m_creature->CastSpell(m_creature, SPELL_RESONATION_IMMUNITY, true);
        m_creature->ApplySpellImmune(SPELL_RESONATION_IMMUNITY, IMMUNITY_SCHOOL, SPELL_SCHOOL_MASK_ALL & ~SPELL_SCHOOL_MASK_ARCANE, false);
    }
};

static InstanceData* GetInstanceData_upper_karazhan_halls(Map* map)
{
    return new instance_upper_karazhan_halls(map);
}

void AddSC_instance_upper_karazhan_halls()
{
    Script* script = new Script;
    script->Name = "instance_upper_karazhan_halls";
    script->GetInstanceData = &GetInstanceData_upper_karazhan_halls;
    script->RegisterSelf();

    script = new Script;
    script->Name = "go_medivhs_translocation_orb";
    script->pGOHello = &GOHello_medivhs_translocation_orb;
    script->pGOGossipSelect = &GOSelect_medivhs_translocation_orb;
    script->RegisterSelf();

    script = new Script;
    script->Name = "npc_padal";
    script->pGossipHello = &GossipHello_padal;
    script->pGossipSelect = &GossipSelect_padal;
    script->RegisterSelf();

    script = new Script;
    script->Name = "go_gate_of_desolation";
    script->pGOHello = &GOHello_gate_of_desolation;
    script->RegisterSelf();

    RegisterUpperKarazhanAI<npc_manascale_crystalAI>("npc_manascale_crystal");
}
