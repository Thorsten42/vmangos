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
SDName: Instance_Molten_Core
SD%Complete: 0
SDComment: Place Holder
SDCategory: Molten Core
EndScriptData */

#include "scriptPCH.h"
#include "molten_core.h"
#include "ScriptObjects.h"
#include "Mcm/McmHooks.h"
#include <cstdlib>
#include <cstring>
#include <sstream>

namespace mod_molten_core
{

#define NPC_FLAMEWAKER_HEALER 11663
#define NPC_FLAMEWAKER_ELITE 11664

struct instance_molten_core : ScriptedInstance
{
    explicit instance_molten_core(Map* pMap) : ScriptedInstance(pMap)
    {
        instance_molten_core::Initialize();
    }

    uint32 m_auiEncounter[INSTANCE_MC_MAX_ENCOUNTER];

    uint64 m_uiLucifronGUID, m_uiMagmadarGUID, m_uiGehennasGUID, m_uiGarrGUID, m_uiGeddonGUID, m_uiShazzrahGUID, m_uiSulfuronGUID, m_uiGolemaggGUID, m_uiMajorDomoGUID, m_uiRagnarosGUID, m_uiFlamewakerPriestGUID;
    uint64 m_uiRuneKoroGUID, m_uiRuneZethGUID, m_uiRuneMazjGUID, m_uiRuneTheriGUID, m_uiRuneBlazGUID, m_uiRuneKressGUID, m_uiRuneMohnGUID, m_uiFirelordCacheGUID;
    uint64 RuneActive[7];
    std::string m_strSave;                                  // what Save() returns
    uint32 DomoSpawn;
    bool m_domoReload;                                      // Load() found the call made and Ragnaros not beaten: summon him once a player is in the map
    uint32 RemoveTimer;

    uint64 GOUseGuidList[7];

    void Initialize() override
    {
        memset(&m_auiEncounter, 0, sizeof(m_auiEncounter));

        m_uiLucifronGUID = 0;
        m_uiMagmadarGUID = 0;
        m_uiGehennasGUID = 0;
        m_uiGarrGUID = 0;
        m_uiGeddonGUID = 0;
        m_uiShazzrahGUID = 0;
        m_uiSulfuronGUID = 0;
        m_uiGolemaggGUID = 0;
        m_uiMajorDomoGUID = 0;
        m_uiRagnarosGUID = 0;
        m_uiFlamewakerPriestGUID = 0;

        m_uiRuneKoroGUID = 0;
        m_uiRuneZethGUID = 0;
        m_uiRuneMazjGUID = 0;
        m_uiRuneTheriGUID = 0;
        m_uiRuneBlazGUID = 0;
        m_uiRuneKressGUID = 0;
        m_uiRuneMohnGUID = 0;

        m_uiFirelordCacheGUID = 0;

        RemoveTimer = 5000;

        for (int i = 0; i < 7; i++)
        {
            RuneActive[i] = NOT_STARTED;
            GOUseGuidList[i] = 0;
        }

        DomoSpawn = NOT_STARTED;
        m_domoReload = false;
    }

    bool IsEncounterInProgress() const override
    {
        for (uint32 i : m_auiEncounter)
            if (i == IN_PROGRESS || i == SPECIAL)
                return true;

        return false;
    }


