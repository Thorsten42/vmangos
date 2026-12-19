/*
 * Copyright (C) 2005-2011 MaNGOS <http://getmangos.com/>
 * Copyright (C) 2009-2011 MaNGOSZero <https://github.com/mangos/zero>
 *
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

#ifndef _SCRIPTMGR_H
#define _SCRIPTMGR_H

#include "Common.h"
#include "McmCoreApi.h"
#include "Mcm/McmHooks.h"
#include "Policies/Singleton.h"
#include "DBCEnums.h"
#include "ScriptCommands.h"
#include "UnitDefines.h"
#include "SpellDefines.h"
#include "SharedDefines.h"
#include "nonstd/optional.hpp"
#include "Log.h"
#include <algorithm>
#include <atomic>
#include <list>
#include <map>
#include <set>
#include <string>
#include <vector>

using nonstd::optional;

struct AreaTriggerEntry;
class Aura;
struct CleanDamage;
class Object;
class Unit;
class Player;
class Creature;
class CreatureAI;
class GameObject;
class WorldObject;
class GameObjectAI;
class InstanceData;
class Item;
class Map;
class Pet;
class Quest;
class SpellAuraHolder;
class SpellCaster;
class SpellCastTargets;
class SpellEntry;
class Spell;
class Totem;

typedef std::multimap<uint32, ScriptInfo> ScriptMap;
typedef std::map<uint32, ScriptMap > ScriptMapMap;

extern ScriptMapMap sAreaTriggerScripts;
extern ScriptMapMap sCreatureAIScripts;
extern ScriptMapMap sCreatureMovementScripts;
extern ScriptMapMap sCreatureSpellScripts;
extern ScriptMapMap sEventScripts;
extern ScriptMapMap sGameObjectScripts;
extern MCM_CORE_API ScriptMapMap sGenericScripts;
extern MCM_CORE_API ScriptMapMap sGossipScripts;
extern ScriptMapMap sQuestEndScripts;
extern ScriptMapMap sQuestStartScripts;
extern ScriptMapMap sSpellScripts;

#define MAX_SCRIPTS         5000                            //72 bytes each (approx 351kb)
#define VISIBLE_RANGE       (166.0f)                        //MAX visible range (size of grid)
#define DEFAULT_TEXT        "<ScriptDev2 Text Entry Missing!>"

#define TEXT_SOURCE_RANGE (-1000000)                        //the amount of entries each text source has available

#define TEXT_SOURCE_TEXT_START      TEXT_SOURCE_RANGE
#define TEXT_SOURCE_TEXT_END        TEXT_SOURCE_RANGE*2 + 1

#define TEXT_SOURCE_CUSTOM_START    TEXT_SOURCE_RANGE*2
#define TEXT_SOURCE_CUSTOM_END      TEXT_SOURCE_RANGE*3 + 1

//Generic scripting functions
void DoScriptText(int32 textId, WorldObject* pSource, Unit* pTarget = nullptr, int32 chatTypeOverride = -1);
// rangeOverride > 0: the radius of a text or boss emote (0 = the configured listen range)
void DoScriptText(int32 textId, WorldObject* pSource, Unit* pTarget, int32 chatTypeOverride, float rangeOverride);
void DoOrSimulateScriptTextForMap(int32 textId, uint32 creatureId, Map* pMap, Creature* pSource = nullptr, Unit* pTarget = nullptr);

// Returns a target based on the type specified.
WorldObject* GetTargetByType(WorldObject* pSource, WorldObject* pTarget, Map* pMap, uint8 targetType, uint32 param1 = 0u, uint32 param2 = 0u, SpellEntry const* pSpellEntry = nullptr);

//TODO: find better namings and definitions.
//N=Neutral, A=Alliance, H=Horde.
//NEUTRAL or FRIEND = Hostility to player surroundings (not a good definition)
//ACTIVE or PASSIVE = Hostility to environment surroundings.
enum eEscortFaction
{
    FACTION_ESCORT_A_NEUTRAL_PASSIVE    = 10,
    FACTION_ESCORT_H_NEUTRAL_PASSIVE    = 33,
    FACTION_ESCORT_N_NEUTRAL_PASSIVE    = 113,

    FACTION_ESCORT_A_NEUTRAL_ACTIVE     = 231,
    FACTION_ESCORT_H_NEUTRAL_ACTIVE     = 232,
    FACTION_ESCORT_N_NEUTRAL_ACTIVE     = 250,

    FACTION_ESCORT_N_FRIEND_PASSIVE     = 290,
    FACTION_ESCORT_N_FRIEND_ACTIVE      = 495,

    FACTION_ESCORT_A_PASSIVE            = 774,
    FACTION_ESCORT_H_PASSIVE            = 775,

    FACTION_ESCORT_N_ACTIVE             = 1986,
    FACTION_ESCORT_H_ACTIVE             = 2046
};

struct ScriptPointMove
{
    uint32 uiCreatureEntry;
    uint32 uiPointId;
    float  fX;
    float  fY;
    float  fZ;
    uint32 uiWaitTime;
};

struct StringTextData
{
    uint32 SoundId;
    uint8  Type;
    uint32 Language;
    uint32 Emote;
};

struct CreatureEscortData
{
    uint32 uiCreatureEntry;
    uint32 uiQuestEntry;
    uint32 uiEscortFaction;
    uint32 uiLastWaypointEntry;
};

struct SpellScript
{
    virtual ~SpellScript() = default;

    // called on spell init
    virtual void OnInit(Spell* /*spell*/) {}
    // called on success during Spell::Prepare
    virtual void OnSuccessfulStart(Spell* /*spell*/) const {}
    // called on success inside Spell::finish - for channels this only happens if whole channel went through
    virtual void OnSuccessfulFinish(Spell* /*spell*/) const {}
    // called at end of Spell::CheckCast - strict is true in Spell::Prepare
    virtual SpellCastResult OnCheckCast(Spell* /*spell*/, bool /*strict*/) const { return SPELL_CAST_OK; }
    // called before effect execution
    virtual bool OnEffectExecute(Spell* /*spell*/, SpellEffectIndex /*effIdx*/) const { return true; }
    // called in targeting to determine radius for spell
    virtual void OnSetTargetMap(Spell* /*spell*/, SpellEffectIndex /*effIdx*/, uint32& /*targetMode*/, float& /*radius*/, uint32& /*unMaxTargets*/, bool& /*selectClosestTargets*/) const {}
    // called on Unit Spell::CheckTarget
    virtual bool OnCheckTarget(Spell const* /*spell*/, GameObject* /*target*/, SpellEffectIndex /*eff*/) const { return true; }
    // called on GO Spell::AddGOTarget
    virtual bool OnCheckTarget(Spell const* /*spell*/, Unit* /*target*/, SpellEffectIndex /*eff*/) const { return true; }
    // called in Spell::cast on all successful checks and after taking reagents
    virtual void OnCast(Spell* /*spell*/) const {}
    // called in Spell::DoAllEffectOnTarget, for Unit case right before damage/heal is dealt and procs happen
    virtual void OnHit(Spell* /*spell*/, SpellMissInfo /*missInfo*/) const {}
    // called in Spell::DoAllEffectOnTarget for Unit targets only, after damage/heal is dealt and procs have happened
    virtual void OnAfterHit(Spell* /*spell*/) const {}
    // called after summoning a creature
    virtual void OnSummon(Spell* /*spell*/, Creature* /*summon*/) const {}
    // called after summoning a gameobject
    virtual void OnSummon(Spell* /*spell*/, GameObject* /*summon*/) const {}
    // called from dispel effect handler if we successfully remove a debuff
    virtual void OnSuccessfulDispel(Spell* /*spell*/, SpellEffectIndex /*effIdx*/) const {}
    // Hooks below are appended (API minor 22): all are no-op by default.
    // called at the end of Spell::finish for success and failure (OnSuccessfulFinish is success only)
    virtual void OnFinish(Spell* /*spell*/, bool /*ok*/) const {}
    // called when a finisher spent combo points, before they are cleared
    virtual void OnComboPointsSpent(Spell* /*spell*/, uint8 /*comboPoints*/) const {}
    // called after the target list of an effect was resolved, allows editing the list
    virtual void OnTargetMapFilled(Spell* /*spell*/, SpellEffectIndex /*effIdx*/, uint32 /*targetMode*/, std::list<Unit*>& /*targets*/) const {}
    // called at the end of Spell::Prepare proc flag setup
    virtual void OnPrepareProcFlags(Spell* /*spell*/, bool& /*canTrigger*/, uint32& /*procAttacker*/, uint32& /*procVictim*/) const {}
    // called in Spell::DoAllEffectOnTarget right before the proc system is fed (heal, damage, dispel)
    virtual void OnBeforeProc(Spell* /*spell*/, Unit* /*target*/, SpellMissInfo /*missInfo*/, uint32& /*procAttacker*/, uint32& /*procVictim*/, uint32& /*procEx*/, bool& /*triggerWeaponProcs*/) const {}
    // called after a heal landed, gain is the effective heal (overheal excluded)
    virtual void OnAfterHeal(Spell* /*spell*/, Unit* /*target*/, uint32 /*heal*/, int32 /*gain*/, bool /*crit*/) const {}
    // called in the school damage and weapon damage effect handlers before the damage is added, damage may be modified
    virtual void OnEffectDamageCalculate(Spell* /*spell*/, SpellEffectIndex /*effIdx*/, float& /*damage*/) const {}
    // called in the heal effect handler before bonuses, return false to skip the default heal
    virtual bool OnEffectHealCalculate(Spell* /*spell*/, SpellEffectIndex /*effIdx*/, int32& /*heal*/) const { return true; }
    // called after the effect handler ran (counterpart of OnEffectExecute)
    virtual void OnEffectExecuted(Spell* /*spell*/, SpellEffectIndex /*effIdx*/) const {}
    // called when the crit chance of the spell is calculated, before spell mods
    virtual void OnSpellCritChanceCalculate(Spell* /*spell*/, Unit const* /*victim*/, float& /*critChance*/) const {}
    // called in Spell::CalculatePowerCost, a returned value replaces the cost
    virtual optional<uint32> OnCalculatePowerCost(SpellEntry const* /*spellInfo*/, Unit* /*caster*/, Spell* /*spell*/, Item* /*castItem*/) const { return optional<uint32>(); }
    // called in Spell::TakePower, return false to skip taking power
    virtual bool OnTakePower(Spell* /*spell*/) const { return true; }
    // called in Spell::TakeAmmo, return false to skip taking ammo
    virtual bool OnTakeAmmo(Spell* /*spell*/) const { return true; }
    // Hooks below are appended (API minor 28): all keep the default behaviour.
    // called where Spell::CheckCast / CheckPetCast refuse a non-combat spell while the caster is in combat, true allows the cast
    virtual bool OnCanCastNonCombatSpellInCombat(Spell* /*spell*/) const { return false; }
    // called in the mount check of Spell::CheckCast (SPELL_AURA_MOUNTED): a result other than SPELL_CAST_OK refuses the cast,
    // SPELL_CAST_OK allows the mount where the map does not allow mounts; no value keeps the default check
    virtual optional<SpellCastResult> OnCheckMount(Spell* /*spell*/) const { return optional<SpellCastResult>(); }
    // Hooks below are appended (API minor 35): all keep the default behaviour.
    // called in Spell::EffectDestroyAllTotems for each totem of the caster, before the totem is unsummoned
    virtual void OnDestroyTotem(Spell* /*spell*/, Totem* /*totem*/) const {}
    // Hooks below are appended (API minor 39): all keep the default behaviour.
    // called where a TARGET_LOCATION_CASTER_TARGET_POSITION spell takes its destination from the unit target:
    // true lets the core set it, false means the script has set (or deliberately left unset) the destination
    virtual bool OnSetTargetDestination(Spell* /*spell*/, Unit* /*target*/) const { return true; }
    // Hooks below are appended (API minor 59): all keep the default behaviour.
    // called by the dispel effect for each dispelled aura, after it was removed (OnSuccessfulDispel follows once for all)
    virtual void OnSuccessfulSpecificDispel(Spell* /*spell*/, SpellEffectIndex /*effIdx*/, uint32 /*removedAura*/, ObjectGuid const& /*removedAuraCasterGuid*/, uint32 /*dispelCount*/) const {}

    // Hooks below are appended (API minor 60): all keep the default behaviour.
    // called by the guardian summon effect for each guardian after the core set it up, right before it is added to the
    // map; summonIndex counts the guardians of this cast from 0
    virtual void OnSummonBeforeAdd(Spell* /*spell*/, Pet* /*summon*/, uint32 /*summonIndex*/) const {}
};

