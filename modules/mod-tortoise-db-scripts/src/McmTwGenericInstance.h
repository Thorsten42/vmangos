// module-private instance store of the rows layer (the TW core calls it McmGenericInstanceData).
#pragma once
#include "AI/ScriptedInstance.h"
#include <string>
#include <vector>
static constexpr char const* INSTANCE_SAVE_TYPED_MARK = "T";

class McmGenericInstanceData : public ScriptedInstance
{
    public:
        static constexpr uint32 MAX_SLOTS = 64;

        explicit McmGenericInstanceData(Map* map) : ScriptedInstance(map) {}

        void Load(char const* data) override;
        char const* Save() override;
        uint32 GetData(uint32 slot) override;
        void SetData(uint32 slot, uint32 value) override;
        // A slot `instance_data_slot` counts as an encounter, at 1 (IN_PROGRESS): a raid is not
        // entered meanwhile (Map::CanEnter).
        bool IsEncounterInProgress() const override;

        // the hooks a C++ instance script has, as rows (instance_hook_script, ScriptMgr::StartInstanceHookScripts).
        // A loaded C++ instance keeps its own; these are McmGenericInstanceData's only.
        void OnCreatureCreate(Creature* creature) override;
        void OnCreatureDeath(Creature* creature) override;                  // no killer known: the target is the creature
        void OnCreatureKilled(Creature* creature, Unit* killer);   // GAP: upstream ZoneScript has no killer variant
        void CustomSpellCasted(uint32 spellId, Unit* caster = nullptr, Unit* target = nullptr) override;
        void OnPlayerDeath(Player* player) override;                        // event 3, source and target the dead player
        void OnGameObjectCreate(GameObject* go) override;                   // event 4, source and target the object
        // .lab instance done <slot>: offered where instance_hook_script has an event 5 row for (map, slot); the rows run with the
        // game master as source and target, after the slot is written DONE. (Through the generic hook: no new virtual.)
        bool OnMcmHook(uint32 hookId, void* args);   // GAP: upstream InstanceData has no OnMcmHook

    private:
        // INSTANCE_SLOT_SAVE_ON_DONE
        bool IsSaveOnDone(uint32 slot) const;
        std::vector<uint32> m_slots;
        std::vector<uint32> m_shadow;                       // what the save-on-done slots held at the last 3 (DONE) written to one of them
        std::string m_saved;
};