    void OnObjectCreate(GameObject* pGo) override
    {
        switch (pGo->GetEntry())
        {
            case 176951:                                    //Sulfuron
                m_uiRuneKoroGUID = pGo->GetGUID();
                if (RuneActive[0] == DONE)
                    GOUseGuidList[0] = pGo->GetGUID();
                break;
            case 176952:                                    //Geddon
                m_uiRuneZethGUID = pGo->GetGUID();
                if (RuneActive[1] == DONE)
                    GOUseGuidList[1] = pGo->GetGUID();
                break;
            case 176953:                                    //Shazzrah
                m_uiRuneMazjGUID = pGo->GetGUID();
                if (RuneActive[2] == DONE)
                    GOUseGuidList[2] = pGo->GetGUID();
                break;
            case 176954:                                    //Golemagg
                m_uiRuneTheriGUID = pGo->GetGUID();
                if (RuneActive[3] == DONE)
                    GOUseGuidList[3] = pGo->GetGUID();
                break;
            case 176955:                                    //Garr
                m_uiRuneBlazGUID = pGo->GetGUID();
                if (RuneActive[4] == DONE)
                    GOUseGuidList[4] = pGo->GetGUID();
                break;
            case 176956:                                    //Magmadar
                m_uiRuneKressGUID = pGo->GetGUID();
                if (RuneActive[5] == DONE)
                    GOUseGuidList[5] = pGo->GetGUID();
                break;
            case 176957:                                    //Gehennas
                m_uiRuneMohnGUID = pGo->GetGUID();
                if (RuneActive[6] == DONE)
                    GOUseGuidList[6] = pGo->GetGUID();
                break;
            case 179703:
                m_uiFirelordCacheGUID = pGo->GetGUID(); //majordomo event chest
                break;
        }
    }

    void OnCreatureRespawn(Creature* pCreature) override
    {
        switch (pCreature->GetEntry())
        {
            case NPC_FLAMEWAKER_PRIEST:
                if (m_auiEncounter[TYPE_SULFURON] == DONE)
                    pCreature->AddObjectToRemoveList();
                break;
            case NPC_CORE_RAGER:
                if (m_auiEncounter[TYPE_GOLEMAGG] == DONE)
                    pCreature->AddObjectToRemoveList();
                break;
            case NPC_FLAMEWAKER:
                if (m_auiEncounter[TYPE_GEHENNAS] == DONE)
                    pCreature->AddObjectToRemoveList();
                break;
            case NPC_FLAMEWAKER_PROTECTOR:
                if (m_auiEncounter[TYPE_LUCIFRON] == DONE)
                    pCreature->AddObjectToRemoveList();
                break;
            case NPC_CORE_HOUND:
            case NPC_ANCIENT_CORE_HOUND:
                if (m_auiEncounter[TYPE_MAGMADAR] == DONE)
                    pCreature->AddObjectToRemoveList();
                break;
            case NPC_GARR:
            case NPC_FIRESWORN:
            case NPC_LAVA_SURGER:
                if (m_auiEncounter[TYPE_GARR] == DONE)
                    pCreature->AddObjectToRemoveList();
                break;
            case NPC_DOMO:
                m_auiEncounter[TYPE_MAJORDOMO] = DONE;
                pCreature->AddObjectToRemoveList();
                break;
            case NPC_RAGNAROS:
                m_auiEncounter[TYPE_RAGNAROS] = DONE;
                pCreature->AddObjectToRemoveList();
                break;
            case NPC_LAVA_ANNIHILATOR:
                if (urand(0, 1))
                {
                    pCreature->SetEntry(NPC_FIRELORD);
                    pCreature->UpdateEntry(NPC_FIRELORD);
                }
                pCreature->AIM_Initialize();
                break;
            case NPC_FIRELORD:
                if (urand(0, 1))
                {
                    pCreature->SetEntry(NPC_LAVA_ANNIHILATOR);
                    pCreature->UpdateEntry(NPC_LAVA_ANNIHILATOR);
                }
                pCreature->AIM_Initialize();
                break;
        }
    }

    void OnCreatureEnterCombat(Creature* pCreature) override
    {
        Unit* victim = pCreature->GetVictim();
        if (!victim)
            return;
        std::list<Creature*> DomoListe;
        switch (pCreature->GetEntry())
        {
            case NPC_DOMO:
            case NPC_FLAMEWAKER_HEALER:
            case NPC_FLAMEWAKER_ELITE:
            {
                GetCreatureListWithEntryInGrid(DomoListe, pCreature, NPC_FLAMEWAKER_HEALER, 150.0f);
                GetCreatureListWithEntryInGrid(DomoListe, pCreature, NPC_FLAMEWAKER_ELITE, 150.0f);
                GetCreatureListWithEntryInGrid(DomoListe, pCreature, NPC_DOMO, 150.0f);
                if (!DomoListe.empty())
                {
                    for (const auto& itr : DomoListe)
                    {
                        if (itr->IsAlive() && !itr->IsInCombat())
                            itr->SetInCombatWith(victim);
                    }
                }

                break;
            }
        }
    }