struct AuraScript
{
    virtual ~AuraScript() = default;

    // called on SpellAuraHolder creation - caster can be nullptr
    virtual void OnHolderInit(SpellAuraHolder* /*holder*/, WorldObject* /*caster*/) {}
    // called after end of aura object constructor
    virtual void OnAuraInit(Aura* /*aura*/) {}
    // called during any event that calculates aura modifier amount - caster can be nullptr
    virtual int32 OnAuraValueCalculate(Aura* /*aura*/, Unit* /*caster*/, Unit* /*target*/, SpellEntry const* /*spellProto*/, SpellEffectIndex /*effIdx*/, Item* /*castItem*/, int32 value) { return value; }
    // called during duration calculation - target can be nullptr for channel duration calculation
    virtual int32 OnDurationCalculate(WorldObject const* /*caster*/, Unit const* /*target*/, int32 duration) { return duration; }
    //called in Aura::ApplyModifier
    virtual void OnBeforeApply(Aura* /*aura*/, bool /*apply*/) {}
    // called in Aura::ApplyModifier
    virtual void OnAfterApply(Aura* /*aura*/, bool /*apply*/) {}
    // called during proc eligibility checking, pOwner is the unit on which the aura is applied
    virtual optional<SpellProcEventTriggerCheck> OnCheckProc(Unit const* /*pOwner*/, Unit* /*pVictim*/, SpellAuraHolder* /*holder*/, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procExtra*/, WeaponAttackType /*attType*/, bool /*isVictim*/) { optional<SpellProcEventTriggerCheck> nothing; return nothing; }
    // called before proc handler, pOwner is the unit on which the aura is applied
    virtual optional<SpellAuraProcResult> OnProc(Unit* /*pOwner*/, Unit* /*pVictim*/, uint32 /*amount*/, int32 /*originalAmount*/, Aura* /*triggeredByAura*/, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) { optional<SpellAuraProcResult> nothing; return nothing; }
    // called on absorb of this aura
    virtual void OnAbsorb(Aura* /*aura*/, int32& /*currentAbsorb*/, int32& /*remainingDamage*/, bool& /*dropCharge*/, DamageEffectType /*damageType*/) {}
    // called on mana shield absorb of this aura
    virtual void OnManaAbsorb(Aura* /*aura*/, int32& /*currentAbsorb*/, int32& /*remainingDamage*/) {}
    // called on periodic auras which need amount calculation (damage, heal, burn, drain)
    virtual void OnPeriodicCalculateAmount(Aura* /*aura*/, float& /*amount*/) {}
    // called on periodic spell trigger
    virtual void OnPeriodicTrigger(Aura* /*aura*/, Unit* caster, Unit* target, WorldObject* targetObject, SpellEntry const*& spellInfo) {}
    // called on periodic dummy
    virtual void OnPeriodicDummy(Aura* /*aura*/) {}
    // called on periodic tick end
    virtual void OnPeriodicTickEnd(Aura* /*aura*/) {}
    // called on AreaAura target checking
    virtual bool OnAreaAuraCheckTarget(Aura const* aura, Unit* target) { return true; }
    // called by the dispel effect for each dispelled holder, before the holder is removed (appended last: keeps the vtable of older modules valid)
    virtual void OnDispel(SpellAuraHolder* /*holder*/, Unit* /*target*/, Spell* /*dispelSpell*/, uint32 /*dispelCount*/) {}
    // Hooks below are appended (API minor 22): all are no-op by default.
    // called on every aura script of the unit after its shapeshift form changed
    virtual void OnAfterShapeshift(Aura* /*aura*/, ShapeshiftForm /*oldForm*/, ShapeshiftForm /*newForm*/) {}
    // called in the periodic damage tick before the damage bonuses (SPELL_AURA_PERIODIC_DAMAGE(_PERCENT))
    virtual void OnPeriodicDamageCalculateAmount(Aura* /*aura*/, float& /*amount*/) {}
    // called right before the periodic damage is dealt; addThreat false deals the tick without threat
    virtual void OnPeriodicDamageBeforeDeal(Aura* /*aura*/, uint32 /*damage*/, CleanDamage const* /*cleanDamage*/, bool& /*addThreat*/) {}
    // called after the periodic damage was dealt, damage is the damage really dealt
    virtual void OnPeriodicDamageAfterDeal(Aura* /*aura*/, uint32 /*damage*/, CleanDamage const* /*cleanDamage*/) {}
    // called for every aura of the caster on each periodic heal tick, modifierAura is one aura effect of the script owner
    virtual void OnPeriodicHealingBonus(Aura* /*periodicAura*/, Aura* /*modifierAura*/, Unit* /*caster*/, Unit* /*target*/, uint32& /*amount*/) {}
    // called for every aura of the hated unit when threat is calculated
    virtual void OnThreatCalculate(Aura* /*aura*/, SpellEntry const* /*threatSpell*/, SpellSchoolMask /*schoolMask*/, float& /*threat*/) {}
    // called at the start of every periodic tick of the aura itself
    virtual void OnPeriodicTick(Aura* /*aura*/) {}
    // Hooks below are appended (API minor 31): all keep the default behaviour.
    // called for every aura effect of a player's aura scripts in Player::UpdateManaRegen; baseRegen is the spirit
    // based regen (after SPELL_AURA_MOD_POWER_REGEN_PERCENT), mp5Regen the SPELL_AURA_MOD_POWER_REGEN part, both per second
    virtual void OnManaRegenCalculate(Aura* /*aura*/, float& /*baseRegen*/, float& /*mp5Regen*/) {}
    // called after a proc used a charge of the holder (the holder may have no charge left and be about to be removed)
    virtual void OnAuraChargesChanged(SpellAuraHolder* /*holder*/) {}
    // Hooks below are appended (API minor 34): all keep the default behaviour.
    // called in Unit::SpellHealingBonusTaken for every SPELL_AURA_DUMMY aura with a script on the healed unit,
    // before the core's own taken mods; takenTotalMod is the percent factor applied to the heal
    virtual void OnSpellHealingBonusTaken(Aura* /*aura*/, SpellCaster const* /*caster*/, SpellEntry const* /*spellInfo*/, SpellEffectIndex /*effIdx*/, float /*healAmount*/, DamageEffectType /*damageType*/, uint32 /*stack*/, Spell* /*spell*/, float& /*takenTotalMod*/) {}
    // Hooks below are appended (API minor 37): all keep the default behaviour.
    // called for the first effect of every scripted aura of a unit after a SPELL_AURA_MOD_CASTING_SPEED_NOT_STACK aura changed its cast speed
    virtual void OnCastSpeedChanged(Aura* /*aura*/) {}
    // Hooks below are appended (API minor 40): all keep the default behaviour.
    // called in Spell::CheckCast of a shapeshift spell for the first effect of every scripted aura of the caster:
    // true refuses the cast (SPELL_FAILED_NOT_SHAPESHIFT)
    virtual bool BlocksShapeshift(Aura* /*aura*/) { return false; }
    // called when this shapeshift aura is removed: a spell id other than 0 removes the form's boosts and the owner
    // casts that spell on itself in place of the regular form exit
    virtual uint32 GetShapeshiftExitSpell(Aura* /*aura*/, ShapeshiftForm /*form*/) { return 0; }
    // Hooks below are appended (API minor 41): all keep the default behaviour.
    // called when a transform aura is applied: true means the script wrote the display id (and scale) and the core's
    // own display choice is skipped
    virtual bool OnTransformDisplay(Aura* /*aura*/, uint32& /*displayId*/, float& /*scale*/) { return false; }
    // Hooks below are appended (API minor 59): all keep the default behaviour.
    // called for the first effect of every scripted aura of the charmer and of the charmed unit when a charm starts
    // (apply, after the charm is set up) or ends (before the charmer is cleared); caster can be nullptr at the end
    virtual void OnCharmStateChanged(Aura* /*aura*/, Unit* /*caster*/, Unit* /*target*/, bool /*apply*/) {}
};

