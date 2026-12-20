/*
* Copyright (C) 2017-2018 LightsHope <https://github.com/lightshope>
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

// MCM tier S: the script command handlers every profile carries (the closure of the module entry points, tools/mcm/closure.py: ids 0 1 3 10 16 17 18 20 34 37 39 44 49 60 61 63 68 69 71 81 90),
// with the helpers they share. Everything else is tier R (Maps/ScriptCommands*.cpp, built only with MCM_ROWS_LAYER).

#include "McmTwDefine.h"
#include "McmScriptCommon.h"
#include <map>
#include <mutex>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>

// The arrival script of a MOVE_TO point movement (SF_MOVETO_ARRIVAL_SCRIPT): one record per creature, kept until the point movement ends
// (the core's pointArrived hook) or another MOVE_TO step of the creature starts. The script then starts with the creature as source.
namespace McmTw
{
    namespace
    {
        struct ArrivalRecord { uint32 pointId; uint32 scriptId; ObjectGuid target; };
        std::mutex g_arrivalLock;
        std::map<uint64, ArrivalRecord> g_arrivals;
    }

    void ClearMoveArrivalScript(Creature* creature)
    {
        std::lock_guard<std::mutex> lock(g_arrivalLock);
        if (!g_arrivals.empty())
            g_arrivals.erase(creature->GetObjectGuid().GetRawValue());
    }

    void SetMoveArrivalScript(Creature* creature, uint32 pointId, uint32 scriptId, ObjectGuid target)
    {
        std::lock_guard<std::mutex> lock(g_arrivalLock);
        g_arrivals[creature->GetObjectGuid().GetRawValue()] = ArrivalRecord{ pointId, scriptId, target };
    }

    void PointArrived(Creature* creature, uint32 pointId)
    {
        ArrivalRecord rec;
        {
            std::lock_guard<std::mutex> lock(g_arrivalLock);
            auto it = g_arrivals.find(creature->GetObjectGuid().GetRawValue());
            if (it == g_arrivals.end() || it->second.pointId != pointId)
                return;
            rec = it->second;
            g_arrivals.erase(it);
        }
        creature->GetMap()->AddMapTimer(0, rec.scriptId, creature->GetObjectGuid(), rec.target);
    }
}

// Where a step puts something, by its eScriptPosition. False when the source or the
// target the type is from is not there. o, when the type sets none, is the centre's facing.
bool McmResolveScriptPosition(uint32 type, TwScriptInfo const& script, WorldObject* source, WorldObject* target,
                                  float& x, float& y, float& z, float& o)
{
    x = script.x;
    y = script.y;
    z = script.z;
    o = script.o;

    bool const ofTarget = type == SCRIPT_POSITION_OFFSET_TARGET || type == SCRIPT_POSITION_DISTANCE_TARGET ||
                          type == SCRIPT_POSITION_POLAR_TARGET || type == SCRIPT_POSITION_NEAR_TARGET || type == SCRIPT_POSITION_RING_FACING_TARGET ||
                          type == SCRIPT_POSITION_CONTACT_POINT || type == SCRIPT_POSITION_POLAR_TARGET_Z;
    WorldObject* centre = ofTarget ? target : source;
    if (type != SCRIPT_POSITION_ABSOLUTE && type != SCRIPT_POSITION_RANDOM_POINT && type != SCRIPT_POSITION_RANDOM_FACING && !centre)
        return false;

    switch (type)
    {
        case SCRIPT_POSITION_ABSOLUTE:
            return true;
        case SCRIPT_POSITION_RANDOM_FACING:
            // the spot as written, the facing frand(0, o) (o <= 0 = 2 pi), e.g. Incindis's eggs
            o = script.o > 0.0f ? frand(0.0f, script.o) : frand(0.0f, 2 * M_PI_F);
            return true;
        case SCRIPT_POSITION_OFFSET_TARGET:
        case SCRIPT_POSITION_OFFSET_SOURCE:
            x += centre->GetPositionX();
            y += centre->GetPositionY();
            z += centre->GetPositionZ();
            if (!o)
                o = centre->GetOrientation();
            return true;
        case SCRIPT_POSITION_RANDOM_POINT:
        {
            if (!source)
                return false;
            float const radius = script.o;
            source->GetRandomPoint(script.x, script.y, script.z, radius, x, y, z);
            o = source->GetOrientation();
            return true;
        }
        case SCRIPT_POSITION_POLAR_SOURCE:
        case SCRIPT_POSITION_POLAR_TARGET:
            centre->GetFirstCollision(script.x, script.o, x, y, z);
            o = centre->GetOrientation();
            return true;
        case SCRIPT_POSITION_DISTANCE_TARGET:
        case SCRIPT_POSITION_DISTANCE_SOURCE:
        {
            // An angle from the centre's facing, as GetFirstCollision reads it.
            float angle = frand(0.0f, 2 * M_PI_F);
            if (type == SCRIPT_POSITION_DISTANCE_TARGET && script.o < 0.0f && source)
                angle = centre->GetAngle(source) - centre->GetOrientation();
            centre->GetFirstCollision(script.x, angle, x, y, z);
            o = centre->GetOrientation();
            return true;
        }
        case SCRIPT_POSITION_CONTACT_POINT:
        {
            // where the source would stand to touch the target, x yards from it (0 = CONTACT_DISTANCE), and the facing from there to the target.
            // Both are needed (the centre is the target).
            if (!source)
                return false;
            centre->GetContactPoint(source, x, y, z, script.x > 0.0f ? script.x : CONTACT_DISTANCE);
            o = std::atan2(centre->GetPositionY() - y, centre->GetPositionX() - x);
            if (o < 0.0f)
                o += 2 * M_PI_F;
            return true;
        }
        case SCRIPT_POSITION_RING_FACING_TARGET:
        {
            // x yards from the target (the centre) at a random angle,
            // z the target's z plus the row's z, no collision and no ground search; the facing looks at the target (the angle turned half a circle, kept in [0, 2 pi)).
            float const angle = frand(0.0f, 2 * M_PI_F);
            x = centre->GetPositionX() + script.x * std::cos(angle);
            y = centre->GetPositionY() + script.x * std::sin(angle);
            z = centre->GetPositionZ() + script.z;
            o = angle >= M_PI_F ? angle - M_PI_F : angle + M_PI_F;
            return true;
        }
        case SCRIPT_POSITION_SOURCE_DATA:
            // the point SET_OBJECT_DATA measure modes 2 / 3 stored on the source (index 0 x, 1 y, 2 z, in hundredths), o as written.
            // Nothing stored (all three 0) fails the step; the centre is the source here (ofTarget is false), checked above.
            x = float(McmTw::GetScriptData(centre, 0)) / 100.0f;
            y = float(McmTw::GetScriptData(centre, 1)) / 100.0f;
            z = float(McmTw::GetScriptData(centre, 2)) / 100.0f;
            return McmTw::GetScriptData(centre, 0) || McmTw::GetScriptData(centre, 1) || McmTw::GetScriptData(centre, 2);
        case SCRIPT_POSITION_HALF_DISC:
        {
            // The radius is TEMP_SUMMON_CREATURE's dataint4 box half-width (hundredths, so 700 = 7 yd); o > 0 keeps x at or below the centre's x, o < 0 at or above it,
            // o = 0 clamps nothing. The summon faces 0.
            if (script.command != SCRIPT_COMMAND_TEMP_SUMMON_CREATURE)
                return false;
            float const radius = float((uint32(script.summonCreature.despawnType) & SUMMON_BOX_FIELD_MASK) >> SUMMON_BOX_SHIFT) / 100.0f;
            if (script.summonCreature.flags & SF_SUMMONCREATURE_GROUND_POINT)
            {
                // A point of the ground navmesh within the radius (strict: a map or tile without mmaps, or a centre off the mesh, gives none, not a random point), on the wanted side of x (clamping x would take it off the ground again, so the draw is repeated, 10 times at most).
                // Not found: the row's own point, which the row chose.
                x = script.x;
                y = script.y;
                z = script.z;
                for (uint32 attempt = 0; attempt < 10; ++attempt)
                {
                    float px = script.x, py = script.y, pz = script.z;
                    if (!source->GetMap()->GetWalkRandomPosition(nullptr, px, py, pz, radius, 0xF))
                        continue;
                    if ((script.o > 0.0f && px > script.x) || (script.o < 0.0f && px < script.x))
                        continue;
                    x = px;
                    y = py;
                    z = pz;
                    break;
                }
                o = 0.0f;
                return true;
            }
            source->GetRandomPoint(script.x, script.y, script.z, radius, x, y, z);
            if (script.o > 0.0f)
                x = std::min(x, script.x);
            else if (script.o < 0.0f)
                x = std::max(x, script.x);
            o = 0.0f;
            return true;
        }
        case SCRIPT_POSITION_RANDOM_IN_LOS_OF:
        {
            // o is the disc radius around the source, x, y, z the spot the point must see. A point out of sight is re-rolled, up to 10 times, then the source's own spot
            // (a bounded loop in a script step, and a spot the source stands on is where it can be seen from). The summon faces 0.
            if (script.command != SCRIPT_COMMAND_TEMP_SUMMON_CREATURE)
                return false;
            Map* pMap = source->GetMap();
            bool found = false;
            for (uint32 attempt = 0; attempt < 10 && !found; ++attempt)
            {
                float px, py, pz;
                source->GetRandomPoint(source->GetPositionX(), source->GetPositionY(), source->GetPositionZ(), script.o, px, py, pz);
                if (pMap && pMap->isInLineOfSight(script.x, script.y, script.z, px, py, pz))
                {
                    x = px; y = py; z = pz;
                    found = true;
                }
            }
            if (!found)
            {
                x = source->GetPositionX();
                y = source->GetPositionY();
                z = source->GetPositionZ();
            }
            o = 0.0f;
            return true;
        }
        case SCRIPT_POSITION_NEAR_TARGET:
        case SCRIPT_POSITION_NEAR_SOURCE:
        {
            // Even over the disc: the distance by the square root of a uniform share.
            float const distance = script.x * sqrt(frand(0.0f, 1.0f));
            centre->GetFirstCollision(distance, frand(0.0f, 2 * M_PI_F), x, y, z);
            o = centre->GetOrientation();
            return true;
        }
        // one fenced block per group for the cases of its position types (docs/script-table-groups.md)
        // ---- group: C'Thun (B3xx) ---- begin
        // the McmResolveScriptPosition cases of the position types 16 go here
        // ---- group: C'Thun (B3xx) ---- end

        // ---- group: AQ20 (B3xx) ---- begin
        // the McmResolveScriptPosition cases of the position types 17 go here
        // ---- group: AQ20 (B3xx) ---- end

        // ---- group: spare1 ---- begin
        case SCRIPT_POSITION_RANDOM_AROUND_SOURCE:
            // x the radius. GetRandomPoint is the source's own draw (the walk point on the navmesh, in water or the air as the source goes); it leaves the
            // source's spot when it finds none. The facing is the row's o.
            source->GetRandomPoint(source->GetPositionX(), source->GetPositionY(), source->GetPositionZ(), script.x, x, y, z);
            return true;
        // ---- group: spare1 ---- end

        // ---- group: spare2 ---- begin
        case SCRIPT_POSITION_BOX:
        {
            // the source's spot plus urand(0, x) and urand(0, y) whole yards on the world axes, the height of the ground there (as UpdateGroundPositionZ finds it,
            // the source's own z where there is none); the facing is the row's o
            x = source->GetPositionX() + float(urand(0, uint32(script.x)));
            y = source->GetPositionY() + float(urand(0, uint32(script.y)));
            z = source->GetPositionZ();
            source->UpdateGroundPositionZ(x, y, z);
            return true;
        }
        // ---- group: spare2 ---- end

        // ---- group: batch 6 ---- begin
        case SCRIPT_POSITION_WALK_RING:
        {
            // x the least and y the greatest distance. Each of up to 20 tries starts from the source's own spot and draws a walkable point within y yards
            // (Map::GetWalkRandomPosition, ground and water; it always excludes steep slopes); the first farther than x (2D, as GetDistance2d reads it) is the spot,
            // else the last try's. When the navmesh gives no point the function falls back to a random 2D point at the radius, z the higher of the source's z
            // and the ground there, not guaranteed walkable; invalid coordinates leave the source's own spot. The facing is drawn.
            for (uint32 attempt = 0; attempt < 20; ++attempt)
            {
                x = source->GetPositionX();
                y = source->GetPositionY();
                z = source->GetPositionZ();
                source->GetMap()->GetWalkRandomPosition(nullptr, x, y, z, script.y, 0xF);
                if (source->GetDistance2d(x, y) > script.x)
                    break;
            }
            o = frand(0.0f, 2 * M_PI_F);
            return true;
        }
        case SCRIPT_POSITION_POLAR_TARGET_Z:
        {
            // x yards from the target at angle o from its facing, the target's z, no collision: the way a script adds
            // x * cos / x * sin of the facing to the target's position
            float const angle = centre->GetOrientation() + script.o;
            x = centre->GetPositionX() + script.x * std::cos(angle);
            y = centre->GetPositionY() + script.x * std::sin(angle);
            z = centre->GetPositionZ();
            o = centre->GetOrientation();
            return true;
        }
        // ---- group: batch 6 ---- end

        // ---- group: area geometry ---- begin
        case SCRIPT_POSITION_POLYGON:
        {
            // o the polygon's id (script_polygon), dataint bits 24-30 the number of samples. Each sample draws x, then y, uniformly in the polygon's
            // bounding box (rand_norm_f); the first inside the polygon (even-odd) is the spot, else the row's x, y after the last one. z starts at
            // the row's z and goes to the ground there as the source sees it (UpdateGroundPositionZ); the facing is drawn in [0, 2 pi).
            McmTwScripts::ScriptPolygon const* polygon = sMcmTw.GetScriptPolygon(uint32(script.o));
            if (!polygon)
                return false;
            uint32 const samples = (uint32(script.summonCreature.flags) & SUMMON_POLYGON_SAMPLES_MASK) >> SUMMON_POLYGON_SAMPLES_SHIFT;
            x = script.x;
            y = script.y;
            for (uint32 i = 0; i < samples; ++i)
            {
                float const candidateX = polygon->minX + rand_norm_f() * (polygon->maxX - polygon->minX);
                float const candidateY = polygon->minY + rand_norm_f() * (polygon->maxY - polygon->minY);
                if (!McmTwScripts::IsInsideScriptPolygon(*polygon, candidateX, candidateY))
                    continue;
                x = candidateX;
                y = candidateY;
                break;
            }
            z = script.z;
            source->UpdateGroundPositionZ(x, y, z);
            o = frand(0.0f, 2 * M_PI_F);
            return true;
        }
        // ---- group: area geometry ---- end
        default:
            return false;
    }
}

uint32 McmChooseScriptIdToStart(TwScriptInfo const& script)
{
    // SF_GENERAL_UNIFORM_PICK, one of the non-zero ids with the same chance (the loader checked that there is one and that the chances are 0)
    if (script.raw.data[4] & SF_GENERAL_UNIFORM_PICK)
    {
        uint32 ids[4];
        uint32 count = 0;
        for (int i = 0; i < 4; i++)
        {
            if (script.startScript.scriptId[i])
                ids[count++] = script.startScript.scriptId[i];
        }
        return count ? ids[urand(0, count - 1)] : 0;
    }

    uint32 const roll = urand(1, 100);
    uint32 sum = 0;
    uint32 chosenId = 0;

    for (int i = 0; i < 4; i++)
    {
        uint32 const currentId = script.startScript.scriptId[i];

        if (!currentId)
            continue;

        uint32 const currentChance = script.startScript.chance[i];

        if ((roll > sum) && (roll <= (sum + currentChance)))
        {
            chosenId = currentId;
            break;
        }

        sum += currentChance;
    }

    return chosenId;
}

// SCRIPT_COMMAND_TALK (0)
bool Map::ScriptCommand_Talk(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    WorldObject* pSource = source;

    Unit* unitTarget = ToUnit(target);
    int32 textId = script.talk.textId[0];

    // May have text for random
    if (script.talk.textId[1])
    {
        int i = 2;
        for (; i < MAX_TEXT_ID; ++i)
        {
            if (!script.talk.textId[i])
                break;
        }

        // Use one random
        textId = script.talk.textId[rand() % i];
    }

    // say it map-wide as a creature entry, whether or not that creature is loaded
    if (script.talk.simulateEntry)
    {
        // DoOrSimulateScriptTextForMap returns nothing: a text it would not find is looked up here, so ABORT_ON_FAILURE sees it
        if (textId >= 0 ? !sObjectMgr.GetBroadcastTextLocale(textId) : !sObjectMgr.GetMangosStringLocale(textId))
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_TALK (script id %u) simulated as entry %u has no text %i, skipping.", script.id, script.talk.simulateEntry, textId);
            return ShouldAbortScript(script);
        }

        Creature* pSpeaker = source ? source->ToCreature() : nullptr;   // the source itself, if it is that entry
        if (pSpeaker && pSpeaker->GetEntry() != script.talk.simulateEntry)
            pSpeaker = nullptr;
        DoOrSimulateScriptTextForMap(textId, script.talk.simulateEntry, this, pSpeaker, unitTarget);
        return false;
    }

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_TALK (script id %u) call for a nullptr or non-worldobject source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    // chat type 9 is a system message to the target alone (`ChatHandler(player).SendSysMessage(text)`): no speaker and no sound, the text in the player's locale
    // as MonsterWhisper resolves it. The target must be a Player, else the step fails. DoScriptText is not called, so the text's own emote and sound do not play.
    // chat type 11 is the same text as a client notification (`GetSession()->SendNotification`)
    if (script.talk.chatType == CHAT_TYPE_SYSTEM_TO_TARGET || script.talk.chatType == CHAT_TYPE_NOTIFICATION_TO_TARGET)
    {
        Player* pPlayer = ToPlayer(target);
        if (!pPlayer || !pPlayer->GetSession())
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_TALK (script id %u) CHAT_TYPE_SYSTEM_TO_TARGET or CHAT_TYPE_NOTIFICATION_TO_TARGET call for a nullptr or non-player target (TypeId: %u), skipping.", script.id, target ? uint32(target->GetTypeId()) : 0u);
            return ShouldAbortScript(script);
        }

        // A negative id is a script_texts entry, as DoScriptText resolves it; a positive one a broadcast text
        int const locale = pPlayer->GetSession()->GetSessionDbLocaleIndex();
        char const* text = textId > 0 ? sObjectMgr.GetBroadcastText(uint32(textId), locale, pSource->GetGender()) : sObjectMgr.GetMangosString(textId, locale);
        if (!text || !*text)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_TALK (script id %u) CHAT_TYPE_SYSTEM_TO_TARGET or CHAT_TYPE_NOTIFICATION_TO_TARGET has no text for text id %i, skipping.", script.id, textId);
            return ShouldAbortScript(script);
        }

        if (script.talk.chatType == CHAT_TYPE_NOTIFICATION_TO_TARGET)
            pPlayer->GetSession()->SendNotification("%s", text);
        else
            ChatHandler(pPlayer).SendSysMessage(text);
        return false;
    }

    DoScriptText(textId, pSource, unitTarget, script.talk.chatType > 0 ? script.talk.chatType : -1);

    return false;
}

// SCRIPT_COMMAND_EMOTE (1)
bool Map::ScriptCommand_Emote(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_EMOTE (script id %u) call for a nullptr or non-worldobject source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    uint32 emoteCount = 1;
    for (; emoteCount < MAX_EMOTE_ID && script.emote.emoteId[emoteCount]; ++emoteCount);
    uint32 const emoteId = script.emote.emoteId[urand(0, emoteCount - 1)];

    // This is a targeted emote.
    if (script.emote.isTargeted)
    {
        Creature* pCreatureSource = pSource->ToCreature();
        if (!pCreatureSource)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_EMOTE (script id %u) call for targeted emote with non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
            return ShouldAbortScript(script);
        }

        Unit* pTarget = ToUnit(target);
        if (!pTarget)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_EMOTE (script id %u) call for targeted emote with non-unit target (TypeId: %u), skipping.", script.id, target ? target->GetTypeId() : 0);
            return ShouldAbortScript(script);
        }

        // Abort if target is in combat, or already doing a targeted emote.
        if (pCreatureSource->IsInCombat() || pCreatureSource->HasCreatureState(CSTATE_TARGETED_EMOTE))
            return ShouldAbortScript(script);

        pCreatureSource->PauseOutOfCombatMovement(8 * IN_MILLISECONDS);
        pCreatureSource->AddCreatureState(CSTATE_TARGETED_EMOTE);

        TargetedEmoteEvent* pEmoteEvent = new TargetedEmoteEvent(*pCreatureSource, pTarget->GetObjectGuid(), emoteId);
        pCreatureSource->m_Events.AddEvent(pEmoteEvent, pCreatureSource->m_Events.CalculateTime(2000));
        TargetedEmoteCleanupEvent* pCleanupEvent = new TargetedEmoteCleanupEvent(*pCreatureSource, pCreatureSource->GetOrientation());
        pCreatureSource->m_Events.AddEvent(pCleanupEvent, pCreatureSource->m_Events.CalculateTime(6000));
    }
    else
        pSource->HandleEmote(emoteId);

    return false;
}

// SCRIPT_COMMAND_MOVE_TO (3)
bool Map::ScriptCommand_MoveTo(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_MOVE_TO (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (!pSource->IsAlive())
        return ShouldAbortScript(script);

    float x = script.x;
    float y = script.y;
    float z = script.z;

    switch (script.moveTo.coordinatesType)
    {
        case SO_MOVETO_COORDINATES_RELATIVE_TO_TARGET:
        {
            if (WorldObject* pTarget = target)
            {
                // Coordinates are added to those of the target.
                x += pTarget->GetPositionX();
                y += pTarget->GetPositionY();
                z += pTarget->GetPositionZ();
            }
            else
            {
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_MOVE_TO (script id %u) call with datalong = %u for a nullptr or non-worldobject target, skipping.", script.id, script.moveTo.coordinatesType);
                return ShouldAbortScript(script);
            }
            break;
        }
        case SO_MOVETO_COORDINATES_DISTANCE_FROM_TARGET:
        {
            if (WorldObject* pTarget = target)
            {
                // X is distance from the target.
                float distance = x;
                float angle = script.o < 0.0f ? pTarget->GetAngle(pSource) : frand(0, 2 * M_PI_F);
                pTarget->GetNearPoint(pSource, x, y, z, 0, distance, angle);
            }
            else
            {
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_MOVE_TO (script id %u) call with datalong = %u for a nullptr or non-worldobject target, skipping.", script.id, script.moveTo.coordinatesType);
                return ShouldAbortScript(script);
            }
            break;
        }
        case SO_MOVETO_COORDINATES_RANDOM_POINT:
        {
            pSource->GetRandomPoint(x, y, z, script.o, x, y, z);
            break;
        }
        default:
        {
            // the positions past MOVE_TO's own four.
            float facing;
            if (!McmResolveScriptPosition(script.moveTo.coordinatesType, script, source, target, x, y, z, facing))
            {
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_MOVE_TO (script id %u) call with datalong = %u and no unit to be from, skipping.", script.id, script.moveTo.coordinatesType);
                return ShouldAbortScript(script);
            }
            break;
        }
    }

    // Only move if we can move.
    if (pSource->HasUnitState(UNIT_STATE_NOT_MOVE) && !(script.moveTo.flags & SF_MOVETO_FORCED))
        return ShouldAbortScript(script);

    float speed;
    if (script.moveTo.flags & SF_MOVETO_SPEED)
        speed = script.moveTo.travelTime / 100.0f;          // datalong2 is the speed in hundredths of a yard per second
    else
        speed = script.moveTo.travelTime != 0 ? pSource->GetDistance(x, y, z) / ((float)script.moveTo.travelTime * 0.001f) : 0.0f;
    float orientation = script.o > 0.0f ? script.o : -10.0f;

    // o is distance in this case -- or an angle, or unread, for the positions past the offsets
    if (script.moveTo.coordinatesType == SO_MOVETO_COORDINATES_RANDOM_POINT ||
        script.moveTo.coordinatesType > SCRIPT_POSITION_OFFSET_SOURCE)
        orientation = -10.0f;

    // any move of this step drops the arrival script an earlier one left
    McmTw::ClearMoveArrivalScript(pSource);

    // the time the move takes, from where the creature is now: a script on a time is asked before the move starts
    uint32 travelMs = 0;
    bool travelComputed = false;
    if (script.moveTo.flags & SF_MOVETO_TRAVEL_SCRIPT)
    {
        float moveSpeed = speed;
        if (moveSpeed <= 0.0f)
        {
            // the creature's own speed for the walk or run mode this move will have
            bool walk = pSource->m_movementInfo.HasMovementFlag(MOVEFLAG_WALK_MODE);
            if (script.moveTo.movementOptions & MOVE_WALK_MODE)
                walk = true;
            if (script.moveTo.movementOptions & MOVE_RUN_MODE)
                walk = false;
            moveSpeed = pSource->GetSpeed(walk ? MOVE_WALK : MOVE_RUN);
        }
        moveSpeed *= script.moveTo.travelScale / 100.0f;
        float const dx = x - pSource->GetPositionX();
        float const dy = y - pSource->GetPositionY();
        float const dz = (script.moveTo.flags & SF_MOVETO_GROUND_DISTANCE) ? 0.0f : z - pSource->GetPositionZ();
        float const dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        // a creature that cannot move at all (speed 0) never arrives: the script is not started, as nothing says when
        if (moveSpeed > 0.0f)
        {
            // an hour at the most, so the float is always a valid time
            float const ms = std::min(dist / moveSpeed * 1000.0f, 3600000.0f);
            travelMs = uint32(ms);
            travelComputed = true;                          // a time of 0 (already there) is a time: the script starts at the next update
        }
    }

    if (script.moveTo.flags & SF_MOVETO_POINT_MOVEGEN)
    {
        pSource->GetMotionMaster()->MovePoint(script.moveTo.pointId, x, y, z, script.moveTo.movementOptions, speed, orientation);
        // set after the move is started: a point movement this one stacks on is interrupted, not ended, and the record is the new walk's own
        if (script.moveTo.flags & SF_MOVETO_ARRIVAL_SCRIPT)
            McmTw::SetMoveArrivalScript(pSource, script.moveTo.pointId, uint32(script.moveTo.scriptId), target ? target->GetObjectGuid() : ObjectGuid());
    }
    else
        pSource->MonsterMoveWithSpeed(x, y, z, orientation, speed, script.moveTo.movementOptions);

    if ((script.moveTo.flags & SF_MOVETO_TRAVEL_SCRIPT) && travelComputed)
        AddMapTimer(travelMs, uint32(script.moveTo.scriptId), pSource->GetObjectGuid(), target ? target->GetObjectGuid() : ObjectGuid());

    return false;
}

// The AI setter of a summon: it replaces AIM_Initialize, so the ones that set an AI of their own call it when the normal AI is wanted.
// A CreatureAiSetter is a plain function pointer, so each variant is an instance of SummonAiInit.
template <bool NullAi, bool NoNpcFlags, bool Invisible>
static void SummonAiInit(Creature* pCreature)
{
    if (NoNpcFlags)
        pCreature->SetUInt32Value(UNIT_NPC_FLAGS, 0);
    if (NullAi)
    {
        pCreature->GetMotionMaster()->Initialize();
        pCreature->SetAI(new NullCreatureAI(pCreature));
    }
    else
        pCreature->AIM_Initialize();
    if (Invisible)
        pCreature->SetVisibility(VISIBILITY_OFF);
}

static CreatureAiSetter SummonAiSetter(int32 flags)
{
    bool const nullAi = (flags & SF_SUMMONCREATURE_NULL_AI) != 0;
    bool const noNpcFlags = (flags & SF_SUMMONCREATURE_NO_NPC_FLAGS) != 0;
    bool const invisible = (flags & SF_SUMMONCREATURE_INVISIBLE) != 0;

    if (nullAi)
    {
        if (noNpcFlags)
            return invisible ? SummonAiInit<true, true, true> : SummonAiInit<true, true, false>;
        return invisible ? SummonAiInit<true, false, true> : SummonAiInit<true, false, false>;
    }
    if (noNpcFlags)
        return invisible ? SummonAiInit<false, true, true> : SummonAiInit<false, true, false>;
    if (invisible)
        return SummonAiInit<false, false, true>;
    return nullptr;
}

// SCRIPT_COMMAND_TEMP_SUMMON_CREATURE (10)
bool Map::ScriptCommand_SummonCreature(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    if (!script.summonCreature.creatureEntry)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_TEMP_SUMMON_CREATURE (script id %u) call for a nullptr creature, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    WorldObject* pSummoner = source;

    if (!pSummoner)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_TEMP_SUMMON_CREATURE (script id %u) call for a nullptr or non-worldobject source (TypeId: %u, skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    // where, by the position type in bits 16-23 of dataint.
    float x, y, z, o;
    uint32 const positionType = (uint32(script.summonCreature.flags) & SUMMON_POSITION_MASK) >> SUMMON_POSITION_SHIFT;
    if (!McmResolveScriptPosition(positionType, script, pSummoner, target, x, y, z, o))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_TEMP_SUMMON_CREATURE (script id %u): position type %u has no unit to be from, skipping.", script.id, positionType);
        return ShouldAbortScript(script);
    }

    // a box around the spot, half-width in hundredths of a yard in dataint4 beside the despawn type
    // the half disc (position type 10) reads the same field as its radius, so the box is not applied on top of it
    uint32 const boxHalfWidth = (uint32(script.summonCreature.despawnType) & SUMMON_BOX_FIELD_MASK) >> SUMMON_BOX_SHIFT;
    if (boxHalfWidth && positionType != SCRIPT_POSITION_HALF_DISC)
    {
        float const w = float(boxHalfWidth) / 100.0f;
        x += frand(-w, w);
        y += frand(-w, w);
    }

    if (script.summonCreature.flags & (SF_SUMMONCREATURE_UNIQUE | SF_SUMMONCREATURE_UNIQUE_TEMP))
    {
        float dist = script.summonCreature.uniqueDistance ? script.summonCreature.uniqueDistance : (pSummoner->GetDistance(x, y, z) + 50.0f) * 2;
        std::list<Creature*> foundCreatures;

        GetCreatureListWithEntryInGrid(foundCreatures, pSummoner, script.summonCreature.creatureEntry, dist);

        if (!foundCreatures.empty())
        {
            uint32 exAmount = 0;
            uint32 reqAmount = script.summonCreature.uniqueLimit ? script.summonCreature.uniqueLimit : 1;

            // the box shares the field, so the despawn type is masked here as in the summon below
            bool const countDead = IsRespawnableTempSummonType(TempSummonType(script.summonCreature.despawnType & SUMMON_DESPAWN_TYPE_MASK));

            if (script.summonCreature.flags & SF_SUMMONCREATURE_UNIQUE)
                exAmount = countDead ? foundCreatures.size() : count_if(foundCreatures.begin(), foundCreatures.end(), [](Creature* c) { return c->IsAlive(); });
            else
                exAmount = count_if(foundCreatures.begin(), foundCreatures.end(), [countDead](Creature* c) { return c->IsTemporarySummon() && (countDead || c->IsAlive()); });

            if (exAmount >= reqAmount)
                return ShouldAbortScript(script);
        }
    }

    Creature* pCreature = pSummoner->SummonCreature(script.summonCreature.creatureEntry, x, y, z, o,
        TempSummonType(script.summonCreature.despawnType & SUMMON_DESPAWN_TYPE_MASK), script.summonCreature.despawnDelay, script.summonCreature.flags & SF_SUMMONCREATURE_ACTIVE,
        ((uint32(script.summonCreature.despawnType) & SUMMON_PACIFY_FIELD_MASK) >> SUMMON_PACIFY_SHIFT) * SUMMON_PACIFY_UNIT_MS,
        SummonAiSetter(script.summonCreature.flags));

    if (!pCreature)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_TEMP_SUMMON (script id %u) failed for creature (entry: %u).", script.id, script.summonCreature.creatureEntry);
        return ShouldAbortScript(script);
    }

    if (script.summonCreature.flags & SF_SUMMONCREATURE_SET_RUN)
        pCreature->SetWalk(false);

    // SetNoXP on this summon only; the entry's other spawns still give XP
    if (script.summonCreature.flags & SF_SUMMONCREATURE_NO_XP)
        pCreature->SetNoXP();

    if (script.summonCreature.attackTarget >= 0)
    {
        // with SF_SUMMONCREATURE_ATTACK_TARGET_PARAMS the pick reads the step's own target params and condition, as the step's target does
        bool const withParams = (script.summonCreature.flags & SF_SUMMONCREATURE_ATTACK_TARGET_PARAMS) != 0;
        if (Unit* pAttackTarget = ToUnit(withParams
            ? GetTargetByType(pSummoner, ToUnit(target), this, script.summonCreature.attackTarget, script.target_param1, script.target_param2, 0u)
            : GetTargetByType(pSummoner, ToUnit(target), this, script.summonCreature.attackTarget)))
        {
            if (pCreature->AI())
                pCreature->AI()->AttackStart(pAttackTarget);
        }
    }

    if (script.summonCreature.scriptId)
    {
        // The summon's script starts inside this step, so the steps with no delay run now, before the steps that follow this one in the
        // summoner's script (the C++ says the summon's lines from JustSummoned, which the summon call runs). Queued, they would run
        // after every step of the summoner's script that is due in the same pass.
        ObjectGuid const summonGuid = pCreature->GetObjectGuid();
        ObjectGuid const targetGuid = target ? target->GetObjectGuid() : ObjectGuid();
        ScriptsStart(sGenericScripts, script.summonCreature.scriptId, summonGuid, targetGuid);
        ScriptsProcessNow(script.summonCreature.scriptId, summonGuid, targetGuid);
    }

    return false;
}

// SCRIPT_COMMAND_PLAY_SOUND (16)
bool Map::ScriptCommand_PlaySound(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    WorldObject* pSource = source;

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_PLAY_SOUND (script id %u) call for a nullptr or non-worldobject source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    Player* pTarget = nullptr;

    if ((script.playSound.flags & SF_PLAYSOUND_ONLY_TO_TARGET) && !(pTarget = ToPlayer(target)))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_PLAY_SOUND (script id %u) in targeted mode call for a nullptr or non-player target (TypeId: %u), skipping.", script.id, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (script.playSound.flags & SF_PLAYSOUND_MUSIC)
        pSource->PlayDirectMusic(script.playSound.soundId, pTarget);
    else if (script.playSound.flags & SF_PLAYSOUND_DISTANCE_DEPENDENT)
        pSource->PlayDistanceSound(script.playSound.soundId, pTarget);
    else if (script.playSound.flags & SF_PLAYSOUND_TO_ALL_IN_ZONE)
        PlayDirectSoundToMap(script.playSound.soundId, IsContinent() ? pSource->GetZoneId() : 0);
    else
        pSource->PlayDirectSound(script.playSound.soundId, pTarget);

    return false;
}

// SCRIPT_COMMAND_CREATE_ITEM (17)
bool Map::ScriptCommand_CreateItem(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Player* pReceiver;

    if (!((pReceiver = ToPlayer(target)) || (pReceiver = ToPlayer(source))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_CREATE_ITEM (script id %u) call for a nullptr or non-player object (TypeIdSource: %u)(TypeIdTarget: %u), skipping.", script.id, source ? source->GetTypeId() : 0, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    // the modes of datalong3 (CREATE_ITEM_*), datalong4 (an item to consume) and dataint (a failure text).
    // A row that sets none of them stores silently into the backpack.
    uint32 const flags = script.createItem.flags;
    uint32 const consumeItemId = script.createItem.consumeItemId;
    if (!flags && !consumeItemId)
    {
        if (Item* pItem = pReceiver->StoreNewItemInInventorySlot(script.createItem.itemId, script.createItem.amount))
            pReceiver->SendNewItem(pItem, script.createItem.amount, true, false);

        return false;
    }

    uint32 itemId = script.createItem.itemId;
    if (flags & CREATE_ITEM_FROM_REFERENCE)
    {
        itemId = RollReferenceLootItem(itemId);
        if (!itemId)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_CREATE_ITEM (script id %u): reference_loot_template %u rolled no item, skipping.", script.id, script.createItem.itemId);
            return true;
        }
    }

    // the item to consume, found before anything is created: the one the item script was started by, else any of the entry.
    // an on-use spell with negative charges (-1) has Spell::TakeCastItem take one item itself, possibly before this
    // map pass (guid gone) or after it (cast time) -- the script then consumes nothing, or a second item would go. Only when
    // the run was started by a use of that entry: a gossip or quest row consuming the same entry still takes one.
    Item* consumeItem = nullptr;
    bool castTakesItem = false;
    if (consumeItemId && !McmTw::Unsup_GetItemScriptItem(pReceiver, consumeItemId).IsEmpty())
    {
        if (ItemPrototype const* consumeProto = sObjectMgr.GetItemPrototype(consumeItemId))
        {
            for (auto const& spellData : consumeProto->Spells)
            {
                if (spellData.SpellId && spellData.SpellCharges < 0 &&
                    (spellData.SpellTrigger == ITEM_SPELLTRIGGER_ON_USE || spellData.SpellTrigger == ITEM_SPELLTRIGGER_ON_NO_DELAY_USE))
                    castTakesItem = true;
            }
        }
    }
    if (consumeItemId && !castTakesItem)
    {
        ObjectGuid const usedGuid = McmTw::Unsup_GetItemScriptItem(pReceiver, consumeItemId);
        if (!usedGuid.IsEmpty())
        {
            Item* used = McmTw::Unsup_FindLedgerItem(pReceiver, usedGuid.GetCounter());
            if (used && used->GetEntry() == consumeItemId)
                consumeItem = used;
        }
        if (!consumeItem && !pReceiver->HasItemCount(consumeItemId, 1, false))
            return true;                                    // nothing to consume: nothing is created
    }

    Item* pItem = nullptr;
    if (flags & CREATE_ITEM_SILENT)
    {
        // any bag, no message of any kind: what a module does with CanStoreNewItem(NULL_BAG, NULL_SLOT, ...) and StoreNewItem
        ItemPosCountVec dest;
        if (pReceiver->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, script.createItem.amount) == EQUIP_ERR_OK)
            pItem = pReceiver->StoreNewItem(dest, itemId, true, Item::GenerateItemRandomPropertyId(itemId));
    }
    else if (flags & CREATE_ITEM_ADD_ITEM)
        pItem = pReceiver->AddItem(itemId, script.createItem.amount);
    else if ((pItem = pReceiver->StoreNewItemInInventorySlot(itemId, script.createItem.amount)))
        pReceiver->SendNewItem(pItem, script.createItem.amount, true, false);

    if (!pItem)
    {
        // the silent store has no message and no abort: a full bag skips the item and the script goes on (nothing is consumed)
        if (flags & CREATE_ITEM_SILENT)
            return false;

        if (script.createItem.failText)
        {
            if (BroadcastText const* text = sObjectMgr.GetBroadcastTextLocale(script.createItem.failText))
                ChatHandler(pReceiver).SendSysMessage(text->GetText(pReceiver->GetSession()->GetSessionDbLocaleIndex(), pReceiver->GetGender(), false).c_str());
        }
        return true;                                        // the consumed item stays where it is (a failed CREATE_ITEM aborts the script)
    }

    if (consumeItemId && !castTakesItem)
    {
        // exactly one of the stack (DestroyItem would take the whole stack)
        if (consumeItem)
        {
            uint32 one = 1;
            pReceiver->DestroyItemCount(consumeItem, one, true);
        }
        else
            pReceiver->DestroyItemCount(consumeItemId, 1, true);
    }
    if (consumeItemId)
        McmTw::Unsup_ClearItemScriptItem(pReceiver, consumeItemId);  // the use is spent; a later row of another table sees none

    // AddItem may merge the reward into an existing stack; the record then holds that stack's guid
    if (flags & CREATE_ITEM_LEDGER)
        McmTw::Unsup_RecordLootLedger(pReceiver, pItem);

    return false;
}

namespace McmTw {
// The creature goes without a respawn: a summon or pet is unsummoned, any other is combat-stopped and removed from the map, after the delay.
struct DespawnWithoutRespawnEvent : public BasicEvent
{
    explicit DespawnWithoutRespawnEvent(Creature& owner) : m_owner(owner) {}
    bool Execute(uint64, uint32) override { DespawnNow(m_owner); return true; }
    static void DespawnNow(Creature& c)
    {
        if (c.IsTemporarySummon() || c.IsPet())
            c.DespawnOrUnsummon(0);
        else
        {
            c.CombatStop();
            c.AddObjectToRemoveList();
        }
    }
    Creature& m_owner;
};
static void DespawnWithoutRespawn(Creature* c, uint32 ms)
{
    if (ms && !(c->IsTemporarySummon() || c->IsPet()))
        c->m_Events.AddEvent(new DespawnWithoutRespawnEvent(*c), c->m_Events.CalculateTime(ms));
    else if (ms)
        c->DespawnOrUnsummon(ms);
    else
        DespawnWithoutRespawnEvent::DespawnNow(*c);
}
}

// SCRIPT_COMMAND_DESPAWN_CREATURE (18)
bool Map::ScriptCommand_DespawnCreature(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_DESPAWN_CREATURE (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    // Fix possible crash due to double aura deletion when creature is despawned on death.
    uint32 const despawnDelay = !pSource->IsAlive() && (script.despawn.despawnDelay == 0) ? 1 : script.despawn.despawnDelay;

    if (script.despawn.flags & DESPAWN_NO_RESPAWN)
        McmTw::DespawnWithoutRespawn(pSource, despawnDelay);
    else
        pSource->DespawnOrUnsummon(despawnDelay, script.despawn.respawnDelay);

    return false;
}

// SCRIPT_COMMAND_MOVEMENT (20)
bool Map::ScriptCommand_SetMovementType(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource;
    Unit* pTarget;

    if (pSource = ToCreature(source))
        pTarget = ToUnit(target);
    else if (pSource = ToCreature(target))
        pTarget = ToUnit(source);
    else
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_MOVEMENT (script id %u) call for a nullptr or non-creature source and target (TypeIdSource: %u)(TypeIdTarget: %u), skipping", script.id, source ? source->GetTypeId() : 0, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (!pSource->IsAlive())
        return ShouldAbortScript(script);

    switch (script.movement.movementType)
    {
        case IDLE_MOTION_TYPE:
            if (pSource->IsMoving())
                pSource->StopMoving();
            if (script.movement.clear)
                pSource->GetMotionMaster()->Clear(false, true);
            pSource->GetMotionMaster()->MoveIdle();
            break;
        case RANDOM_MOTION_TYPE:
            if (script.movement.clear)
                pSource->GetMotionMaster()->Clear(false, true);
            pSource->GetMotionMaster()->MoveRandom(script.movement.boolParam, script.x);
            break;
        case WAYPOINT_MOTION_TYPE:
            if (script.movement.clear)
                pSource->GetMotionMaster()->Clear(false, true);
            pSource->GetMotionMaster()->MoveWaypoint(script.movement.intParam, 0, 0, 0, 0, script.movement.boolParam);
            break;
        case CONFUSED_MOTION_TYPE:
            pSource->GetMotionMaster()->MoveConfused();
            break;
        case CHASE_MOTION_TYPE:
            if (script.movement.boolParam) // chase victim
            {
                if (Unit* pVictim = pSource->GetVictim())
                    pSource->GetMotionMaster()->MoveChase(pVictim, script.x, script.o);
                break;
            }
            else if (pTarget)
                pSource->GetMotionMaster()->MoveChase(pTarget, script.x, script.o);
            break;
        case HOME_MOTION_TYPE:
            pSource->GetMotionMaster()->MoveTargetedHome();
            break;
        case FLEEING_MOTION_TYPE:
            if (script.movement.boolParam) // flee from victim
            {
                if (Unit* pVictim = pSource->GetVictim())
                    pSource->GetMotionMaster()->MoveFleeing(pVictim, script.movement.intParam);
                break;
            }
            else if (pTarget)
                pSource->GetMotionMaster()->MoveFleeing(pTarget, script.movement.intParam);
            break;
        case DISTRACT_MOTION_TYPE:
            pSource->GetMotionMaster()->MoveDistract(script.movement.intParam);
            break;
        case FOLLOW_MOTION_TYPE:
            // datalong3 1: the distance is a random float in [0, x), drawn once here
            if (pTarget)
                pSource->GetMotionMaster()->MoveFollow(pTarget, script.movement.intParam ? rand_norm_f() * script.x : script.x, script.o);
            break;
        case CHARGE_MOTION_TYPE:
            if (pTarget)
                pSource->GetMotionMaster()->MoveCharge(pTarget, script.movement.intParam, script.movement.boolParam);
            break;
        case DISTANCING_MOTION_TYPE:
            if (pTarget && (!script.movement.intParam || (script.movement.intParam <= pSource->GetPowerPercent(POWER_MANA))))
                pSource->MoveAwayFromTarget(pTarget, script.x);
            break;
        default:
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_MOVEMENT (script id %u) call for an invalid motion type (MotionType: %u), skipping.", script.id, script.movement.movementType);
            return ShouldAbortScript(script);
    }

    return false;
}

// SCRIPT_COMMAND_SET_HOME_POSITION (34)
bool Map::ScriptCommand_SetHomePosition(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource;

    if (!((pSource = ToCreature(source)) || (pSource = ToCreature(target))))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_HOME_POSITION (script id %u) call for a nullptr or non-creature source and target (TypeIdSource: %u)(TypeIdTarget: %u), skipping.", script.id, source ? source->GetTypeId() : 0, target ? target->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    switch (script.setHome.mode)
    {
        case SO_SETHOME_PROVIDED_POSITION:
        {
            pSource->SetHomePosition(script.x, script.y, script.z, script.o);
            break;
        }
        case SO_SETHOME_CURRENT_POSITION:
        {
            pSource->SaveHomePosition();
            break;
        }
        case SO_SETHOME_DEFAULT_POSITION:
        {
            pSource->ResetHomePosition();
            break;
        }
        case SO_SETHOME_TARGET_CONTACT:
        {
            // where the creature would stand to touch the target, facing it; the creature is the source (a target that is the creature itself is no point to be next to)
            if (pSource != source || !target || target == pSource)
            {
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_HOME_POSITION (script id %u) with datalong = 3 needs a Creature source and another object as target, skipping.", script.id);
                return ShouldAbortScript(script);
            }
            float hx, hy, hz;
            target->GetContactPoint(pSource, hx, hy, hz, script.x > 0.0f ? script.x : 1.0f);
            float ho = std::atan2(target->GetPositionY() - hy, target->GetPositionX() - hx);
            if (ho < 0.0f)
                ho += 2 * M_PI_F;
            pSource->SetHomePosition(hx, hy, hz, ho);
            break;
        }
    }

    return false;
}

// SCRIPT_COMMAND_SET_INST_DATA (37)
bool Map::ScriptCommand_SetData(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    InstanceData* pInst = GetInstanceData();
    
    if (!pInst)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_INST_DATA (script id %u) call for map without an instance script, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    uint32 uiData = script.setData.data;
    switch (script.setData.type)
    {
        case SO_INSTDATA_INCREMENT:
        {
            uiData+= pInst->GetData(script.setData.field);
            break;
        }
        case SO_INSTDATA_DECREMENT:
        {
            uint32 uiOldData = pInst->GetData(script.setData.field);
            uiData = (uiData < uiOldData) ? (uiOldData - uiData) : 0;
            break;
        }
    }

    pInst->SetData(script.setData.field, uiData);
    return false;
}

// SCRIPT_COMMAND_START_SCRIPT (39)
bool Map::ScriptCommand_StartScript(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    uint32 const scriptId = McmChooseScriptIdToStart(script);

    if (scriptId)
        ScriptsStart(sGenericScripts, scriptId, source ? source->GetObjectGuid() : ObjectGuid(), target ? target->GetObjectGuid() : ObjectGuid());
    else
        return ShouldAbortScript(script);

    return false;
}

// SCRIPT_COMMAND_SET_PHASE (44)
bool Map::ScriptCommand_SetPhase(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_PHASE (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    auto* pAI = dynamic_cast<CreatureEventAI*>(pSource->AI());

    if (!pAI)
        return ShouldAbortScript(script);

    uint32 uiPhase = script.setPhase.phase;

    switch (script.setPhase.mode)
    {
        case SO_SETPHASE_INCREMENT:
        {
            uiPhase+= pAI->m_Phase;
            break;
        }
        case SO_SETPHASE_DECREMENT:
        {
            uint32 uiOldPhase = pAI->m_Phase;
            uiPhase = (uiPhase < uiOldPhase) ? (uiOldPhase - uiPhase) : 0;
            break;
        }
    }

    if (uiPhase >= MAX_PHASE)
    {
        sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "SCRIPT_COMMAND_SET_PHASE (script id %u) attempt to increment Phase above %u. Phase mask cannot be used with phases past %u. CreatureEntry = %d", script.id, MAX_PHASE - 1, MAX_PHASE - 1, pSource->GetEntry());
        return ShouldAbortScript(script);
    }

    McmTw::SetPhase(pAI, uiPhase, "cmd44");                        // was pAI->m_Phase = uiPhase

    return false;
}

// SCRIPT_COMMAND_ZONE_COMBAT_PULSE (49)
bool Map::ScriptCommand_ZoneCombatPulse(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_ZONE_COMBAT_PULSE (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (!pSource->IsAlive())
        return ShouldAbortScript(script);

    // datalong3 bit 0x1 first calls AttackStart on every alive, non-GM, non-friendly player within
    // datalong2 yards (0 = the whole map), in Map::GetPlayers() order, as a boss's liberation did; bit 0x2 skips the pulse.
    if (script.combatPulse.flags & 0x1)
    {
        if (CreatureAI* pAI = pSource->AI())
        {
            float const radius = float(script.combatPulse.attackRadius);
            for (auto const& ref : GetPlayers())
            {
                Player* pPlayer = ref.getSource();
                if (!pPlayer || !pPlayer->IsAlive() || pPlayer->IsGameMaster() || pSource->IsFriendlyTo(pPlayer))
                    continue;
                // both bounding radii count
                if (radius > 0.0f && !pSource->IsWithinDist(pPlayer, radius))
                    continue;
                pAI->AttackStart(pPlayer);
            }
        }
    }

    if (script.combatPulse.flags & 0x2)
        return false;

    pSource->SetInCombatWithZone(script.combatPulse.initialPulse);

    return false;
}

// SCRIPT_COMMAND_START_WAYPOINTS (60)
bool Map::ScriptCommand_StartWaypoints(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_START_WAYPOINTS (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (!pSource->IsAlive())
        return ShouldAbortScript(script);

    pSource->GetMotionMaster()->Clear(false, true);
    pSource->GetMotionMaster()->MoveWaypoint(script.startWaypoints.startPoint, script.startWaypoints.wpSource, script.startWaypoints.initialDelay, script.startWaypoints.overwriteGuid, script.startWaypoints.overwriteEntry, script.startWaypoints.canRepeat);

    return false;
}

// SCRIPT_COMMAND_START_MAP_EVENT (61)
bool Map::ScriptCommand_StartMapEvent(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    ScriptedEvent* pEvent = StartScriptedEvent(script.startMapEvent.eventId, source, target, script.startMapEvent.timeLimit, script.startMapEvent.failureCondition, script.startMapEvent.failureScript, script.startMapEvent.successCondition, script.startMapEvent.successScript);
    if (!pEvent)
        return ShouldAbortScript(script);

    pEvent->m_uiFailureCheckEvery = std::max<uint32>(script.startMapEvent.failureCheckEvery, 1);
    pEvent->m_bFailWhenPlayerGone = (script.startMapEvent.escortFlags & SF_MAPEVENT_FAIL_PLAYER_GONE) != 0;
    {
        uint32 const firstCheck = (script.startMapEvent.escortFlags & SF_MAPEVENT_FIRST_CHECK_MASK) >> SF_MAPEVENT_FIRST_CHECK_SHIFT;
        pEvent->m_uiFirstFailureCheck = firstCheck ? firstCheck : 1u;
    }

    // The escort flags are advisory: with the wrong kind of source or target the event still starts.
    if (script.startMapEvent.escortFlags & SF_MAPEVENT_ESCORT_MARK)
    {
        Player* pEscorted = ToPlayer(target);
        if (pEscorted && source)
        {
            pEscorted->SetEscortingGuid(source->GetObjectGuid());
            pEvent->m_EscortMarkPlayer = pEscorted->GetObjectGuid();
        }
        else
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_START_MAP_EVENT (script id %u) datalong4 0x1 needs a Player target, skipping the mark.", script.id);
    }

    if (script.startMapEvent.escortFlags & SF_MAPEVENT_ESCORT_STATE)
    {
        Creature* pEscort = ToCreature(source);
        if (pEscort && target)
        {
            pEscort->SetScriptEscort(target->GetObjectGuid());
            pEscort->SetScriptEscortNoPull((script.startMapEvent.escortFlags & SF_MAPEVENT_NO_PULL) != 0);
            pEscort->SetScriptEscortAssistRange(float((script.startMapEvent.escortFlags & SF_MAPEVENT_ASSIST_RANGE_MASK) >> SF_MAPEVENT_ASSIST_RANGE_SHIFT));
            pEscort->SetCombatStartPosition(pEscort->GetPositionX(), pEscort->GetPositionY(), pEscort->GetPositionZ());   // home for an evade before any fight
            pEvent->m_EscortStateCreature = pEscort->GetObjectGuid();
            pEvent->m_EscortStateTarget = target->GetObjectGuid();
        }
        else
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_START_MAP_EVENT (script id %u) datalong4 0x2 needs a Creature source, skipping.", script.id);
    }

    return false;
}

// SCRIPT_COMMAND_ADD_MAP_EVENT_TARGET (63)
bool Map::ScriptCommand_AddMapEventTarget(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    if (!source)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_ADD_MAP_EVENT_TARGET (script id %u) call for a nullptr source, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    ScriptedEvent* pEvent = GetScriptedMapEvent(script.addMapEventTarget.eventId);

    if (!pEvent)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_ADD_MAP_EVENT_TARGET (script id %u) call for a non-existing scripted map event (EventId: %u), skipping.", script.id, script.addMapEventTarget.eventId);
        return ShouldAbortScript(script);
    }

    pEvent->AddOrUpdateExtraTarget(source, script.addMapEventTarget.failureCondition, script.addMapEventTarget.failureScript, script.addMapEventTarget.successCondition, script.addMapEventTarget.successScript);

    return false;
}

// SCRIPT_COMMAND_START_SCRIPT_FOR_ALL (68)
bool Map::ScriptCommand_StartScriptForAll(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    if (!source)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_START_SCRIPT_FOR_ALL (script id %u) call for a nullptr source, skipping.", script.id);
        return ShouldAbortScript(script);
    }

    std::list<WorldObject *> targets;

    // bit 0x200: the circle of the radius is the step's target's, not the source's (the loader keeps it to the types that have a circle)
    WorldObject* centre = source;
    if (script.startScriptForAll.objectType & SO_STARTFORALL_CENTRE_ON_TARGET)
    {
        if (!target)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_START_SCRIPT_FOR_ALL (script id %u) with datalong2 0x200 (centre on the target) has no target, skipping.", script.id);
            return ShouldAbortScript(script);
        }
        centre = target;
    }

    // datalong2's low byte is the type, bit 0x100 skips the source; type 4 takes the source's threat list (within the radius, 2D as the grid search) instead of the grid
    uint32 const objectType = script.startScriptForAll.objectType & SO_STARTFORALL_TYPE_MASK;
    if (objectType == SO_STARTFORALL_THREAT_LIST)
    {
        Unit* pUnitSource = ToUnit(source);
        if (!pUnitSource || !pUnitSource->CanHaveThreatList())
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_START_SCRIPT_FOR_ALL (script id %u) with the threat list (datalong2 4) call for a non-unit source or one without a threat list (TypeId: %u), skipping.", script.id, source->GetTypeId());
            return ShouldAbortScript(script);
        }
        for (HostileReference* ref : pUnitSource->GetThreatManager().getThreatList())
            if (Unit* pUnit = GetUnit(ref->getUnitGuid()))
                if (centre->IsWithinDist(pUnit, float(script.startScriptForAll.searchRadius), false))
                    targets.push_back(pUnit);
    }
    else if (objectType == SO_STARTFORALL_CREATURE_GROUP)
    {
        // the loaded members of the source's creature group, in the order of the group's member map; a source with no group starts nothing
        Creature* pCreatureSource = ToCreature(source);
        CreatureGroup* pGroup = pCreatureSource ? pCreatureSource->GetCreatureGroup() : nullptr;
        if (!pGroup)
            return false;
        for (auto const& member : pGroup->GetMembers())
            if (Creature* pMember = GetCreature(member.first))
                targets.push_back(pMember);
    }
    else if (objectType == SO_STARTFORALL_UNIT_LIST)
    {
        // the units in the source creature's list dataint3, in guid order; a unit that has left the map is skipped
        Creature* pCreatureSource = ToCreature(source);
        if (!pCreatureSource)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_START_SCRIPT_FOR_ALL (script id %u) with a unit list (datalong2 7) call for a non-creature source (TypeId: %u), skipping.", script.id, source->GetTypeId());
            return ShouldAbortScript(script);
        }
        for (ObjectGuid const& guid : McmTw::GetScriptUnitList(pCreatureSource, uint32(script.startScriptForAll.listIndex)))
            if (Unit* pUnit = GetUnit(guid))
                targets.push_back(pUnit);
    }
    else if (objectType == SO_STARTFORALL_MAP_PLAYERS)
    {
        // every player of the map, in list order; no radius
        for (auto const& ref : GetPlayers())
            if (Player* pPlayer = ref.getSource())
                targets.push_back(pPlayer);
    }
    else if (script.startScriptForAll.searchRadius == SO_STARTFORALL_MAP_RADIUS)
    {
        // radius 0 (the loader lets it through only for type 0 or 2 with an entry) = every such object of the map, read from the map's object store and matched by the LIVE entry: the guid keeps creature_id[0], while ChooseCreatureId or UpdateEntry can give another, which the grid search matched
        uint32 const entry = script.startScriptForAll.objectEntry;
        if (objectType == SO_STARTFORALL_CREATURES)
            ForEachStoredObject<Creature>([&](Creature* creature) { if (creature->GetEntry() == entry) targets.push_back(creature); });
        else
            ForEachStoredObject<GameObject>([&](GameObject* object) { if (object->GetEntry() == entry) targets.push_back(object); });
    }
    else
    {
        MaNGOS::AllWorldObjectsInRange u_check(centre, script.startScriptForAll.searchRadius);
        MaNGOS::WorldObjectListSearcher<MaNGOS::AllWorldObjectsInRange> searcher(targets, u_check);

        Cell::VisitAllObjects(centre, searcher, script.startScriptForAll.searchRadius);
    }

    // N from bits 16-23 (0 = no limit); the objects that pass are collected first, then the scripts are started
    uint32 const maxFound = (script.startScriptForAll.objectType & SO_STARTFORALL_COUNT_MASK) >> SO_STARTFORALL_COUNT_SHIFT;
    std::vector<WorldObject*> selected;

    for (const auto pWorldObject : targets)
    {
        if (!pWorldObject)
            continue;

        if ((script.startScriptForAll.objectType & SO_STARTFORALL_SKIP_SOURCE) && pWorldObject == source)
            continue;

        switch (objectType)
        {
            case SO_STARTFORALL_GAMEOBJECTS:
            {
                if (!pWorldObject->IsGameObject())
                    continue;
                break;
            }
            case SO_STARTFORALL_UNITS:
            case SO_STARTFORALL_UNIT_LIST:
            {
                if (!pWorldObject->IsUnit())
                    continue;
                break;
            }
            case SO_STARTFORALL_CREATURES:
            case SO_STARTFORALL_CREATURE_GROUP:
            {
                if (!pWorldObject->IsCreature())
                    continue;
                break;
            }
            case SO_STARTFORALL_PLAYERS:
            case SO_STARTFORALL_MAP_PLAYERS:
            {
                if (!pWorldObject->IsPlayer())
                    continue;
                break;
            }
        }

        if (script.startScriptForAll.objectEntry && pWorldObject->GetEntry() != script.startScriptForAll.objectEntry)
            continue;

        // the condition sees the found object as its target and the step's source as its source
        if (script.startScriptForAll.conditionId && !IsConditionSatisfied(uint32(script.startScriptForAll.conditionId), pWorldObject, this, source, CONDITION_FROM_DBSCRIPTS))
            continue;

        // N (bits 16-23) stops the pick at the first N that pass, in list order
        if (maxFound && selected.size() >= maxFound)
            break;
        selected.push_back(pWorldObject);
    }

    // a second script (dataint2) splits the found objects at random, as Thaddius's Polarity Shift does: the first n / 2 of the shuffled list run the first script, the rest the second
    size_t firstCount = selected.size();
    if (script.startScriptForAll.secondScriptId > 0)
    {
        for (size_t i = selected.size(); i > 1; --i)
            std::swap(selected[i - 1], selected[urand(0, uint32(i - 1))]);
        firstCount = selected.size() / 2;
    }

    for (size_t i = 0; i < selected.size(); ++i)
    {
        uint32 const scriptId = i < firstCount ? script.startScriptForAll.scriptId : uint32(script.startScriptForAll.secondScriptId);
        ScriptsStart(sGenericScripts, scriptId, selected[i]->GetObjectGuid(), target ? target->GetObjectGuid() : ObjectGuid());
    }

    return false;
}

// SCRIPT_COMMAND_EDIT_MAP_EVENT (69)
bool Map::ScriptCommand_EditMapEvent(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    ScriptedEvent* pEvent = GetScriptedMapEvent(script.editMapEvent.eventId);

    if (!pEvent)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_EDIT_MAP_EVENT (script id %u) call for a non-existing scripted map event (EventId: %u), skipping.", script.id, script.editMapEvent.eventId);
        return ShouldAbortScript(script);
    }

    // datalong2: when the event's target is gone (dead, or beyond the range of the event's source), the target moves to the first living
    // member of its group within that range, as a follower AI takes the first living group member in reach when its leader is dead.
    // A target that is alive and in range stays. A target that is not on this map (logged out, another map) is not looked up: nothing moves.
    // EDIT_MAP_EVENT_FOLLOWER: only a dead target moves, a living one stays at any distance; EDIT_MAP_EVENT_STICKY: the event applies it at every tick too
    if (script.editMapEvent.switchRange)
    {
        bool const followerOnly = (script.editMapEvent.flags & EDIT_MAP_EVENT_FOLLOWER) != 0;
        pEvent->SwitchTarget(script.editMapEvent.switchRange, followerOnly);
        if (script.editMapEvent.flags & EDIT_MAP_EVENT_STICKY)
        {
            pEvent->m_uiSwitchRange = script.editMapEvent.switchRange;
            pEvent->m_bSwitchFollowerOnly = followerOnly;
        }
    }

    if (script.editMapEvent.successCondition >= 0)
        pEvent->m_uiSuccessCondition = script.editMapEvent.successCondition;

    if (script.editMapEvent.successScript >= 0)
        pEvent->m_uiSuccessScript = script.editMapEvent.successScript;

    if (script.editMapEvent.failureCondition >= 0)
        pEvent->m_uiFailureCondition = script.editMapEvent.failureCondition;

    if (script.editMapEvent.failureScript >= 0)
        pEvent->m_uiFailureScript = script.editMapEvent.failureScript;

    return false;
}

// SCRIPT_COMMAND_RESPAWN_CREATURE (71)
bool Map::ScriptCommand_RespawnCreature(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    Creature* pSource = ToCreature(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_RESPAWN_CREATURE (script id %u) call for a nullptr or non-creature source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    if (pSource->IsAlive())
    {
        if (script.respawnCreature.evenAlive)
            pSource->SetDeathState(JUST_DIED);
        else
            return ShouldAbortScript(script);
    }

    // Respawn() first removes the corpse (DEAD), and a temporary summon unsummons itself on DEAD (the
    // Bishop's Redemption 51216 on a Pawn); in place is what spell_restore_creature_to_life did
    if (script.respawnCreature.inPlace)
    {
        // A despawned creature (the corpse removed, DEAD) is not in the map: SetDeathState(JUST_ALIVED) below would make it
        // alive without adding it back or telling the clients near it. Respawn() clears the row and the time and brings
        // it back at the next tick, as for the other branch.
        if (pSource->IsDespawned())
        {
            pSource->Respawn();
            return false;
        }

        // The row written at the creature's death (Creature::SaveRespawnTime) goes, and the respawn time with it, as
        // Creature::Respawn does for a despawned one: else a grid or map reload loads this creature dead
        if (pSource->HasStaticDBSpawnData())
            pSource->GetMap()->GetPersistentState()->SaveCreatureRespawnTime(pSource->GetGUIDLow(), 0);
        pSource->SetRespawnTime(0);

        pSource->SetDeathState(JUST_ALIVED);
        return false;
    }

    pSource->Respawn();

    return false;
}

// SCRIPT_COMMAND_DESPAWN_GAMEOBJECT (81)
// datalong3 & 1: the object leaves in this step, as a module's despawn of a quest-giver plant does (Despawn,
// SaveRespawnTime, DestroyForNearbyPlayers); datalong3 & 2: Despawn alone; without either the deferred GO_JUST_DEACTIVATED of the next update.
bool Map::ScriptCommand_DespawnGameObject(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    GameObject* pGo = nullptr;
    uint32 guidlow = script.despawnGo.goGuid;

    if (guidlow)
    {
        GameObjectData const* goData = sObjectMgr.GetGOData(guidlow);
        if (!goData)
            return ShouldAbortScript(script); // checked at load

        pGo = GetGameObject(ObjectGuid(HIGHGUID_GAMEOBJECT, goData->id, guidlow));
    }
    else if (target && target->GetTypeId() == TYPEID_GAMEOBJECT)
        pGo = static_cast<GameObject*>(target);
    else if (source && source->GetTypeId() == TYPEID_GAMEOBJECT)
        pGo = static_cast<GameObject*>(source);

    if (!pGo)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_DESPAWN_GAMEOBJECT (script id %u) failed for gameobject (guid: %u).", script.id, guidlow);
        return ShouldAbortScript(script);
    }

    if (!pGo->isSpawned())
        return ShouldAbortScript(script);          // gameobject already despawned

    if (script.despawnGo.flags & 0x1)
    {
        if (script.despawnGo.respawnDelay)
            pGo->SetRespawnDelay(script.despawnGo.respawnDelay);
        pGo->Despawn();
        // the state the update leaves a despawned object in (the loot cleared, ready), so its respawn branch runs at the respawn time
        pGo->loot.clear();
        pGo->SetLootState(GO_READY);
        pGo->SaveRespawnTime();
        pGo->DestroyForNearbyPlayers();
        return false;
    }

    if (script.despawnGo.flags & 0x2)
    {
        // Despawn alone (its despawn animation, the respawn time set by the object's own delay): nothing is saved and nothing is destroyed in the step
        if (script.despawnGo.respawnDelay)
            pGo->SetRespawnDelay(script.despawnGo.respawnDelay);
        pGo->Despawn();
        return false;
    }

    pGo->SetLootState(GO_JUST_DEACTIVATED);
    if (script.despawnGo.respawnDelay)
        pGo->SetRespawnDelay(script.despawnGo.respawnDelay);        // respawn object in ? seconds

    return false;
}

// SCRIPT_COMMAND_START_SCRIPT_ON_GROUP (90)
bool Map::ScriptCommand_StartScriptOnGroup(TwScriptInfo const& script, WorldObject* source, WorldObject* target)
{
    Unit* pSource = ToUnit(source);

    if (!pSource)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "SCRIPT_COMMAND_START_SCRIPT_ON_GROUP (script id %u) call for a nullptr or non-unit source (TypeId: %u), skipping.", script.id, source ? source->GetTypeId() : 0);
        return ShouldAbortScript(script);
    }

    uint32 const scriptId = McmChooseScriptIdToStart(script);
    if (!scriptId)
        return ShouldAbortScript(script);

    ScriptsStart(sGenericScripts, scriptId, pSource->GetObjectGuid(), target ? target->GetObjectGuid() : ObjectGuid());

    if (Creature* pCreature = pSource->ToCreature())
    {
        if (CreatureGroup* pGroup = pCreature->GetCreatureGroup())
        {
            if (pGroup->GetLeaderGuid() != pCreature->GetObjectGuid())
                ScriptsStart(sGenericScripts, scriptId, pGroup->GetLeaderGuid(), target ? target->GetObjectGuid() : ObjectGuid());

            for (auto const& itr : pGroup->GetMembers())
            {
                if (itr.first != pCreature->GetObjectGuid())
                    ScriptsStart(sGenericScripts, scriptId, itr.first, target ? target->GetObjectGuid() : ObjectGuid());
            }
        }
    }
    else if (Player* pPlayer = pSource->ToPlayer())
    {
        if (Group* pGroup = pPlayer->GetGroup())
        {
            for (GroupReference* itr = pGroup->GetFirstMember(); itr != nullptr; itr = itr->next())
            {
                if (Player* pMember = itr->getSource())
                {
                    if (pMember->GetObjectGuid() != pPlayer->GetObjectGuid())
                        ScriptsStart(sGenericScripts, scriptId, pMember->GetObjectGuid(), target ? target->GetObjectGuid() : ObjectGuid());
                }
            }
        }
    }

    return false;
}

// SCRIPT_COMMAND_TERMINATE_CONDITION (32): the guard of a rows script that stands down when a module owns the map (area triggers, map scripts);
// held in every profile so the guard ends the script quietly where there is no rows layer (not a module entry point, a gate exception: tools/mcm/gate.py EXTRA_TIER_S)
bool Map::ScriptCommand_TerminateCondition(const TwScriptInfo& script, WorldObject* source, WorldObject* target)
{
    WorldObject* pSource = source;
    WorldObject* pTarget = target;

    bool terminateResult = IsConditionSatisfied(script.terminateCond.conditionId, pTarget, this, pSource, CONDITION_FROM_DBSCRIPTS);
    
    if (script.terminateCond.flags & SF_TERMINATECONDITION_WHEN_FALSE)
        terminateResult = !terminateResult;

    if (terminateResult && script.terminateCond.failQuest)
    {
        Player* pPlayer;

        if ((pPlayer = ToPlayer(pSource)) || (pPlayer = ToPlayer(pTarget)))
        {
            if (script.terminateCond.flags & SF_TERMINATECONDITION_FAIL_PLAYER_ONLY)
            {
                if (pPlayer->GetQuestStatus(script.terminateCond.failQuest) == QUEST_STATUS_INCOMPLETE)
                    pPlayer->FailQuest(script.terminateCond.failQuest);
            }
            else
                pPlayer->GroupEventFailHappens(script.terminateCond.failQuest);
        }
    }

    return terminateResult; // Terminate further steps of this script
}

// a command id that is held and not built yet. The loader refuses the rows (McmTwScripts::LoadScripts), so this runs only when a row got past it;
// it logs the id and does nothing; the step fails like any other that did nothing (ShouldAbortScript, so SF_GENERAL_ABORT_ON_FAILURE ends the script).
bool Map::ScriptCommand_Reserved(TwScriptInfo const& script, WorldObject* /*source*/, WorldObject* /*target*/)
{
    sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Script command %u (script id %u) is reserved and has no handler yet, skipping.", script.command, script.id);
    return ShouldAbortScript(script);
}

// A tier R command in a build without the rows layer (the CPP profile, a dungeon-module prototype): not supported.
// It is logged once per command id and ends the script. No load-time refusal.
bool Map::ScriptCommand_Unsupported(TwScriptInfo const& script, WorldObject* /*source*/, WorldObject* /*target*/)
{
    static std::atomic<bool> s_logged[SCRIPT_COMMAND_MAX];
    if (script.command < SCRIPT_COMMAND_MAX && !s_logged[script.command].exchange(true))
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Script command %u (script id %u) needs the rows layer, which this build does not have; the script ends here.", script.command, script.id);
    return true;
}