    void OnCreatureCreate(Creature* pCreature) override
    {
        switch (pCreature->GetEntry())
        {
            case NPC_LUCIFRON:
                m_uiLucifronGUID = pCreature->GetGUID();
                break;
            case NPC_MAGMADAR:
                m_uiMagmadarGUID = pCreature->GetGUID();
                break;
            case NPC_GEHENNAS:
                m_uiGehennasGUID = pCreature->GetGUID();
                break;
            case NPC_GEDDON:
                m_uiGeddonGUID = pCreature->GetGUID();
                break;
            case NPC_SHAZZRAH:
                m_uiShazzrahGUID = pCreature->GetGUID();
                break;
            case NPC_SULFURON:
                m_uiSulfuronGUID = pCreature->GetGUID();
                break;
            case NPC_GOLEMAGG:
                m_uiGolemaggGUID = pCreature->GetGUID();
                break;
            case NPC_DOMO:
                m_uiMajorDomoGUID = pCreature->GetGUID();
                break;
            case NPC_RAGNAROS:
                m_uiRagnarosGUID = pCreature->GetGUID();
                break;
            case NPC_FLAMEWAKER_PRIEST:
                m_uiFlamewakerPriestGUID = pCreature->GetGUID();
                if (m_auiEncounter[TYPE_SULFURON] == DONE)
                    pCreature->AddObjectToRemoveList();
                break;
            case NPC_CORE_RAGER:
                if (m_auiEncounter[TYPE_GOLEMAGG] == DONE)
                    pCreature->AddObjectToRemoveList();
                break;
            case NPC_FLAMEWAKER:
                if (m_auiEncounter[TYPE_GEHENNAS] == DONE)
                    pCreature->AddObjectToRemoveList();
                break;
            case NPC_FLAMEWAKER_PROTECTOR:
                if (m_auiEncounter[TYPE_LUCIFRON] == DONE)
                    pCreature->AddObjectToRemoveList();
                break;
            case NPC_LAVA_ANNIHILATOR:
                if (rand() % 2)
                {
                    pCreature->UpdateEntry(NPC_FIRELORD);
                    pCreature->SetEntry(NPC_FIRELORD);
                    pCreature->AIM_Initialize();
                }
                break;
            case NPC_FIRELORD:
                if (rand() % 2)
                {
                    pCreature->UpdateEntry(NPC_LAVA_ANNIHILATOR);
                    pCreature->SetEntry(NPC_LAVA_ANNIHILATOR);
                    pCreature->AIM_Initialize();
                }
                break;
            case NPC_CORE_HOUND:
            case NPC_ANCIENT_CORE_HOUND:
                if (m_auiEncounter[TYPE_MAGMADAR] == DONE)
                    pCreature->AddObjectToRemoveList();
                break;
            case NPC_GARR:
                m_uiGarrGUID = pCreature->GetGUID();
                m_mNpcEntryGuidStore[pCreature->GetEntry()] = pCreature->GetObjectGuid();
                break;
            case NPC_FIRESWORN:
            case NPC_LAVA_SURGER:
                if (m_auiEncounter[TYPE_GARR] == DONE)
                    pCreature->AddObjectToRemoveList();
                break;
            case NPC_LAVA_SPAWN:
                // prevent exponential lava spawn creation in case of evade bug
                std::list<Creature*> LavaSpawnList;
                GetCreatureListWithEntryInGrid(LavaSpawnList, pCreature, NPC_LAVA_SPAWN, 100.0f);
                if (LavaSpawnList.size() > MAX_LAVA_SPAWNS)
                    pCreature->ForcedDespawn();
                break;
        }
    }