struct Script
{
    Script() :
        Name(""), pGossipHello(nullptr), pGOGossipHello(nullptr), pQuestAcceptNPC(nullptr),
        pGossipSelect(nullptr), pGOGossipSelect(nullptr),
        pGossipSelectWithCode(nullptr), pGOGossipSelectWithCode(nullptr), pQuestComplete(nullptr),
        pNPCDialogStatus(nullptr), pGODialogStatus(nullptr), pQuestRewardedNPC(nullptr), pQuestRewardedGO(nullptr), pGOHello(nullptr), pAreaTrigger(nullptr),
        pProcessEventId(nullptr), pGOQuestAccept(nullptr),
        pEffectDummyCreature(nullptr), pEffectDummyGameObj(nullptr),
        pEffectAuraDummy(nullptr), pGOOpen(nullptr),
        GOGetAI(nullptr), GetAI(nullptr), GetInstanceData(nullptr), GetSpellScript(nullptr), GetAuraScript(nullptr), pItemUse(nullptr), pItemUseSpell(nullptr)
    {}

    std::string Name;

    // Methods to be scripted
    bool (*pGossipHello             )(Player*, Creature*);
    bool (*pGOGossipHello           )(Player*, GameObject*);
    bool (*pQuestAcceptNPC          )(Player*, Creature*, Quest const*);
    bool (*pGossipSelect            )(Player*, Creature*, uint32, uint32);
    bool (*pGOGossipSelect          )(Player*, GameObject*, uint32, uint32);
    bool (*pGossipSelectWithCode    )(Player*, Creature*, uint32, uint32, char const*);
    bool (*pGOGossipSelectWithCode  )(Player*, GameObject*, uint32, uint32, char const*);
    bool (*pQuestComplete           )(Player*, Creature*, Quest const*);
    uint32 (*pNPCDialogStatus       )(Player*, Creature*);
    uint32 (*pGODialogStatus        )(Player*, GameObject*);
    bool (*pQuestRewardedNPC        )(Player*, Creature*, Quest const*);
    bool (*pQuestRewardedGO         )(Player*, GameObject*, Quest const*);
    bool (*pGOHello                 )(Player*, GameObject*);
    bool (*pAreaTrigger             )(Player*, AreaTriggerEntry const*);
    bool (*pProcessEventId          )(uint32, Object*, Object*, bool);
    bool (*pGOQuestAccept           )(Player*, GameObject*, Quest const*);
    bool (*pEffectDummyCreature     )(WorldObject*, uint32, SpellEffectIndex, Creature*);
    bool (*pEffectDummyGameObj      )(WorldObject*, uint32, SpellEffectIndex, GameObject*);
    bool (*pEffectAuraDummy         )(Aura const*, bool);
    bool (*pGOOpen                   )(Player* pUser, GameObject* gobj);

