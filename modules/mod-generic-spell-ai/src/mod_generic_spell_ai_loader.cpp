// SPDX-License-Identifier: GPL-2.0-or-later
// generic_spell_ai registered from the module: the MCM core has no copy of the Tortoise generic creature AI.
// The creature spells are read once when the world loads its custom tables, before any map spawns a creature.
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include "Config/Config.h"
#include "GenericSpellAI.h"

namespace
{
    class GenericSpellAIWorld : public WorldScript
    {
    public:
        GenericSpellAIWorld() : WorldScript("mod-generic-spell-ai_world", { WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE }) {}
        void OnLoadCustomDatabaseTable() override
        {
            mod_generic_spell_ai::LoadTemplateSpells();
        }
    };
}

void Addmod_generic_spell_aiScripts()
{
    // conf/mod-generic-spell-ai.conf: off, nothing is registered -- the world database's name finds no script.
    if (!sConfig.GetBoolDefault("mod-generic-spell-ai.Enable", true))
    {
        sLog.outString("[mod-generic-spell-ai] disabled by mod-generic-spell-ai.Enable -- no script registered");
        return;
    }
    new GenericSpellAIWorld();
    mod_generic_spell_ai::AddSC_generic_spell_ai();
    sLog.outString("[mod-generic-spell-ai] generic_spell_ai registered from the module");
}