    void SetData(uint32 uiType, uint32 uiData) override
    {
        switch (uiType)
        {
            case TYPE_SULFURON:
            case TYPE_GEDDON:
            case TYPE_SHAZZRAH:
            case TYPE_GOLEMAGG:
            case TYPE_GARR:
            case TYPE_MAGMADAR:
            case TYPE_GEHENNAS:
            case TYPE_LUCIFRON:
                m_auiEncounter[uiType] = uiData;
                break;
            case TYPE_MAJORDOMO:
                m_auiEncounter[TYPE_MAJORDOMO] = uiData;
                if (uiData == DONE)
                    DoRespawnGameObject(m_uiFirelordCacheGUID, HOUR);
                break;
            case TYPE_RAGNAROS:
                m_auiEncounter[9] = uiData;
                break;
            case TypeRuneActive0:
                RuneActive[0] = uiData;
                break;
            case TypeRuneActive1:
                RuneActive[1] = uiData;
                break;
            case TypeRuneActive2:
                RuneActive[2] = uiData;
                break;
            case TypeRuneActive3:
                RuneActive[3] = uiData;
                break;
            case TypeRuneActive4:
                RuneActive[4] = uiData;
                break;
            case TypeRuneActive5:
                RuneActive[5] = uiData;
                break;
            case TypeRuneActive6:
                RuneActive[6] = uiData;
                break;
            case TypeDomoSpawn:
                DomoSpawn = uiData;
                break;
        }

        if (uiData == DONE)
        {
            OUT_SAVE_INST_DATA;
            SaveToDB();
            OUT_SAVE_INST_DATA_COMPLETE;
        }
    }

    const char* Save() override
    {
        // token k = type k. Positions 0-9 are their types; the runes are types 16-22.
        // The string lives in a member (Save() returns a pointer into it).
        std::vector<std::pair<uint32, uint32>> typeValue;
        for (uint32 i = 0; i < INSTANCE_MC_MAX_ENCOUNTER; ++i)
            typeValue.emplace_back(i, m_auiEncounter[i]);
        for (uint32 i = 0; i < 7; ++i)
            typeValue.emplace_back(TypeRuneActive0 + i, static_cast<uint32>(RuneActive[i]));
        typeValue.emplace_back(TypeDomoSpawn, DomoSpawn);
        m_strSave = GenSaveDataByType(typeValue);
        return m_strSave.c_str();
    }

    uint32 GetData(uint32 uiType) override
    {
        switch (uiType)
        {
            case TYPE_SULFURON:
            case TYPE_GEDDON:
            case TYPE_SHAZZRAH:
            case TYPE_GOLEMAGG:
            case TYPE_GARR:
            case TYPE_MAGMADAR:
            case TYPE_GEHENNAS:
            case TYPE_LUCIFRON:
            case TYPE_MAJORDOMO:
            case TYPE_RAGNAROS:
                return m_auiEncounter[uiType];
            case TypeRuneActive0:
                return RuneActive[0];
            case TypeRuneActive1:
                return RuneActive[1];
            case TypeRuneActive2:
                return RuneActive[2];
            case TypeRuneActive3:
                return RuneActive[3];
            case TypeRuneActive4:
                return RuneActive[4];
            case TypeRuneActive5:
                return RuneActive[5];
            case TypeRuneActive6:
                return RuneActive[6];
            case TypeDomoSpawn:
                return DomoSpawn;
        }
        return 0;
    }

    uint64 GetData64(uint32 uiData) override
    {
        switch (uiData)
        {
            case DATA_SULFURON:
                return m_uiSulfuronGUID;
            case DATA_GOLEMAGG:
                return m_uiGolemaggGUID;
            case DATA_GARR:
                return m_uiGarrGUID;
            case DATA_MAJORDOMO:
                return m_uiMajorDomoGUID;
        }

        return 0;
    }