    GameObjectAI* (*GOGetAI)(GameObject* pGo);
    CreatureAI* (*GetAI)(Creature*);
    InstanceData* (*GetInstanceData)(Map*);
    SpellScript* (*GetSpellScript)(SpellEntry const*);
    AuraScript* (*GetAuraScript)(SpellEntry const*);
    // appended last (minor 14): older modules keep their field offsets
    bool (*pItemUse                  )(Player*, Item*, SpellCastTargets&);
    bool (*pItemUseSpell             )(Player*, Item*, SpellCastTargets const&);

    void RegisterSelf(bool reportUnused = true);
};

class ScriptMgr
{
    public:
#ifdef MCM_COMPAT_SCRIPTMGR_MEMBERS
        MCM_COMPAT_SCRIPTMGR_MEMBERS
#endif
        ScriptMgr();
        ~ScriptMgr();

        void LoadAreaTriggerScripts();
        void LoadGameObjectScripts();
        void LoadQuestEndScripts();
        void LoadQuestStartScripts();
        void LoadEventScripts();
        void LoadSpellScripts();
        void LoadCreatureSpellScripts();
        void LoadGenericScripts();
        void LoadGossipScripts();
        void LoadCreatureMovementScripts();
        void LoadCreatureEventAIScripts();

        void CheckAllScriptTexts();
        bool CheckScriptTargets(uint32 targetType, uint32 targetParam1, uint32 targetParam2, char const* tableName, uint32 tableEntry);