    void Update(uint32 uiDiff) override
    {
        if (RemoveTimer < uiDiff)
        {
            instance->RemoveAllObjectsInRemoveList();
            RemoveTimer = 5000;
        }
        else RemoveTimer -= uiDiff;

        Map::PlayerList const &liste = instance->GetPlayers();
        if (m_domoReload && liste.getFirst() != nullptr)
        {
            m_domoReload = false;
            Creature* Domo = m_uiMajorDomoGUID ? instance->GetCreature(m_uiMajorDomoGUID) : nullptr;
            if (!Domo || !Domo->IsAlive())
                liste.getFirst()->getSource()->SummonCreature(NPC_DOMO, DOMO_SUMMON_X, DOMO_SUMMON_Y, DOMO_SUMMON_Z, DOMO_SUMMON_O, TEMPSUMMON_MANUAL_DESPAWN, 2 * HOUR * IN_MILLISECONDS);
        }

        if (liste.getFirst() != nullptr)
        {
            for (uint64 & i : GOUseGuidList)
            {
                if (i)
                {
                    GameObject* Rune = instance->GetGameObject(i);
                    if (!Rune)
                    {
                        i = 0;
                        continue;
                    }
                    switch (Rune->GetEntry())
                    {
                        case 176951:                                    //Sulfuron
                            if (GameObject* Feu = Rune->FindNearestGameObject(178187, 20.0f))
                            {
                                Feu->Delete();
                                Rune->Use(liste.getFirst()->getSource());
                                i = 0;
                            }
                            break;
                        case 176952:                                    //Geddon
                            if (GameObject* Feu = Rune->FindNearestGameObject(178188, 20.0f))
                            {
                                Feu->Delete();
                                Rune->Use(liste.getFirst()->getSource());
                                i = 0;
                            }
                            break;
                        case 176953:                                    //Shazzrah
                            if (GameObject* Feu = Rune->FindNearestGameObject(178189, 20.0f))
                            {
                                Feu->Delete();
                                Rune->Use(liste.getFirst()->getSource());
                                i = 0;
                            }
                            break;
                        case 176954:                                    //Golemagg
                            if (GameObject* Feu = Rune->FindNearestGameObject(178190, 20.0f))
                            {
                                Feu->Delete();
                                Rune->Use(liste.getFirst()->getSource());
                                i = 0;
                            }
                            break;
                        case 176955:                                    //Garr
                            if (GameObject* Feu = Rune->FindNearestGameObject(178191, 20.0f))
                            {
                                Feu->Delete();
                                Rune->Use(liste.getFirst()->getSource());
                                i = 0;
                            }
                            break;
                        case 176956:                                    //Magmadar
                            if (GameObject* Feu = Rune->FindNearestGameObject(178192, 20.0f))
                            {
                                Feu->Delete();
                                Rune->Use(liste.getFirst()->getSource());
                                i = 0;
                            }
                            break;
                        case 176957:                                    //Gehennas
                            if (GameObject* Feu = Rune->FindNearestGameObject(178193, 20.0f))
                            {
                                Feu->Delete();
                                Rune->Use(liste.getFirst()->getSource());
                                i = 0;
                            }
                            break;
                    }
                }
            }
        }
    }

    void Load(const char* chrIn) override
    {
        if (!chrIn)
        {
            OUT_LOAD_INST_DATA_FAIL;
            return;
        }

        OUT_LOAD_INST_DATA(chrIn);

        // a marked string is read by type; an unmarked one is the legacy layout, by position.
        std::vector<uint32> t;
        std::vector<uint64> tail;
        if (LoadSaveDataByType(chrIn, t, tail))
        {
            auto at = [&t](uint32 type) -> uint32 { return type < t.size() ? t[type] : 0; };
            for (uint32 i = 0; i < INSTANCE_MC_MAX_ENCOUNTER; ++i)
                m_auiEncounter[i] = at(i);
            for (uint32 i = 0; i < 7; ++i)
                RuneActive[i] = at(TypeRuneActive0 + i);
            DomoSpawn = at(TypeDomoSpawn);                  // a string saved before token 23 reads 0, as it did
        }
        else
        {
            std::istringstream loadStream(chrIn);

            loadStream >> m_auiEncounter[0] >> m_auiEncounter[1] >> m_auiEncounter[2] >> m_auiEncounter[3]
                       >> m_auiEncounter[4] >> m_auiEncounter[5] >> m_auiEncounter[6]
                       >> m_auiEncounter[7] >> m_auiEncounter[8] >> m_auiEncounter[9]
                       >> RuneActive[0] >> RuneActive[1] >> RuneActive[2] >> RuneActive[3]
                       >> RuneActive[4] >> RuneActive[5] >> RuneActive[6];
        }

        for (uint32 & i : m_auiEncounter)
            if (i == IN_PROGRESS) // Do not load an encounter as "In Progress" - reset it instead.
                i = NOT_STARTED;

        for (int i = 0; i < INSTANCE_MC_MAX_ENCOUNTER; i++)
            SetData(i, m_auiEncounter[i]);

        for (uint64 i : RuneActive)
            SetData((TypeRuneActive0 + 16), i);

        // The call was made before the restart and Ragnaros was not beaten: Majordomo is called again, once, as the rows do (a beaten one too).
        m_domoReload = DomoSpawn == DONE && m_auiEncounter[TYPE_RAGNAROS] != DONE;
    }

    // The lab's DONE: slots 0..9 (the ten encounters) and TypeDomoSpawn (Majordomo called). The lab wrote the slot DONE through
    // SetData first.
    // 0..9: the boss and his own adds in 250 yd are removed (DeleteLater: no kill, no loot, no death script).
    // 0..6 also douse the boss's rune: RuneActive DONE and its circle deleted, without a rune use, so Majordomo is NOT summoned by
    // it. A rune whose grid is not loaded is doused later, when its grid loads (OnObjectCreate hands it to Update, which uses it
    // as after any reload), and that use summons Majordomo once all seven runes read DONE.
    // TypeDomoSpawn: Majordomo is called as the last rune would.
    static bool LabOffers(uint32 type) { return type <= TYPE_RAGNAROS || type == TypeDomoSpawn; }