        void LoadScriptNames();
        void LoadEventIdScripts();
        uint32 GetEventIdScriptId(uint32 eventId) const;

        char const* GetScriptName(uint32 id) const { return id < m_scriptNames.size() ? m_scriptNames[id].c_str() : ""; }
        uint32 GetScriptId(char const* name) const;
        uint32 GetScriptIdsCount() const { return m_scriptNames.size(); }
        
        void Initialize();
        void LoadDatabase();

        typedef void(*ScriptLoaderCallbackType)();
        typedef void(*ModulesLoaderCallbackType)();

        void SetScriptLoader(ScriptLoaderCallbackType scriptLoaderCallback) { m_scriptLoaderCallback = scriptLoaderCallback; }
        void SetModulesLoader(ModulesLoaderCallbackType modulesLoaderCallback) { m_modulesLoaderCallback = modulesLoaderCallback; }

        // Runtime module swap (console `module load` / `module unload`). The host (mangosd) supplies the two library steps:
        // open the library and run its AddModulesScripts, and forget it. The scripts a module registers while its name is the
        // registering scope are recorded, so they can be taken out again.
        typedef bool(*ModuleOpenFunction)(char const* moduleName);
        typedef bool(*ModuleCloseFunction)(char const* moduleName);
        void SetModuleSwapper(ModuleOpenFunction open, ModuleCloseFunction close);
        // names the module whose scripts register until EndModuleScope; the host brackets AddModulesScripts with these
        void BeginModuleScope(char const* moduleName);
        void EndModuleScope();
        // false: not loaded (the log says why). replacedScripts = scripts that took the id of a script that was there.
        bool LoadModuleWhileRunning(char const* moduleName, uint32& replacedScripts, uint32& newCreatureAIs);
        // false: the module has no script registered (not loaded, or unloaded already) or cannot be unloaded
        bool UnloadModuleWhileRunning(char const* moduleName, uint32& removedScripts, uint32& newCreatureAIs, std::string& refusal);

        void LoadScriptTexts();
        void LoadScriptTextsCustom();
        void LoadScriptWaypoints();
        void LoadEscortData();

        StringTextData const* GetTextData(int32 uiTextId) const
        {
            TextDataMap::const_iterator itr = m_mTextDataMap.find(uiTextId);

            if (itr == m_mTextDataMap.end())
                return nullptr;

            return &itr->second;
        }
        
        CreatureEscortData const* GetEscortData(int32 creature_id) const
        {
            EscortDataMap::const_iterator itr = m_mEscortDataMap.find(creature_id);

            if (itr == m_mEscortDataMap.end())
                return nullptr;

            return &itr->second;
        }

        std::vector<ScriptPointMove> const& GetPointMoveList(uint32 uiCreatureEntry) const
        {
            static std::vector<ScriptPointMove> vEmpty;

            auto itr = m_mPointMoveMap.find(uiCreatureEntry);

            if (itr == m_mPointMoveMap.end())
                return vEmpty;

            return itr->second;
        }

        bool IsCreatureGuidReferencedInScripts(uint32 dbGuid) const
        {
            return m_referencedCreatureGuids.find(dbGuid) != m_referencedCreatureGuids.end();
        }

        bool IsGameObjectGuidReferencedInScripts(uint32 dbGuid) const
        {
            return m_referencedGameObjectGuids.find(dbGuid) != m_referencedGameObjectGuids.end();
        }

        uint32 IncreaseScheduledScriptsCount() { return (uint32)++m_scheduledScripts; }
        uint32 DecreaseScheduledScriptCount() { return (uint32)--m_scheduledScripts; }
        uint32 DecreaseScheduledScriptCount(size_t count) { return (uint32)(m_scheduledScripts -= count); }
        bool IsScriptScheduled() const { return m_scheduledScripts > 0; }

        CreatureAI* GetCreatureAI(Creature* pCreature);
        GameObjectAI* GetGameObjectAI(GameObject* pGob);
        InstanceData* CreateInstanceData(Map* pMap);
        SpellScript* GetSpellScript(SpellEntry const* pSpell);
        AuraScript* GetAuraScript(SpellEntry const* pSpell);

        bool OnGossipHello(Player* pPlayer, Creature* pCreature);
        bool OnGossipHello(Player* pPlayer, GameObject* pGameObject);
        bool OnAddonMessage(Player* from, std::string const& msg);
        bool OnGossipSelect(Player* pPlayer, Creature* pCreature, uint32 sender, uint32 action, char const* code);
        bool OnGossipSelect(Player* pPlayer, GameObject* pGameObject, uint32 sender, uint32 action, char const* code);
        bool OnQuestAccept(Player* pPlayer, Creature* pCreature, Quest const* pQuest);
        bool OnQuestAccept(Player* pPlayer, GameObject* pGameObject, Quest const* pQuest);
        bool OnQuestRewarded(Player* pPlayer, Creature* pCreature, Quest const* pQuest);
        bool OnQuestRewarded(Player* pPlayer, GameObject* pGameObject, Quest const* pQuest);
        uint32 GetDialogStatus(Player* pPlayer, Creature* pCreature);
        uint32 GetDialogStatus(Player* pPlayer, GameObject* pGameObject);
        bool OnGameObjectUse(Player* pPlayer, GameObject* pGameObject);
        bool OnGameObjectOpen(Player* pPlayer, GameObject* pGameObject);
        bool OnItemUse(Player* pPlayer, Item* pItem, SpellCastTargets& targets);
        bool OnItemUseSpell(Player* pPlayer, Item* pItem, SpellCastTargets const& targets);
        bool OnAreaTrigger(Player* pPlayer, AreaTriggerEntry const* atEntry);
        bool OnProcessEvent(uint32 eventId, Object* pSource, Object* pTarget, bool isStart);
        bool OnEffectDummy(WorldObject* pCaster, uint32 spellId, SpellEffectIndex effIndex, Creature* pTarget);
        bool OnEffectDummy(WorldObject* pCaster, uint32 spellId, SpellEffectIndex effIndex, GameObject* pTarget);
        bool OnAuraDummy(Aura const* pAura, bool apply);