    void LabEncounterDone(uint32 type, Player* gm)
    {
        if (type == TypeDomoSpawn)
        {
            if (gm && !instance->GetCreature(m_uiMajorDomoGUID) && m_auiEncounter[TYPE_RAGNAROS] != DONE)
                if (Creature* Domo = gm->SummonCreature(NPC_DOMO, DOMO_SUMMON_X, DOMO_SUMMON_Y, DOMO_SUMMON_Z, DOMO_SUMMON_O, TEMPSUMMON_MANUAL_DESPAWN, 2 * HOUR * IN_MILLISECONDS))
                    DoScriptText(-1409004, Domo);
            return;
        }
        if (type > TYPE_RAGNAROS)
            return;

        // the boss and the entries that stand with him
        uint64 const bossGuid[10] = { m_uiSulfuronGUID, m_uiGeddonGUID, m_uiShazzrahGUID, m_uiGolemaggGUID, m_uiGarrGUID, m_uiMagmadarGUID, m_uiGehennasGUID, m_uiLucifronGUID, m_uiMajorDomoGUID, m_uiRagnarosGUID };
        std::vector<uint32> entries;
        switch (type)
        {
            case TYPE_SULFURON:  entries = { NPC_SULFURON, NPC_FLAMEWAKER_PRIEST }; break;
            case TYPE_GEDDON:    entries = { NPC_GEDDON }; break;
            case TYPE_SHAZZRAH:  entries = { NPC_SHAZZRAH }; break;
            case TYPE_GOLEMAGG:  entries = { NPC_GOLEMAGG, NPC_CORE_RAGER }; break;
            case TYPE_GARR:      entries = { NPC_GARR, NPC_FIRESWORN, NPC_LAVA_SURGER }; break;
            case TYPE_MAGMADAR:  entries = { NPC_MAGMADAR, NPC_CORE_HOUND, NPC_ANCIENT_CORE_HOUND }; break;
            case TYPE_GEHENNAS:  entries = { NPC_GEHENNAS, NPC_FLAMEWAKER }; break;
            case TYPE_LUCIFRON:  entries = { NPC_LUCIFRON, NPC_FLAMEWAKER_PROTECTOR }; break;
            case TYPE_MAJORDOMO: entries = { NPC_DOMO }; break;
            case TYPE_RAGNAROS:  entries = { NPC_RAGNAROS }; break;
        }
        if (Creature* pBoss = instance->GetCreature(bossGuid[type]))
        {
            for (uint32 entry : entries)
            {
                std::list<Creature*> mobs;
                pBoss->GetCreatureListWithEntryInGrid(mobs, entry, 250.0f);
                for (Creature* pCreature : mobs)
                    pCreature->DeleteLater();
            }
            pBoss->DeleteLater();
        }

        if (type <= TYPE_GEHENNAS)
        {
            SetData(TypeRuneActive0 + type, DONE);
            uint64 const runeGuid[7] = { m_uiRuneKoroGUID, m_uiRuneZethGUID, m_uiRuneMazjGUID, m_uiRuneTheriGUID, m_uiRuneBlazGUID, m_uiRuneKressGUID, m_uiRuneMohnGUID };
            if (GameObject* pRune = instance->GetGameObject(runeGuid[type]))
                if (GameObject* pCircle = pRune->FindNearestGameObject(178187 + type, 20.0f))
                    pCircle->Delete();
        }
    }
};

// Answers the lab module's MCM_HOOK_LAB_ENCOUNTER for this module's own instance data only: phase 0 says whether the slot is
// offered, phase 1 runs what the real fight leaves behind after the lab wrote the slot DONE. One log line when it acts.
class MoltenCoreLabEncounterWorld : public WorldScript
{
public:
    MoltenCoreLabEncounterWorld() : WorldScript("mod-molten-core_lab_encounter") {}

    bool OnMcmHook(uint32 id, McmHookArgs const* args) override
    {
        if (id != MCM_HOOK_LAB_ENCOUNTER || !args || args->size < sizeof(McmHookLabEncounter))
            return false;
        McmHookLabEncounter* const hook = const_cast<McmHookLabEncounter*>(static_cast<McmHookLabEncounter const*>(args));
        Map* const map = static_cast<Map*>(hook->map);
        instance_molten_core* const data = map ? dynamic_cast<instance_molten_core*>(map->GetInstanceData()) : nullptr;
        if (!data)
            return false;
        if (!instance_molten_core::LabOffers(hook->type))
        {
            if (!hook->phase)
            {
                sLog.outString("[mod-molten-core] lab instance done: map %u slot %u: not handled by mod-molten-core", map->GetId(), hook->type);
                if (Player* const gm = static_cast<Player*>(hook->gm))
                    ChatHandler(gm).PSendSysMessage("Slot %u: not handled by mod-molten-core.", hook->type);
            }
            return false;
        }
        if (!hook->phase)
        {
            hook->offered = 1;
            return true;
        }
        data->LabEncounterDone(hook->type, static_cast<Player*>(hook->gm));
        sLog.outString("[mod-molten-core] lab instance done: map %u slot %u marked DONE, follow-up run", map->GetId(), hook->type);
        return true;
    }
};

InstanceData* GetInstance_instance_molten_core(Map* pMap)
{
    return new instance_molten_core(pMap);
}

void AddSC_instance_molten_core()
{
    Script *newscript;
    new MoltenCoreLabEncounterWorld();
    newscript = new Script;
    newscript->Name = "instance_molten_core";
    newscript->GetInstanceData = &GetInstance_instance_molten_core;
    newscript->RegisterSelf();

}

} // namespace mod_molten_core