    private:
        void CollectPossibleEventIds(std::set<uint32>& eventIds);
        void CollectPossibleGenericIds(std::set<uint32>& eventIds);
        void LoadScripts(ScriptMapMap& scripts, char const* tablename);
        void CheckScriptTexts(ScriptMapMap const& scripts);

        typedef std::vector<std::string> ScriptNameMap;
        typedef std::unordered_map<uint32, uint32> AreaTriggerScriptMap;
        typedef std::unordered_map<uint32, uint32> EventIdScriptMap;
        
        //Maps and lists
        typedef std::unordered_map<int32, StringTextData> TextDataMap;
        typedef std::unordered_map<uint32, std::vector<ScriptPointMove> > PointMoveMap;
        typedef std::unordered_map<int32, CreatureEscortData> EscortDataMap;

        EventIdScriptMap        m_EventIdScripts;
        ScriptNameMap           m_scriptNames;
        
        TextDataMap     m_mTextDataMap;                     //additional data for text strings
        PointMoveMap    m_mPointMoveMap;                    //coordinates for waypoints
        EscortDataMap   m_mEscortDataMap;                   // Data for escort quests scripted via DB
        std::set<uint32> m_referencedCreatureGuids;
        std::set<uint32> m_referencedGameObjectGuids;

        //atomic op counter for active scripts amount
        std::atomic<int> m_scheduledScripts;
        ScriptLoaderCallbackType m_scriptLoaderCallback = nullptr;
        ModulesLoaderCallbackType m_modulesLoaderCallback = nullptr;
};

#define sScriptMgr MaNGOS::Singleton<ScriptMgr>::Instance()

// One instance of the core's state for the core and every dynamic module (Windows): the registry statics and num_sc_scripts live in
// mangosd.exe (MCM_CORE_API, shared/McmCoreApi.h).

extern MCM_CORE_API int num_sc_scripts;

// A script object registered while a module is the registering scope is recorded with a function that takes it out again
// (adds the ids it holds to `ids`; with remove also takes it out of the registry and the hooks and deletes it; false if it is not there any more).
// `named` is IsDatabaseBound() read at registration: the record never calls a virtual of an object whose library may be gone.
MCM_CORE_API void McmNoteModuleScriptObject(void* script, bool named, bool (*op)(void* script, std::set<uint32>& ids, bool remove, bool named));
// A module called McmWantHook / McmOverride* while it registered: its code stays wired in, only a restart takes it out.
MCM_CORE_API void McmNoteModuleOverride();
// A script object that a registering module takes the name over from (a core script, or another module's): it is kept, not deleted,
// and put back when the module goes. False when no module is registering: the caller deletes it as before.
// The restore function puts the object back and returns null, or returns the object that holds one of its ids now (nothing is put back).
// replacer is the new object that took the name: its module owns the entry (also at start-up, after every module scope has ended).
MCM_CORE_API bool McmNoteReplacedScriptObject(void* script, void* replacer, void* (*restore)(void* script, std::vector<uint32> const& ids, std::vector<uint16> const& hooks),
                                              std::vector<uint32> const& ids, std::vector<uint16> const& hooks);
// The content checksum of the library file a module is opened from: an instance made by a retired build whose file is identical to the
// one registered now is not stale (its data class is the same code).
MCM_CORE_API void McmNoteModuleBuild(char const* moduleName, unsigned long long checksum);
// A script object the registry deletes itself (not assigned in the database, replaced): no record of a module keeps its address.
MCM_CORE_API void McmForgetModuleScriptObject(void* script);

namespace mcm_swap
{
    void RunWorldCustomDatabaseTableHooks();
    void RunWorldStartupHooks();
}

// Script objects of the module system (AzerothCore-style hooks):
// a script registers itself on construction, for the hooks it lists.

class ScriptObject
{
    public:
        virtual bool IsDatabaseBound() const { return false; }
        virtual bool IsAfterDatabaseLoad() const { return IsDatabaseBound(); }
        virtual void CheckValidity() {}
        // MCM extension hook (Mcm/McmHooks.h): true = handled. A module built before the hook existed answers false.
        virtual bool OnMcmHook(uint32 /*id*/, McmHookArgs const* /*args*/) { return false; }

        std::string const& GetName() const { return m_name; }
        uint16 GetTotalAvailableHooks() const { return m_totalAvailableHooks; }

    protected:
        explicit ScriptObject(char const* name, uint16 totalAvailableHooks = 0)
            : m_name(name), m_totalAvailableHooks(totalAvailableHooks)
        {
        }

        virtual ~ScriptObject() = default;

    private:
        std::string const m_name;
        uint16 const m_totalAvailableHooks;
};

template<class TScript>
class ScriptRegistry
{
    public:
        typedef std::map<uint32, TScript*> ScriptMap;
        typedef std::vector<std::pair<TScript*, std::vector<uint16>>> AfterDatabaseLoadScriptList;
        typedef std::vector<std::vector<TScript*>> EnabledHooksList;

        static ScriptMap ScriptPointerList;
        static AfterDatabaseLoadScriptList AfterDatabaseLoadScripts;
        static EnabledHooksList EnabledHooks;

        static void InitEnabledHooksIfNeeded(uint16 totalAvailableHooks)
        {
            if (EnabledHooks.size() < totalAvailableHooks)
                EnabledHooks.resize(totalAvailableHooks);
        }

        static void AddScript(TScript* script, std::vector<uint16> enabledHooks = {})
        {
            if (!script)
                return;

            if (!CheckMemory(script))
                return;

            InitEnabledHooksIfNeeded(script->GetTotalAvailableHooks());
            McmNoteModuleScriptObject(script, script->IsDatabaseBound(), &ScriptRegistry<TScript>::ScriptOfModule);

            if (script->IsAfterDatabaseLoad())
            {
                AfterDatabaseLoadScripts.emplace_back(script, std::move(enabledHooks));
                return;
            }

            AddLoadedScript(script, _scriptIdCounter++, std::move(enabledHooks));
        }

        static void AddAfterDatabaseLoadScripts()
        {
            for (auto& scriptData : AfterDatabaseLoadScripts)
            {
                TScript* script = scriptData.first;

                if (!script)
                    continue;

                if (!CheckMemory(script, script))
                {
                    scriptData.first = nullptr;
                    continue;
                }

                if (script->IsDatabaseBound())
                {
                    uint32 const scriptId = sScriptMgr.GetScriptId(script->GetName().c_str());
                    if (!scriptId)
                    {
                        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Script named %s is not assigned in the database.", script->GetName().c_str());
                        McmForgetModuleScriptObject(script);
                        delete script;
                        scriptData.first = nullptr;
                        continue;
                    }

                    TScript* oldScript = GetScriptByName(script->GetName());
                    if (oldScript)
                    {
                        // Out of the lists; a module registering keeps it to give back when the module goes, else it is deleted.
                        std::vector<uint32> oldIds;
                        std::vector<uint16> oldHooks;
                        for (auto const& scriptPair : ScriptPointerList)
                            if (scriptPair.second == oldScript)
                                oldIds.push_back(scriptPair.first);
                        for (size_t hook = 0; hook < EnabledHooks.size(); ++hook)
                            if (std::find(EnabledHooks[hook].begin(), EnabledHooks[hook].end(), oldScript) != EnabledHooks[hook].end())
                                oldHooks.push_back(uint16(hook));
                        if (McmNoteReplacedScriptObject(oldScript, script, &ScriptRegistry<TScript>::RestoreReplaced, oldIds, oldHooks))
                            DetachScript(oldScript);
                        else
                        {
                            McmForgetModuleScriptObject(oldScript);
                            RemoveScript(oldScript);
                        }
                    }

                    AddLoadedScript(script, scriptId, std::move(scriptData.second));
                    scriptData.first = nullptr;
                }
                else
                {
                    AddLoadedScript(script, _scriptIdCounter++, std::move(scriptData.second));
                    scriptData.first = nullptr;
                }
            }

            AfterDatabaseLoadScripts.clear();
        }

        static TScript* GetScriptById(uint32 id)
        {
            auto itr = ScriptPointerList.find(id);
            return itr != ScriptPointerList.end() ? itr->second : nullptr;
        }

        static TScript* GetScriptByName(std::string const& name)
        {
            for (auto const& scriptPair : ScriptPointerList)
                if (scriptPair.second && scriptPair.second->GetName() == name)
                    return scriptPair.second;

            return nullptr;
        }

        template<class Callback>
        static void ForEach(Callback&& callback)
        {
            for (auto const& scriptPair : ScriptPointerList)
                if (scriptPair.second)
                    callback(scriptPair.second);
        }

        // VMaNGOS port: lets a caller skip work done only for a hook's scripts.
        static bool HasEnabledHook(uint16 hook)
        {
            return hook < EnabledHooks.size() && !EnabledHooks[hook].empty();
        }

        template<class Callback>
        static void ForEachEnabledHook(uint16 hook, Callback&& callback)
        {
            if (hook >= EnabledHooks.size())
                return;

            for (TScript* script : EnabledHooks[hook])
                if (script)
                    callback(script);
        }

        template<class Callback>
        static bool ForEachWithReturn(Callback&& callback)
        {
            for (auto const& scriptPair : ScriptPointerList)
                if (scriptPair.second && callback(scriptPair.second))
                    return true;

            return false;
        }

        template<class Callback>
        static bool ForEachEnabledHookWithReturn(uint16 hook, Callback&& callback)
        {
            if (hook >= EnabledHooks.size())
                return false;

            for (TScript* script : EnabledHooks[hook])
                if (script && callback(script))
                    return true;

            return false;
        }

        static void Unload()
        {
            std::set<TScript*> deletedScripts;

            for (auto const& scriptPair : ScriptPointerList)
            {
                TScript* script = scriptPair.second;
                if (script && deletedScripts.insert(script).second)
                    delete script;
            }

            for (auto const& scriptData : AfterDatabaseLoadScripts)
            {
                TScript* script = scriptData.first;
                if (script && deletedScripts.insert(script).second)
                    delete script;
            }

            ScriptPointerList.clear();
            AfterDatabaseLoadScripts.clear();
            EnabledHooks.clear();
            _scriptIdCounter = 0;
        }

    private:
        static bool CheckMemory(TScript* script, TScript* allowedDuplicate = nullptr)
        {
            for (auto const& scriptPair : ScriptPointerList)
            {
                if (scriptPair.second == script && scriptPair.second != allowedDuplicate)
                {
                    sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Script %s uses the same memory pointer as an already registered script.", script->GetName().c_str());
                    return false;
                }
            }

            for (auto const& scriptData : AfterDatabaseLoadScripts)
            {
                if (scriptData.first == script && scriptData.first != allowedDuplicate)
                {
                    sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Script %s uses the same memory pointer as an already registered after-load script.", script->GetName().c_str());
                    return false;
                }
            }

            return true;
        }

        static void AddLoadedScript(TScript* script, uint32 scriptId, std::vector<uint16> enabledHooks)
        {
            script->CheckValidity();
            RegisterEnabledHooks(script, enabledHooks);
            ScriptPointerList[scriptId] = script;
            ++num_sc_scripts;
        }

        static void RegisterEnabledHooks(TScript* script, std::vector<uint16> const& enabledHooks)
        {
            InitEnabledHooksIfNeeded(script->GetTotalAvailableHooks());

            for (uint16 hook : enabledHooks)
            {
                if (hook >= EnabledHooks.size())
                {
                    sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Script %s tried to register invalid hook index %u.", script->GetName().c_str(), hook);
                    continue;
                }

                EnabledHooks[hook].push_back(script);
            }
        }

        // a module's script: the ids it holds (only the ids of a database-bound script are script names; the key of any other is a counter);
        // with remove it is taken out of the lists and hooks. It is not deleted: an AI or an instance made from it may still run its code.
        static bool ScriptOfModule(void* object, std::set<uint32>& ids, bool remove, bool named)
        {
            TScript* const script = static_cast<TScript*>(object);
            bool found = false;
            for (auto itr = ScriptPointerList.begin(); itr != ScriptPointerList.end();)
            {
                if (itr->second == script)
                {
                    if (named && itr->first)
                        ids.insert(itr->first);
                    found = true;
                    if (remove)
                    {
                        --num_sc_scripts;
                        itr = ScriptPointerList.erase(itr);
                        continue;
                    }
                }
                ++itr;
            }
            for (auto& pending : AfterDatabaseLoadScripts)
                if (pending.first == script)
                {
                    found = true;
                    if (remove)
                        pending.first = nullptr;
                }
            if (remove)
                for (std::vector<TScript*>& hookScripts : EnabledHooks)
                    hookScripts.erase(std::remove(hookScripts.begin(), hookScripts.end(), script), hookScripts.end());
            return found;
        }

        // a script a module replaced comes back where it was, with its hooks, when every id of it is free; else the holder is returned
        static void* RestoreReplaced(void* object, std::vector<uint32> const& ids, std::vector<uint16> const& hooks)
        {
            TScript* const script = static_cast<TScript*>(object);
            for (uint32 id : ids)
            {
                auto const held = ScriptPointerList.find(id);
                if (held != ScriptPointerList.end())
                    return held->second;
            }
            for (uint32 id : ids)
            {
                ScriptPointerList[id] = script;
                ++num_sc_scripts;
            }
            for (uint16 hook : hooks)
                if (hook < EnabledHooks.size() && std::find(EnabledHooks[hook].begin(), EnabledHooks[hook].end(), script) == EnabledHooks[hook].end())
                    EnabledHooks[hook].push_back(script);
            return nullptr;
        }

        // out of the lists and hooks, kept alive
        static void DetachScript(TScript* script)
        {
            for (auto itr = ScriptPointerList.begin(); itr != ScriptPointerList.end();)
            {
                if (itr->second == script)
                {
                    --num_sc_scripts;
                    itr = ScriptPointerList.erase(itr);
                }
                else
                    ++itr;
            }
            for (std::vector<TScript*>& hookScripts : EnabledHooks)
                hookScripts.erase(std::remove(hookScripts.begin(), hookScripts.end(), script), hookScripts.end());
        }

        static void RemoveScript(TScript* script)
        {
            for (auto itr = ScriptPointerList.begin(); itr != ScriptPointerList.end();)
            {
                if (itr->second == script)
                    itr = ScriptPointerList.erase(itr);
                else
                    ++itr;
            }

            for (std::vector<TScript*>& hookScripts : EnabledHooks)
                hookScripts.erase(std::remove(hookScripts.begin(), hookScripts.end(), script), hookScripts.end());

            delete script;
        }

        static uint32 _scriptIdCounter;
};

template<class TScript> typename ScriptRegistry<TScript>::ScriptMap ScriptRegistry<TScript>::ScriptPointerList;
template<class TScript> typename ScriptRegistry<TScript>::AfterDatabaseLoadScriptList ScriptRegistry<TScript>::AfterDatabaseLoadScripts;
template<class TScript> typename ScriptRegistry<TScript>::EnabledHooksList ScriptRegistry<TScript>::EnabledHooks;
template<class TScript> uint32 ScriptRegistry<TScript>::_scriptIdCounter = 0;

// The registry of each script family is instantiated once, in ScriptMgr.cpp (explicit instantiation definition); everywhere else
// (a module included) it is an import. Without this a dynamic module would register into its own private copy of the lists.
#define MCM_SCRIPT_FAMILIES(X) \
    X(WorldScript) \
    X(PlayerScript) \
    X(CreatureScript) \
    X(GameObjectScript) \
    X(ItemScript) \
    X(SpellScriptLoader) \
    X(AreaTriggerScript) \
    X(CommandScript) \
    X(ModuleScript) \
    X(AccountScript) \
    X(AllCommandScript) \
    X(AllMapScript) \
    X(WorldMapScript) \
    X(InstanceMapScript) \
    X(TransportScript) \
    X(WeatherScript) \
    X(DynamicObjectScript) \
    X(UnitScript) \
    X(WorldObjectScript) \
    X(AllCreatureScript) \
    X(AllGameObjectScript) \
    X(AllItemScript) \
    X(AllSpellScript) \
    X(DatabaseScript) \
    X(GlobalScript) \
    X(ServerScript) \
    X(MiscScript) \
    X(FormulaScript) \
    X(ConditionScript) \
    X(LootScript) \
    X(GameEventScript) \
    X(AuctionHouseScript) \
    X(BattlegroundScript) \
    X(BattlegroundMapScript) \
    X(AllBattlegroundScript) \
    X(GroupScript) \
    X(GuildScript) \
    X(MailScript) \
    X(MovementHandlerScript) \
    X(OutdoorPvPScript) \
    X(PetScript) \
    X(TicketScript)
#define MCM_FWD_FAMILY(f) class f;
MCM_SCRIPT_FAMILIES(MCM_FWD_FAMILY)
#undef MCM_FWD_FAMILY
#define MCM_EXTERN_FAMILY(f) extern template class MCM_CORE_API ScriptRegistry<f>;
MCM_SCRIPT_FAMILIES(MCM_EXTERN_FAMILY)
#undef MCM_EXTERN_FAMILY


uint32 GetEventIdScriptId(uint32 eventId);
uint32 GetScriptId(char const* name);
char const* GetScriptName(uint32 id);
uint32 GetScriptIdsCount();

#endif
