// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 the MCM contributors
/*
 * the test mechanics of the server trace. See ServerTraceTest.h.
 * The state of the server a lab check needs to know before it judges, as one JSON (.trace state).
 */

#include "lab_trace.h"
#include <memory>

#include "Cell.h"
#include "CellImpl.h"
#include "Chat.h"
#include "Config/Config.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "CreatureGroups.h"
#include "CreatureLinkingMgr.h"
#include "Geometry.h"
#include "GridMap.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "Log.h"
#include "Map.h"
#include "MapManager.h"
#include "MapPersistentStateMgr.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "TemporarySummon.h"
#include "VMapFactory.h"
#include "World.h"
#include "revision.h"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <list>
#include <mutex>
#include <set>
#include <typeinfo>
#include <unordered_map>
#include <unordered_set>

namespace LabTrace
{
    using ServerTrace::Ref;
    using ServerTrace::g_on;
    using ServerTrace::g_gen;
    using ServerTrace::g_test;
    using ServerTrace::TestOn;
    using ServerTrace::On;

    namespace
    {
        // ServerTrace.BossEntries again, for the clear: ServerTrace's IsBoss reads its own copy of the list for a live creature,
        // and the clear also asks it of a template (a group member or a link master that is not loaded).
        std::mutex g_bossLock;
        std::unordered_set<uint32> g_bossConf;

        void ClearScenes();                                     // below, with g_scenes
    }

    void ConfigureTest(bool on)
    {
        g_test.store(on, std::memory_order_relaxed);
        if (!on)
            ClearScenes();                                      // TestTick is not called while the gate is closed (World.cpp), so a scene left running ends here

        std::string const list = sConfig.GetStringDefault("ServerTrace.BossEntries", "");
        std::lock_guard<std::mutex> g(g_bossLock);
        g_bossConf.clear();
        char const* p = list.c_str();
        while (*p)
        {
            char* end = nullptr;
            unsigned long const v = strtoul(p, &end, 10);
            if (end != p)
            {
                if (v)
                    g_bossConf.insert(uint32(v));
                p = end;
            }
            else
                ++p;
        }
    }

    namespace
    {
        // ---- what the boot and the module loader hand over ----
        std::mutex g_infoLock;
        bool g_d6Has = false;
        uint32 g_d6Id = 0;
        int32 g_d6Files = 0;
        std::string g_d6Rev, g_d6Applied;
        std::string g_modBuilt, g_modDynamic;
        std::vector<std::string> g_modLoaded;

        // ---- the kills and the new instances ----
        // Kills are rare, so the lock is cold. Instance ids are unique per boot, so entries are never reused or erased.
        std::mutex g_stateLock;
        std::unordered_map<uint64, uint32> g_kills;
        std::unordered_set<uint64> g_newInstances;
        std::unordered_set<uint64> g_sceneNew;                  // the instances a scene made (fresh=1), under g_stateLock too

        uint64 InstanceKey(uint32 mapId, uint32 instanceId)
        {
            return (uint64(mapId) << 32) | instanceId;
        }

        // one reply piece carries at most this many bytes of JSON
        uint32 const kPieceBytes = 900;
        uint32 const kMaxTargets = 8;
        float const kSearchRange = 300.0f;

        // ---- JSON ----

        // A string as JSON: `"` and `\` escaped, control bytes and DEL as \u00XX. `|` is the client's chat escape, so it is
        // written as | too (the value is the same for a JSON reader).
        void AddString(std::string& out, char const* s)
        {
            out += '"';
            for (; s && *s; ++s)
            {
                unsigned char const c = static_cast<unsigned char>(*s);
                if (c == '"')
                    out += "\\\"";
                else if (c == '\\')
                    out += "\\\\";
                else if (c < 0x20 || c == 0x7F || c == '|')
                {
                    char tmp[8];
                    snprintf(tmp, sizeof(tmp), "\\u%04x", unsigned(c));
                    out += tmp;
                }
                else
                    out += static_cast<char>(c);
            }
            out += '"';
        }

        void AddString(std::string& out, std::string const& s)
        {
            AddString(out, s.c_str());
        }

        void AddUInt(std::string& out, uint64 v)
        {
            char tmp[24];
            snprintf(tmp, sizeof(tmp), "%llu", static_cast<unsigned long long>(v));
            out += tmp;
        }

        void AddBool(std::string& out, bool v)
        {
            out += v ? "true" : "false";
        }

        // "a,b,c" as ["a","b","c"]; empty items are skipped
        void AddCsvList(std::string& out, std::string const& csv)
        {
            out += '[';
            bool first = true;
            size_t pos = 0;
            while (pos <= csv.size())
            {
                size_t end = csv.find(',', pos);
                if (end == std::string::npos)
                    end = csv.size();
                if (end > pos)
                {
                    if (!first)
                        out += ',';
                    AddString(out, csv.substr(pos, end - pos));
                    first = false;
                }
                pos = end + 1;
            }
            out += ']';
        }

        // ServerTrace.cpp keeps this name in an unnamed namespace, which this box does not touch: the same format.
        std::string TraceFileName(MapTrace const& t)
        {
            struct tm tmv;
            memset(&tmv, 0, sizeof(tmv));
            time_t const when = t.createTime;
#ifdef _WIN32
            gmtime_s(&tmv, &when);
#else
            gmtime_r(&when, &tmv);
#endif
            char name[96];
            snprintf(name, sizeof(name), "trace-%u-%u-%04d%02d%02d-%02d%02d%02d.tsv", t.mapId, t.instanceId,
                tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
            return name;
        }

        // ---- the targets of .trace state ----

        struct Target
        {
            std::string q;                                      // as typed
            uint32 entry = 0;                                   // typed entry
            uint32 guid = 0;                                    // typed DB guid (g<n>)
            bool byGuid = false;
            bool selected = false;                              // no argument: the GM's selection
        };

        // Nearest creature of the entry within the search range of the GM, alive first, then dead. A read must not load grids.
        Creature* FindByEntry(Player* gm, uint32 entry)
        {
            for (int alive = 1; alive >= 0; --alive)
            {
                Creature* found = nullptr;
                MaNGOS::NearestCreatureEntryWithLiveStateInObjectRangeCheck check(*gm, entry, alive != 0, kSearchRange);
                MaNGOS::CreatureLastSearcher<MaNGOS::NearestCreatureEntryWithLiveStateInObjectRangeCheck> searcher(found, check);
                Cell::VisitGridObjects(gm, searcher, kSearchRange, true);
                if (found)
                    return found;
            }
            return nullptr;
        }

        void AddTarget(std::string& out, Player* gm, Target const& tg)
        {
            Map* map = gm->GetMap();
            Creature* c = nullptr;
            uint32 entry = tg.entry, guid = tg.byGuid ? tg.guid : 0;

            if (tg.selected)
                c = map->GetAnyTypeCreature(gm->GetSelectionGuid());
            else if (tg.byGuid)
            {
                if (CreatureData const* data = sObjectMgr.GetCreatureData(tg.guid))
                {
                    entry = data->creature_id[0];
                    c = map->GetCreature(data->GetObjectGuid(tg.guid));
                }
            }
            else
                c = FindByEntry(gm, tg.entry);

            out += "{\"q\":";
            AddString(out, tg.q);
            if (c)
            {
                entry = c->GetEntry();
                guid = c->GetDBTableGUIDLow();
            }
            out += ",\"entry\":";
            AddUInt(out, entry);
            out += ",\"guid\":";
            AddUInt(out, guid);
            out += ",\"where\":";
            AddString(out, c ? "live" : "none");
            out += ",\"alive\":";
            AddBool(out, c && c->IsAlive());
            out += ",\"ai\":";
            AddString(out, c ? c->GetAIName() : std::string());
            // raw and unmangled-by-us, as .npc aiinfo prints it: lab checks match a substring of it
            out += ",\"class\":";
            AddString(out, c && c->AI() ? typeid(*c->AI()).name() : "");
            out += ",\"script\":";
            AddString(out, c ? c->GetScriptName() : std::string());
            out += '}';
        }

        // Reads a token: digits are an entry, g<digits> a DB guid. false when it is neither.
        bool ParseTarget(std::string const& tok, Target& tg)
        {
            size_t const skip = (tok[0] == 'g' || tok[0] == 'G') ? 1 : 0;
            if (tok.size() == skip || tok.size() - skip > 10)
                return false;
            for (size_t i = skip; i < tok.size(); ++i)
                if (tok[i] < '0' || tok[i] > '9')
                    return false;
            unsigned long long const v = strtoull(tok.c_str() + skip, nullptr, 10);
            if (v == 0 || v > 0xFFFFFFFFull)
                return false;
            tg.q = tok;
            tg.byGuid = skip != 0;
            if (tg.byGuid)
                tg.guid = static_cast<uint32>(v);
            else
                tg.entry = static_cast<uint32>(v);
            return true;
        }

        // the whole reply, on one line
        std::string BuildJson(Player* gm, std::vector<Target> const& targets)
        {
            Map* map = gm->GetMap();
            uint32 const mapId = map->GetId(), instId = map->GetInstanceId();
            bool const dungeon = map->IsDungeon();
            uint64 const key = InstanceKey(mapId, instId);

            uint32 kills = 0;
            bool isNew = false, sceneNew = false;
            {
                std::lock_guard<std::mutex> g(g_stateLock);
                auto kit = g_kills.find(key);
                if (kit != g_kills.end())
                    kills = kit->second;
                isNew = g_newInstances.find(key) != g_newInstances.end();
                sceneNew = g_sceneNew.find(key) != g_sceneNew.end();
            }

            std::string out;
            out.reserve(1024);
            out += "{\"v\":1,\"build\":";
#ifdef REVISION_HASH
            AddString(out, REVISION_HASH);
#else
            AddString(out, "unknown");
#endif
            out += ",\"build_date\":";
#ifdef REVISION_DATE
            AddString(out, REVISION_DATE);
#else
            AddString(out, "unknown");
#endif

            {
                std::lock_guard<std::mutex> g(g_infoLock);
                out += ",\"d6\":";
                if (g_d6Has)
                {
                    out += "{\"id\":";
                    AddUInt(out, g_d6Id);
                    out += ",\"rev\":";
                    AddString(out, g_d6Rev);
                    out += ",\"files\":";
                    char tmp[16];
                    snprintf(tmp, sizeof(tmp), "%d", int(g_d6Files));
                    out += tmp;
                    out += ",\"applied\":";
                    AddString(out, g_d6Applied);
                    out += '}';
                }
                else
                    out += "null";

                out += ",\"modules\":{\"built\":";
                AddCsvList(out, g_modBuilt);
                out += ",\"dynamic\":";
                AddCsvList(out, g_modDynamic);
                out += ",\"loaded\":[";
                for (size_t i = 0; i < g_modLoaded.size(); ++i)
                {
                    if (i)
                        out += ',';
                    AddString(out, g_modLoaded[i]);
                }
                out += "]}";
            }

            out += ",\"map\":";
            AddUInt(out, mapId);
            out += ",\"inst\":";
            AddUInt(out, instId);
            out += ",\"dungeon\":";
            AddBool(out, dungeon);
            out += ",\"raid\":";
            AddBool(out, map->IsRaid());
            out += ",\"fresh\":";
            if (dungeon)
                AddBool(out, isNew && kills == 0);
            else
                out += "null";
            out += ",\"kills\":";
            AddUInt(out, kills);
            // true for an instance a `.trace scene fresh=1` made
            out += ",\"scene_new\":";
            AddBool(out, sceneNew);
            out += ",\"players\":";
            AddUInt(out, map->GetPlayers().getSize());

            // ServerTrace's trace file of this map: only while the trace is on and the map has been seen by it
            out += ",\"trace\":";
            MapTrace const* const trace = dungeon && On() ? FindMapTrace(map) : nullptr;
            if (trace && trace->inited)
                AddString(out, TraceFileName(*trace));
            else
                out += "null";

            out += ",\"e\":[";
            for (size_t i = 0; i < targets.size(); ++i)
            {
                if (i)
                    out += ',';
                AddTarget(out, gm, targets[i]);
            }
            out += "]}";
            return out;
        }
    }

    void NoteModules(char const* built, char const* dynamic, std::vector<std::string> const& loaded)
    {
        std::lock_guard<std::mutex> g(g_infoLock);
        g_modBuilt = built ? built : "";
        g_modDynamic = dynamic ? dynamic : "";
        g_modLoaded = loaded;
    }

    void NoteD6(uint32 id, std::string const& rev, int32 files, std::string const& applied)
    {
        std::lock_guard<std::mutex> g(g_infoLock);
        g_d6Has = true;
        g_d6Id = id;
        g_d6Rev = rev;
        g_d6Files = files;
        g_d6Applied = applied;
    }

    void NoteKill(Creature const* victim)
    {
        if (!victim || victim->IsControlledByPlayer())
            return;
        std::lock_guard<std::mutex> g(g_stateLock);
        ++g_kills[InstanceKey(victim->GetMapId(), victim->GetInstanceId())];
    }

    void NoteNewInstance(uint32 mapId, uint32 instanceId)
    {
        std::lock_guard<std::mutex> g(g_stateLock);
        g_newInstances.insert(InstanceKey(mapId, instanceId));
    }

    bool StateReply(ChatHandler& chat, Player* gm, char* args)
    {
        if (!TestOn())
        {
            chat.SendSysMessage("trace is off");
            return true;
        }
        if (!gm || !gm->GetMap())
        {
            chat.SendSysMessage("trace state: you are not in a map");
            return false;
        }

        std::vector<Target> targets;
        for (char const* p = args ? args : ""; *p; )
        {
            while (*p == ' ' || *p == '\t')
                ++p;
            if (!*p)
                break;
            char const* start = p;
            while (*p && *p != ' ' && *p != '\t')
                ++p;
            std::string const tok(start, p);

            Target tg;
            if (targets.size() >= kMaxTargets)
            {
                chat.SendSysMessage("trace state: at most 8 targets");
                return false;
            }
            if (!ParseTarget(tok, tg))
            {
                chat.SendSysMessage("trace state: a target is an entry or g<guid>");
                return false;
            }
            targets.push_back(tg);
        }
        if (targets.empty() && !gm->GetSelectionGuid().IsEmpty())
        {
            Target tg;
            tg.q = "selected";
            tg.selected = true;
            targets.push_back(tg);
        }

        std::string const json = BuildJson(gm, targets);

        // pieces of at most kPieceBytes, never cut inside a UTF-8 sequence
        std::vector<std::pair<size_t, size_t>> pieces;
        for (size_t pos = 0; pos < json.size(); )
        {
            size_t len = std::min<size_t>(kPieceBytes, json.size() - pos);
            if (pos + len < json.size())
                while (len > 1 && (static_cast<unsigned char>(json[pos + len]) & 0xC0) == 0x80)
                    --len;
            pieces.push_back(std::make_pair(pos, len));
            pos += len;
        }

        for (size_t i = 0; i < pieces.size(); ++i)
        {
            std::string line = "trace state " + std::to_string(i + 1) + "/" + std::to_string(pieces.size()) + " ";
            line.append(json, pieces[i].first, pieces[i].second);
            chat.SendSysMessage(line.c_str());
        }

        sLog.outString("[trace] state map %u inst %u", gm->GetMap()->GetId(), gm->GetMap()->GetInstanceId());
        return true;
    }

    // =================================================================================================================
    // .trace scene / .trace clear / .trace at. Everything below runs on the world thread only
    // (the commands are PACKET_PROCESS_WORLD, TestTick runs right after UpdateSessions), so the scene list needs no lock.
    // =================================================================================================================

    namespace
    {
        uint32 const kRespawnSecs = 7200;                       // a despawned creature stays away longer than any lab check runs
        uint32 const kWaitMs = 30000;                           // one transfer wait
        uint32 const kLinkByGuid = 0xFFFFFFFF;                  // CreatureLinkingInfo::mapId of a link by guid (INVALID_MAP_ID, CreatureLinkingMgr.cpp)
        float const kRMax = 300.0f;
        float const kDistMax = 100.0f;

        std::string Str(char const* fmt, ...)
        {
            char buf[1024];
            va_list ap;
            va_start(ap, fmt);
            vsnprintf(buf, sizeof(buf), fmt, ap);
            va_end(ap);
            buf[sizeof(buf) - 1] = '\0';
            return buf;
        }

        // ---- arguments ----

        void SplitTokens(char const* args, std::vector<std::string>& out)
        {
            for (char const* p = args ? args : ""; *p; )
            {
                while (*p == ' ' || *p == '\t')
                    ++p;
                if (!*p)
                    break;
                char const* start = p;
                while (*p && *p != ' ' && *p != '\t')
                    ++p;
                out.push_back(std::string(start, p));
            }
        }

        // `key=value` -> value. false when the token is not that key.
        bool KeyValue(std::string const& tok, char const* key, std::string& val)
        {
            size_t const n = strlen(key);
            if (tok.size() <= n + 1 || tok.compare(0, n, key) != 0 || tok[n] != '=')
                return false;
            val = tok.substr(n + 1);
            return true;
        }

        bool ParseFloat(std::string const& s, float& out)
        {
            if (s.empty())
                return false;
            char* end = nullptr;
            double const v = strtod(s.c_str(), &end);
            if (end == s.c_str() || *end != '\0' || !(v > -1.0e9 && v < 1.0e9))
                return false;
            out = static_cast<float>(v);
            return true;
        }

        bool ParseBool01(std::string const& s, bool& out)
        {
            if (s == "1")
                out = true;
            else if (s == "0")
                out = false;
            else
                return false;
            return true;
        }

        Player* Online(ObjectGuid const& guid)
        {
            return ObjectAccessor::FindPlayerNotInWorld(guid);  // a player in a far teleport is not "in world" but still there
        }

        void ConsoleLine(std::string const& line)
        {
            // the chat line starts with "trace "; the console line is "[trace] scene ..." like the other trace console lines
            sLog.outString("[trace] %s", line.compare(0, 6, "trace ") == 0 ? line.c_str() + 6 : line.c_str());
        }

        // ServerTrace's mark writer, as the scene brackets a clear with it. A map the trace does not follow, or the trace off: no line, no error.
        void MarkTrace(Map* map, Player* gm, std::string const& text)
        {
            std::string ignored;
            Mark(map, gm, nullptr, text, ignored);
        }

        // ---- the clear ----

        // 3D distance to a point. AllCreaturesInRange takes a WorldObject and is 2D; a clear on one BRD floor must not reach the floor above.
        class PointCreaturesInRange
        {
            public:
                PointCreaturesInRange(float x, float y, float z, float r) : m_x(x), m_y(y), m_z(z), m_r(r) {}
                bool operator()(Creature* c) const
                {
                    return Geometry::GetDistance3D(m_x, m_y, m_z, c->GetPositionX(), c->GetPositionY(), c->GetPositionZ()) <= m_r;
                }
            private:
                float m_x, m_y, m_z, m_r;
        };

        // spawns per (map, entry), built once at the first clear and kept
        std::unordered_map<uint64, uint32> g_spawnCount;
        bool g_spawnCountBuilt = false;

        struct SpawnCounter
        {
            bool operator()(CreatureDataPair const& pair) const
            {
                for (uint32 id : pair.second.creature_id)
                    if (id)
                        ++g_spawnCount[InstanceKey(pair.second.position.mapId, id)];
                return false;                                   // false = go on
            }
        };

        uint32 SpawnCount(uint32 mapId, uint32 entry)
        {
            if (!g_spawnCountBuilt)
            {
                SpawnCounter counter;
                sObjectMgr.DoCreatureData(counter);
                g_spawnCountBuilt = true;
            }
            auto it = g_spawnCount.find(InstanceKey(mapId, entry));
            return it == g_spawnCount.end() ? 0 : it->second;
        }

        struct ClearCounts
        {
            uint32 cleared = 0, boss = 0, grp = 0, link = 0, own = 0, skip = 0;
        };

        // What one clear knows: the map, whom the creatures must be hostile to, the scene's target, and the masters of a kept boss.
        struct ClearRun
        {
            Map* map = nullptr;
            Player* hostRef = nullptr;                          // the first non-GM party member; null = IsHostileToPlayers()
            std::set<uint32> targetEntries;                     // every entry of the target's spawn
            uint32 targetGuid = 0;                              // DB guid of the target's spawn; 0 = a standalone clear
            std::set<uint32> protEntries, protGuids;            // masters (by entry / by DB guid) of a boss that is kept
        };

        // The widened boss, by what a template says (rank 3, INSTANCE_BIND, ServerTrace.BossEntries, boss_ script, a unique rank >= 1 spawn).
        // ServerTrace's IsBoss needs a live Creature, and a group member or a link master may not be loaded: this is the same rule on the template.
        bool BossByInfo(CreatureInfo const* info, uint32 mapId, ClearRun const& run)
        {
            if (!info)
                return false;
            if (run.targetEntries.count(info->entry))
                return true;
            if (info->rank == CREATURE_ELITE_WORLDBOSS || (info->static_flags2 & CREATURE_STATIC_FLAG_2_LOCK_TAPPERS_TO_RAID_ON_DEATH))
                return true;
            {
                std::lock_guard<std::mutex> g(g_bossLock);
                if (g_bossConf.count(info->entry))
                    return true;
            }
            if (info->rank < 1)
                return false;
            if (strncmp(sScriptMgr.GetScriptName(info->script_id), "boss_", 5) == 0)
                return true;
            return SpawnCount(mapId, info->entry) == 1;
        }

        bool BossLive(Creature const* c, ClearRun const& run)
        {
            if (IsBoss(c))                                      // ServerTrace's rule
                return true;
            if (run.targetGuid && c->GetDBTableGUIDLow() == run.targetGuid)
                return true;
            return BossByInfo(c->GetCreatureInfo(), c->GetMapId(), run);
        }

        // A creature named by guid (a group member, an owner): looked up in the map; if it is not there (grid not loaded, already gone), by its template.
        bool BossByGuid(ObjectGuid const& guid, ClearRun const& run)
        {
            if (guid.IsEmpty() || !guid.IsAnyTypeCreature())
                return false;
            if (Creature* o = run.map->GetCreature(guid))
                return BossLive(o, run);
            uint32 entry = guid.GetEntry();
            if (!entry)
                if (CreatureData const* data = sObjectMgr.GetCreatureData(guid.GetCounter()))
                    entry = data->creature_id[0];
            return BossByInfo(sObjectMgr.GetCreatureTemplate(entry), run.map->GetId(), run);
        }

        bool BossByDbGuid(uint32 lowGuid, ClearRun const& run)
        {
            CreatureData const* data = sObjectMgr.GetCreatureData(lowGuid);
            return data && BossByGuid(data->GetObjectGuid(lowGuid), run);
        }

        bool IsSkipped(Creature const* c)
        {
            return c->IsTrigger() || c->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE) || c->GetVisibility() == VISIBILITY_OFF;
        }

        enum Keep { K_IGNORE, K_SKIP, K_BOSS, K_GRP, K_LINK, K_OWN, K_FREE };

        // the gate before hostility: not a candidate at all (ignore), encounter machinery (skip), a boss, or on to the classes
        Keep Gate(Creature* c, ClearRun const& run)
        {
            if (!c->IsAlive() || c->IsControlledByPlayer())
                return K_IGNORE;
            if (IsSkipped(c))
                return K_SKIP;
            if (BossLive(c, run))
                return K_BOSS;
            return K_FREE;
        }

        // the classes, first rule that matches; K_FREE = trash. Each against the master's own widened boss-ness, wherever the master stands.
        Keep Tie(Creature* c, ClearRun const& run)
        {
            if (CreatureGroup* g = c->GetCreatureGroup())
            {
                bool holds = BossByGuid(g->GetLeaderGuid(), run) || BossByGuid(g->GetOriginalLeaderGuid(), run);
                if (!holds)
                    for (auto const& m : g->GetMembers())
                        if (BossByGuid(m.first, run))
                        {
                            holds = true;
                            break;
                        }
                if (holds)
                    return K_GRP;
            }

            // Every linking master is kept, wherever its slaves stand: despawning it runs DoCreatureLinkingEvent(DESPAWN), which
            // can despawn a slave boss outside r (FLAG_DESPAWN_ON_DESPAWN), a dead boss's corpse too. A boss is never told.
            if (sCreatureLinkingMgr.IsLinkedEventTrigger(c))
                return K_LINK;

            // a master of a kept boss: despawning it would despawn the boss (FLAG_DESPAWN_ON_DESPAWN), so it is linked as well
            if (run.protEntries.count(c->GetEntry()) || (c->GetDBTableGUIDLow() && run.protGuids.count(c->GetDBTableGUIDLow())))
                return K_LINK;
            if (CreatureLinkingInfo const* info = sCreatureLinkingMgr.GetLinkedTriggerInformation(c))
            {
                if (info->mapId == kLinkByGuid)                 // by guid: masterId is the master's DB guid
                {
                    if (BossByDbGuid(info->masterDBGuid ? info->masterDBGuid : info->masterId, run))
                        return K_LINK;
                }
                else                                            // by entry
                {
                    if (BossByInfo(sObjectMgr.GetCreatureTemplate(info->masterId), c->GetMapId(), run))
                        return K_LINK;
                    if (info->masterDBGuid && BossByDbGuid(info->masterDBGuid, run))
                        return K_LINK;
                }
            }

            if (BossByGuid(c->GetOwnerGuid(), run) || BossByGuid(c->GetCreatorGuid(), run))
                return K_OWN;
            // WorldObject::SummonCreature (scripts, EventAI) sets only the summoner: an add of a boss must not be unsummoned,
            // or InformSummonerOfDespawn tells the boss's AI and its summon counter
            if (c->IsTemporarySummon() && BossByGuid(static_cast<TemporarySummon*>(c)->GetSummonerGuid(), run))
                return K_OWN;
            return K_FREE;
        }

        // The masters of a boss that is kept are kept too (despawning a master can despawn its slave, the boss).
        void NoteMasters(Creature* boss, ClearRun& run)
        {
            CreatureLinkingInfo const* info = sCreatureLinkingMgr.GetLinkedTriggerInformation(boss);
            if (!info)
                return;
            if (info->mapId == kLinkByGuid)
                run.protGuids.insert(info->masterDBGuid ? info->masterDBGuid : info->masterId);
            else
            {
                run.protEntries.insert(info->masterId);
                if (info->masterDBGuid)
                    run.protGuids.insert(info->masterDBGuid);
            }
        }

        // Despawn (never a kill) every free hostile creature within r of the point, whole free groups with it.
        void DoClear(Map* map, float x, float y, float z, float r, ClearRun& run, ClearCounts& n)
        {
            run.map = map;

            PointCreaturesInRange check(x, y, z, r);
            std::list<Creature*> found;
            MaNGOS::CreatureListSearcher<PointCreaturesInRange> searcher(found, check);
            Cell::VisitGridObjects(x, y, map, searcher, r, false);  // loads the grids in r: spawns no player has seen yet exist and are cleared

            // pass 1: encounter machinery and bosses; the masters of the bosses
            std::vector<Creature*> rest, bosses;
            for (Creature* c : found)
            {
                switch (Gate(c, run))
                {
                    case K_SKIP:
                        ++n.skip;
                        break;
                    case K_BOSS:
                        ++n.boss;
                        bosses.push_back(c);
                        break;
                    case K_FREE:
                        rest.push_back(c);
                        break;
                    default:
                        break;
                }
            }
            for (Creature* b : bosses)
                NoteMasters(b, run);
            if (run.targetGuid)                                 // the target may stand outside r
                if (CreatureData const* data = sObjectMgr.GetCreatureData(run.targetGuid))
                    if (Creature* t = map->GetCreature(data->GetObjectGuid(run.targetGuid)))
                        NoteMasters(t, run);

            // pass 2: the candidates, hostile to the party, and what they are tied to
            std::vector<ObjectGuid> doomed;
            std::set<ObjectGuid> seen;
            auto hostile = [&run](Creature* c) { return run.hostRef ? c->IsHostileTo(run.hostRef) : c->IsHostileToPlayers(); };
            for (Creature* c : rest)
            {
                if (!hostile(c))
                    continue;
                switch (Tie(c, run))
                {
                    case K_GRP:  ++n.grp;  continue;
                    case K_LINK: ++n.link; continue;
                    case K_OWN:  ++n.own;  continue;
                    default:     break;
                }
                if (seen.insert(c->GetObjectGuid()).second)
                    doomed.push_back(c->GetObjectGuid());

                // a free group is one unit: its members go with it, so a patrol that walks into r later is not half there. Each member is
                // tested as a candidate would be (a member that is a boss, tied to one, encounter machinery, or not hostile stays).
                if (CreatureGroup* g = c->GetCreatureGroup())
                {
                    std::vector<ObjectGuid> mates;
                    mates.push_back(g->GetLeaderGuid());
                    for (auto const& m : g->GetMembers())
                        mates.push_back(m.first);
                    for (ObjectGuid const& mg : mates)
                        if (Creature* m = map->GetCreature(mg))
                            if (Gate(m, run) == K_FREE && hostile(m) && Tie(m, run) == K_FREE && seen.insert(mg).second)
                                doomed.push_back(mg);
                }
            }

            // by guid, looked up again: a despawn can take a linked slave with it. The last look before a creature goes: never a boss.
            for (ObjectGuid const& guid : doomed)
            {
                Creature* c = map->GetCreature(guid);
                if (!c || Gate(c, run) != K_FREE || Tie(c, run) != K_FREE)
                    continue;
                c->DespawnOrUnsummon(0, kRespawnSecs);
                ++n.cleared;
            }
        }

        std::string ClearText(ClearCounts const& n, float r)
        {
            return Str("%u creatures cleared (kept boss %u grp %u link %u own %u skip %u) r %g credit=none",
                n.cleared, n.boss, n.grp, n.link, n.own, n.skip, double(r));
        }

        Player* HostRef(Player* gm)
        {
            if (Group* g = gm->GetGroup())
                for (GroupReference* it = g->GetFirstMember(); it; it = it->next())
                    if (Player* p = it->getSource())
                        if (p->IsInWorld() && !p->IsGameMaster())
                            return p;
            return nullptr;
        }

        // ---- the spot ----

        struct Spot
        {
            float x = 0, y = 0, z = 0, o = 0;
        };

        // The ground under (x, y) when it is within 6 yd of zRef.
        bool GroundNear(uint32 mapId, float x, float y, float zRef, float& ground)
        {
            if (!MapManager::IsValidMapCoord(mapId, x, y))
                return false;
            TerrainInfo* terrain = sTerrainMgr.LoadTerrain(mapId);
            if (!terrain)
                return false;
            float const g = terrain->GetHeightStatic(x, y, zRef + 5.0f);
            if (g <= INVALID_HEIGHT || fabsf(g - zRef) > 6.0f)
                return false;
            ground = g;
            return true;
        }

        // Line of sight at both heights + 2 yd. With a loaded Map the dynamic tree (doors) counts; without one only the static tree
        // does, and VMapManager2 answers true when the map's tree is not loaded, so the callers read both heights first.
        bool Sees(uint32 mapId, Map* loaded, float x1, float y1, float z1, float x2, float y2, float z2)
        {
            z1 += 2.0f;
            z2 += 2.0f;
            if (!MaNGOS::IsValidMapCoord(x1, y1, z1) || !MaNGOS::IsValidMapCoord(x2, y2, z2))
                return false;
            if (loaded)
                return loaded->isInLineOfSight(x1, y1, z1, x2, y2, z2);
            return VMAP::VMapFactory::createOrGetVMapManager()->isInLineOfSight(mapId, x1, y1, z1, x2, y2, z2, true);
        }

        // In front of the boss, dist yards along its orientation; else dist - 5 down to 10; else the same toward the inside
        // entrance; else the spawn spot itself. Always returns a spot; the boss is seen from it unless the last resort was taken.
        Spot SceneSpot(uint32 mapId, Map* loaded, float bx, float by, float bz, float bo, float dist)
        {
            Spot out;
            out.x = bx; out.y = by; out.z = bz; out.o = bo;

            float bossGround = 0.0f;
            GroundNear(mapId, bx, by, bz, bossGround);          // loads the tile and the vmap of the boss before any line of sight is asked

            float angles[2];
            int nAngles = 0;
            angles[nAngles++] = bo;
            if (AreaTriggerTeleport const* in = sObjectMgr.GetMapEntranceTrigger(mapId))
                if (in->destination.mapId == mapId)
                    angles[nAngles++] = atan2f(in->destination.y - by, in->destination.x - bx);

            for (int a = 0; a < nAngles; ++a)
            {
                for (float d = dist; ; d -= 5.0f)
                {
                    float const sx = bx + cosf(angles[a]) * d, sy = by + sinf(angles[a]) * d;
                    float sz = 0.0f;
                    if (GroundNear(mapId, sx, sy, bz, sz) && Sees(mapId, loaded, sx, sy, sz, bx, by, bz))
                    {
                        out.x = sx; out.y = sy; out.z = sz;
                        out.o = atan2f(by - sy, bx - sx);
                        return out;
                    }
                    if (d - 5.0f < 10.0f)                       // dist, dist - 5, ... down to 10 yd
                        break;
                }
            }
            return out;
        }

        // A member stands on a 2 yd ring around the GM's spot, the same height rule
        Spot RingSpot(uint32 mapId, Spot const& gmSpot, uint32 index, uint32 count)
        {
            Spot out = gmSpot;
            float const a = (6.2831853f * index) / (count ? count : 1);
            float const sx = gmSpot.x + cosf(a) * 2.0f, sy = gmSpot.y + sinf(a) * 2.0f;
            float sz = 0.0f;
            if (GroundNear(mapId, sx, sy, gmSpot.z, sz))
            {
                out.x = sx; out.y = sy; out.z = sz;
            }
            return out;
        }

        // ---- the scene machine ----

        enum ScenePhase { P_START, P_OUT_WAIT, P_GM_WAIT, P_IN_WAIT };

        struct Moved
        {
            ObjectGuid guid;
            uint32 oldInst;
        };

        struct Scene
        {
            ObjectGuid gm;
            std::string q;
            uint32 mapId = 0;
            float x = 0, y = 0, z = 0, o = 0;                   // the target's spawn
            std::set<uint32> targetEntries;
            uint32 targetGuid = 0;
            bool fresh = false, clear = true, partyOn = true;
            float r = 60.0f, dist = 30.0f;
            std::vector<ObjectGuid> party;                      // brought in; the GM first
            std::vector<ObjectGuid> members;                    // every online group member and the GM (steps 1 and 3)
            uint32 partyN = 0;
            std::vector<Moved> out;                             // moved out in step 1
            std::set<uint32> oldInst;                           // instances of this map the party stood in or was bound to
            ScenePhase phase = P_START;
            uint32 phaseStart = 0;
            uint32 instId = 0;
            Spot gmSpot;
        };

        std::vector<Scene> g_scenes;

        void ClearScenes()
        {
            g_scenes.clear();
        }

        bool Arrived(Player* p, uint32 mapId, uint32 instId, bool anyInstance)
        {
            if (!p || !p->IsInWorld() || p->IsBeingTeleported() || !p->GetMap())
                return false;
            return p->GetMap()->GetId() == mapId && (anyInstance || p->GetMap()->GetInstanceId() == instId);
        }

        void SceneSay(Scene const& s, std::string const& line)
        {
            if (Player* gm = Online(s.gm))
                ChatHandler(gm).SendSysMessage(line.c_str());
            ConsoleLine(line);
        }

        void SceneFail(Scene const& s, char const* cls, std::string const& why)
        {
            SceneSay(s, Str("trace scene %s | fail %s: %s", s.q.c_str(), cls, why.c_str()));
        }

        // the unbind (step 3), for every online member and the group
        void SceneUnbind(Scene const& s, Player* gm)
        {
            for (ObjectGuid const& g : s.members)
                if (Player* p = Online(g))
                    p->UnbindInstance(s.mapId);                 // permanent binds included
            if (Group* grp = gm->GetGroup())
                grp->UnbindInstance(s.mapId);
        }

        void SceneFinish(Scene& s, Player* gm)
        {
            std::string clearText;
            Map* map = gm->GetMap();
            if (s.clear)
            {
                ClearRun run;
                run.hostRef = HostRef(gm);
                run.targetEntries = s.targetEntries;
                run.targetGuid = s.targetGuid;
                ClearCounts n;
                MarkTrace(map, gm, "scene " + s.q + " clear");
                DoClear(map, s.x, s.y, s.z, s.r, run, n);
                MarkTrace(map, gm, "scene " + s.q + " cleared " + std::to_string(n.cleared));
                clearText = ClearText(n, s.r);
            }
            else
                clearText = ClearText(ClearCounts(), s.r);                // clear=none: the same line, all zero

            uint32 arrived = 0;
            for (ObjectGuid const& g : s.party)
                if (Arrived(Online(g), s.mapId, s.instId, false))
                    ++arrived;

            SceneSay(s, Str("trace scene %s | ok map %u inst %u new=%u party %u/%u at %.2f %.2f %.2f | %s", s.q.c_str(), s.mapId, s.instId,
                s.fresh ? 1u : 0u, arrived, s.partyN, s.gmSpot.x, s.gmSpot.y, s.gmSpot.z, clearText.c_str()));
        }

        // step 4: the GM must still be in GM mode, then he goes first, to the spot
        bool SceneGoIn(Scene& s, Player* gm, uint32 now)
        {
            if (!gm->IsGameMaster())
            {
                SceneFail(s, "gm_off", "the GM left GM mode before the party went in");
                return false;
            }
            Map* loaded = nullptr;
            if (gm->GetMap() && gm->GetMap()->GetId() == s.mapId)
                loaded = gm->GetMap();
            else if (!s.fresh)
                if (DungeonPersistentState* save = gm->GetBoundInstanceSaveForSelfOrGroup(s.mapId))
                    loaded = sMapMgr.FindMap(s.mapId, save->GetInstanceId());
            s.gmSpot = SceneSpot(s.mapId, loaded, s.x, s.y, s.z, s.o, s.dist);

            if (gm->IsTaxiFlying())
            {
                gm->GetMotionMaster()->MovementExpired();
                gm->GetTaxi().ClearTaxiDestinations();
            }
            if (!gm->TeleportTo(s.mapId, s.gmSpot.x, s.gmSpot.y, s.gmSpot.z, s.gmSpot.o))
            {
                SceneFail(s, "transfer", Str("%s could not be teleported", gm->GetName()));
                return false;
            }
            s.phase = P_GM_WAIT;
            s.phaseStart = now;
            return true;
        }

        // true = the scene is over (replied or dropped)
        bool SceneStep(Scene& s, uint32 now)
        {
            Player* gm = Online(s.gm);
            if (!gm)
            {
                ConsoleLine(Str("trace scene %s | dropped: the GM is gone, no reply", s.q.c_str()));
                return true;
            }
            // a member who logged out is dropped from the party
            auto gone = [](ObjectGuid const& g) { return Online(g) == nullptr; };
            s.party.erase(std::remove_if(s.party.begin(), s.party.end(), gone), s.party.end());
            s.members.erase(std::remove_if(s.members.begin(), s.members.end(), gone), s.members.end());
            s.out.erase(std::remove_if(s.out.begin(), s.out.end(), [](Moved const& m) { return Online(m.guid) == nullptr; }), s.out.end());

            switch (s.phase)
            {
                case P_START:
                {
                    if (!s.fresh)
                        return !SceneGoIn(s, gm, now);
                    // step 1: out. Every online member inside the target map, party or not, and the GM, to the map's way out
                    AreaTriggerTeleport const* outTrig = sObjectMgr.GetGoBackTrigger(s.mapId);
                    if (!outTrig)
                    {
                        SceneFail(s, "no_exit", "the map has no way out");
                        return true;
                    }
                    for (ObjectGuid const& g : s.members)
                    {
                        Player* p = Online(g);
                        if (!p || !p->IsInWorld() || !p->GetMap() || p->GetMap()->GetId() != s.mapId)
                            continue;
                        Moved m;
                        m.guid = g;
                        m.oldInst = p->GetMap()->GetInstanceId();
                        s.oldInst.insert(m.oldInst);
                        if (p->IsTaxiFlying())
                        {
                            p->GetMotionMaster()->MovementExpired();
                            p->GetTaxi().ClearTaxiDestinations();
                        }
                        if (!p->TeleportTo(outTrig->destination.mapId, outTrig->destination.x, outTrig->destination.y, outTrig->destination.z, outTrig->destination.o))
                        {
                            SceneFail(s, "transfer", Str("%s could not be teleported out", p->GetName()));
                            return true;
                        }
                        s.out.push_back(m);
                    }
                    s.phase = P_OUT_WAIT;
                    s.phaseStart = now;
                    return false;
                }

                case P_OUT_WAIT:
                {
                    // step 2: every member moved is off (map, old instance) and no longer in a teleport
                    for (Moved const& m : s.out)
                    {
                        Player* p = Online(m.guid);
                        bool const off = p && p->IsInWorld() && !p->IsBeingTeleported() && p->GetMap() &&
                            !(p->GetMap()->GetId() == s.mapId && p->GetMap()->GetInstanceId() == m.oldInst);
                        if (off)
                            continue;
                        if (WorldTimer::getMSTimeDiff(s.phaseStart, now) > kWaitMs)
                        {
                            SceneFail(s, "transfer", Str("%s did not arrive", p ? p->GetName() : "a member"));
                            return true;
                        }
                        return false;
                    }
                    // step 3: unbind. The instances the party was bound to are noted first, to catch a bind that led it back
                    for (ObjectGuid const& g : s.members)
                        if (Player* p = Online(g))
                            if (DungeonPersistentState* save = p->GetBoundInstanceSaveForSelfOrGroup(s.mapId))
                                s.oldInst.insert(save->GetInstanceId());
                    SceneUnbind(s, gm);
                    return !SceneGoIn(s, gm, now);
                }

                case P_GM_WAIT:
                {
                    if (!Arrived(gm, s.mapId, 0, true))
                    {
                        if (WorldTimer::getMSTimeDiff(s.phaseStart, now) > kWaitMs)
                        {
                            SceneFail(s, "transfer", Str("%s did not arrive", gm->GetName()));
                            return true;
                        }
                        return false;
                    }
                    s.instId = gm->GetMap()->GetInstanceId();
                    if (s.fresh && s.oldInst.count(s.instId))
                    {
                        SceneFail(s, "transfer", Str("%s was led back into the old instance %u", gm->GetName(), s.instId));
                        return true;
                    }
                    if (s.fresh)
                    {
                        std::lock_guard<std::mutex> g(g_stateLock);
                        g_sceneNew.insert(InstanceKey(s.mapId, s.instId));
                    }

                    // step 4, the rest: the other party members follow, on a ring around the GM's spot
                    uint32 index = 0;
                    for (ObjectGuid const& g : s.party)
                    {
                        if (g == s.gm)
                            continue;
                        Player* p = Online(g);
                        if (!p || !p->IsInWorld())
                            continue;
                        Spot const sp = RingSpot(s.mapId, s.gmSpot, ++index, s.partyN);
                        if (p->IsTaxiFlying())
                        {
                            p->GetMotionMaster()->MovementExpired();
                            p->GetTaxi().ClearTaxiDestinations();
                        }
                        if (!p->TeleportTo(s.mapId, sp.x, sp.y, sp.z, sp.o))
                        {
                            SceneFail(s, "transfer", Str("%s could not be teleported", p->GetName()));
                            return true;
                        }
                    }
                    s.phase = P_IN_WAIT;
                    s.phaseStart = now;
                    return false;
                }

                case P_IN_WAIT:
                {
                    // step 5: every party member is on (map, the new instance id): the instance id, not the map id, because a
                    // same-map TeleportTo is a near teleport that never changes the instance
                    for (ObjectGuid const& g : s.party)
                    {
                        Player* p = Online(g);
                        if (Arrived(p, s.mapId, s.instId, false))
                            continue;
                        if (WorldTimer::getMSTimeDiff(s.phaseStart, now) > kWaitMs)
                        {
                            SceneFail(s, "transfer", Str("%s did not arrive%s", p ? p->GetName() : "a member", s.fresh ? " (5 instances an hour?)" : ""));
                            return true;
                        }
                        return false;
                    }
                    SceneFinish(s, gm);                          // steps 6 and 7
                    return true;
                }
            }
            return true;
        }

        // ---- .trace at helpers ----

        std::string GuidText(ObjectGuid const& guid)
        {
            return Str("0x%016llX", static_cast<unsigned long long>(guid.GetRawValue()));
        }
    }

    // Stepped once per world tick, right after UpdateSessions
    void TestTick(uint32 /*diff*/)
    {
        if (!TestOn())
        {
            if (!g_scenes.empty())
                g_scenes.clear();                               // the gate was closed (.reload config) while a scene ran
            return;
        }
        if (g_scenes.empty())
            return;

        uint32 const now = WorldTimer::getMSTime();
        for (size_t i = 0; i < g_scenes.size(); )
        {
            if (SceneStep(g_scenes[i], now))
                g_scenes.erase(g_scenes.begin() + i);
            else
                ++i;
        }
    }

    bool SceneStart(ChatHandler& chat, Player* gm, char* args)
    {
        if (!TestOn())
        {
            chat.SendSysMessage("trace is off");
            return true;
        }
        if (!gm || !gm->IsInWorld() || !gm->GetMap())
        {
            chat.SendSysMessage("trace scene: you are not in a map");
            return false;
        }

        // ---- arguments ----
        std::vector<std::string> toks;
        SplitTokens(args, toks);
        Target tg;
        bool haveTarget = false;
        Scene s;
        s.gm = gm->GetObjectGuid();
        for (std::string const& tok : toks)
        {
            std::string v;
            bool ok = true;
            if (KeyValue(tok, "clear", v))
            {
                if (v == "trash")
                    s.clear = true;
                else if (v == "none")
                    s.clear = false;
                else
                    ok = false;
            }
            else if (KeyValue(tok, "fresh", v))
                ok = ParseBool01(v, s.fresh);
            else if (KeyValue(tok, "party", v))
                ok = ParseBool01(v, s.partyOn);
            else if (KeyValue(tok, "r", v))
                ok = ParseFloat(v, s.r) && s.r > 0.0f;
            else if (KeyValue(tok, "dist", v))
                ok = ParseFloat(v, s.dist) && s.dist >= 0.0f;
            else if (!haveTarget && ParseTarget(tok, tg))
                haveTarget = true;
            else
                ok = false;
            if (!ok)
            {
                chat.PSendSysMessage("trace scene | fail args: cannot read '%s' (.trace scene <entry>|g<guid> [clear=trash|none] [fresh=1] [r=<yd>] [dist=<yd>] [party=0])", tok.c_str());
                return false;
            }
        }
        if (!haveTarget)
        {
            chat.SendSysMessage("trace scene | fail args: a creature entry or g<guid> is needed");
            return false;
        }
        s.r = std::min(s.r, kRMax);
        s.dist = std::min(s.dist, kDistMax);
        s.q = tg.q;

        auto refuse = [&](char const* cls, std::string const& why) -> bool
        {
            chat.SendSysMessage(Str("trace scene %s | fail %s: %s", s.q.c_str(), cls, why.c_str()).c_str());
            return false;
        };

        // busy: one scene per GM
        for (Scene const& other : g_scenes)
            if (other.gm == s.gm)
                return refuse("busy", "another scene of yours is running");

        // not_found / not_dungeon: the target's spawn (the lookup `.go creature id` uses)
        CreatureData const* data = nullptr;
        uint32 dbGuid = 0;
        if (tg.byGuid)
        {
            data = sObjectMgr.GetCreatureData(tg.guid);
            dbGuid = tg.guid;
        }
        else
        {
            FindCreatureData worker(tg.entry, gm);
            sObjectMgr.DoCreatureData(worker);
            if (CreatureDataPair const* pair = worker.GetResult())
            {
                data = &pair->second;
                dbGuid = pair->first;
            }
        }
        if (!data)
            return refuse("not_found", "no spawn for it");
        MapEntry const* mapEntry = sMapStorage.LookupEntry<MapEntry>(data->position.mapId);
        if (!mapEntry || !mapEntry->IsDungeon())
            return refuse("not_dungeon", Str("its spawn is on map %u, which is not an instance or a raid", data->position.mapId));
        s.mapId = data->position.mapId;
        s.x = data->position.x; s.y = data->position.y; s.z = data->position.z; s.o = data->position.o;
        s.targetGuid = dbGuid;
        for (uint32 id : data->creature_id)
            if (id)
                s.targetEntries.insert(id);
        if (tg.entry)
            s.targetEntries.insert(tg.entry);

        // gm_off: step 4 relies on the GM's exemptions, which follow PLAYER_EXTRA_GM_ON
        if (!gm->IsGameMaster())
            return refuse("gm_off", ".gm on first: the transfers rely on the GM's exemptions");

        // no_exit: fresh=1 sends everybody out first
        if (s.fresh && !sObjectMgr.GetGoBackTrigger(s.mapId))
            return refuse("no_exit", Str("map %u has no way out to send the party through", s.mapId));

        // the party: the GM and the online members of his group
        s.party.push_back(s.gm);
        s.members.push_back(s.gm);
        std::vector<Player*> others;
        if (Group* grp = gm->GetGroup())
            for (GroupReference* it = grp->GetFirstMember(); it; it = it->next())
                if (Player* p = it->getSource())
                    if (p != gm && p->IsInWorld())
                    {
                        others.push_back(p);
                        s.members.push_back(p->GetObjectGuid());
                        if (s.partyOn)
                            s.party.push_back(p->GetObjectGuid());
                    }
        s.partyN = uint32(s.party.size());

        if (gm->IsBeingTeleported())
            return refuse("in_transfer", Str("%s is in a teleport", gm->GetName()));
        for (Player* p : others)
            if (p->IsBeingTeleported())
                return refuse("in_transfer", Str("%s is in a teleport", p->GetName()));

        // in_combat
        if (gm->IsInCombat())
            return refuse("in_combat", Str("%s is in combat", gm->GetName()));
        for (Player* p : others)
            if (s.partyOn && p->IsInCombat())
                return refuse("in_combat", Str("%s is in combat", p->GetName()));

        // raid_group: the core's own entry rule (MapManager::CanPlayerEnter), checked early so the scene does not stop half-way
        if (mapEntry->IsRaid() && !sWorld.getConfig(CONFIG_BOOL_INSTANCE_IGNORE_RAID))
            for (Player* p : others)
            {
                if (!s.partyOn || p->IsGameMaster())
                    continue;
                Group* pg = p->GetGroup();
                if (!pg || !pg->isRaidGroup())
                    return refuse("raid_group", Str("%s is not in a raid group, and map %u is a raid", p->GetName(), s.mapId));
            }

        if (!s.fresh)
        {
            // split: a party member inside the map in another instance than the GM's would stay there (a same-map teleport is near)
            uint32 expect = 0;
            if (gm->GetMap()->GetId() == s.mapId)
                expect = gm->GetMap()->GetInstanceId();
            else if (DungeonPersistentState* save = gm->GetBoundInstanceSaveForSelfOrGroup(s.mapId))
                expect = save->GetInstanceId();
            for (Player* p : others)
                if (s.partyOn && p->GetMap() && p->GetMap()->GetId() == s.mapId && p->GetMap()->GetInstanceId() != expect)
                    return refuse("split", Str("%s is in instance %u of map %u, the GM's is %u", p->GetName(), p->GetMap()->GetInstanceId(), s.mapId, expect));
        }
        else
        {
            // stranger: somebody outside the party in the instance the party is bound to, or stands in
            std::set<uint32> insts;
            std::vector<Player*> all(others);
            all.push_back(gm);
            for (Player* p : all)
            {
                if (DungeonPersistentState* save = p->GetBoundInstanceSaveForSelfOrGroup(s.mapId))
                    insts.insert(save->GetInstanceId());
                if (p->GetMap() && p->GetMap()->GetId() == s.mapId)
                    insts.insert(p->GetMap()->GetInstanceId());
            }
            for (uint32 inst : insts)
                if (Map* m = sMapMgr.FindMap(s.mapId, inst))
                    for (auto const& ref : m->GetPlayers())
                    {
                        Player* o = ref.getSource();
                        if (!o || o == gm)
                            continue;
                        if (std::find(s.members.begin(), s.members.end(), o->GetObjectGuid()) == s.members.end())
                            return refuse("stranger", Str("%s, who is not in the party, is in instance %u of map %u", o->GetName(), inst, s.mapId));
                    }
        }

        s.phaseStart = WorldTimer::getMSTime();
        chat.SendSysMessage(Str("trace scene %s | started", s.q.c_str()).c_str());
        ConsoleLine(Str("trace scene %s | started map %u fresh=%u clear=%u party=%u/%u r %g dist %g", s.q.c_str(), s.mapId, s.fresh ? 1u : 0u,
            s.clear ? 1u : 0u, s.partyN, uint32(s.members.size()), double(s.r), double(s.dist)));
        g_scenes.push_back(s);
        return true;
    }

    bool ClearReply(ChatHandler& chat, Player* gm, char* args)
    {
        if (!TestOn())
        {
            chat.SendSysMessage("trace is off");
            return true;
        }
        if (!gm || !gm->IsInWorld() || !gm->GetMap())
        {
            chat.SendSysMessage("trace clear: you are not in a map");
            return false;
        }
        Map* map = gm->GetMap();
        if (!map->IsDungeon())
        {
            chat.SendSysMessage(Str("trace clear | fail not_dungeon: map %u is not an instance or a raid", map->GetId()).c_str());
            return false;
        }

        // [r=<yd>] [<x> <y> [<z>]]
        float r = 60.0f;
        float coords[3] = { gm->GetPositionX(), gm->GetPositionY(), gm->GetPositionZ() };
        uint32 nCoords = 0;
        std::vector<std::string> toks;
        SplitTokens(args, toks);
        for (std::string const& tok : toks)
        {
            std::string v;
            bool ok = true;
            if (KeyValue(tok, "r", v))
                ok = ParseFloat(v, r) && r > 0.0f;
            else if (nCoords < 3)
                ok = ParseFloat(tok, coords[nCoords++]);
            else
                ok = false;
            if (!ok)
            {
                chat.PSendSysMessage("trace clear | fail args: cannot read '%s' (.trace clear [r=<yd>] [<x> <y> [<z>]])", tok.c_str());
                return false;
            }
        }
        if (nCoords == 1)
        {
            chat.SendSysMessage("trace clear | fail args: x needs a y");
            return false;
        }
        if (!MaNGOS::IsValidMapCoord(coords[0], coords[1], coords[2]))
        {
            chat.SendSysMessage("trace clear | fail args: that point is not a valid map coordinate");
            return false;
        }
        r = std::min(r, kRMax);

        ClearRun run;
        run.hostRef = HostRef(gm);
        ClearCounts n;
        MarkTrace(map, gm, "clear");
        DoClear(map, coords[0], coords[1], coords[2], r, run, n);
        MarkTrace(map, gm, "cleared " + std::to_string(n.cleared));

        std::string const line = Str("trace clear | map %u inst %u | %s", map->GetId(), map->GetInstanceId(), ClearText(n, r).c_str());
        chat.SendSysMessage(line.c_str());
        ConsoleLine(line);
        return true;
    }

    bool AtReply(ChatHandler& chat, Player* gm, char* args)
    {
        if (!TestOn())
        {
            chat.SendSysMessage("trace is off");
            return true;
        }
        if (!gm || !gm->IsInWorld() || !gm->GetMap())
        {
            chat.SendSysMessage("trace at: you are not in a map");
            return false;
        }

        // <kind> <n> [dist=<yd>]
        std::vector<std::string> toks;
        SplitTokens(args, toks);
        float dist = 3.0f;
        std::string kind, num;
        for (std::string const& tok : toks)
        {
            std::string v;
            bool ok = true;
            if (KeyValue(tok, "dist", v))
                ok = ParseFloat(v, dist) && dist >= 0.0f;
            else if (kind.empty() && (tok == "creature" || tok == "creature_entry" || tok == "gameobject" || tok == "gameobject_entry"))
                kind = tok;
            else if (!kind.empty() && num.empty() && tok.size() <= 10 && tok.find_first_not_of("0123456789") == std::string::npos)
                num = tok;
            else
                ok = false;
            if (!ok)
            {
                chat.PSendSysMessage("trace at | fail args: cannot read '%s' (.trace at creature|creature_entry|gameobject|gameobject_entry <n> [dist=<yd>])", tok.c_str());
                return false;
            }
        }
        if (kind.empty() || num.empty())
        {
            chat.SendSysMessage("trace at | fail args: a kind and a number are needed (.trace at creature|creature_entry|gameobject|gameobject_entry <n> [dist=<yd>])");
            return false;
        }
        dist = std::min(dist, kDistMax);
        unsigned long long const n64 = strtoull(num.c_str(), nullptr, 10);
        std::string const head = "trace at " + kind + " " + num + " | ";
        if (n64 == 0 || n64 > 0xFFFFFFFFull)
        {
            chat.SendSysMessage((head + "fail not_found").c_str());
            return false;
        }
        uint32 const n = static_cast<uint32>(n64);

        if (gm->IsBeingTeleported())
        {
            chat.SendSysMessage((head + "fail in_transfer").c_str());
            return false;
        }

        Map* map = gm->GetMap();
        bool live = false, dead = false;
        uint32 targetMap = map->GetId();
        float ox = 0, oy = 0, oz = 0, oo = 0;
        ObjectGuid guid;

        // 1. a live object in the GM's own map instance; an entry is searched around the GM in the grids already loaded
        if (kind == "creature" || kind == "creature_entry")
        {
            Creature* c = nullptr;
            if (kind == "creature")
            {
                if (CreatureData const* data = sObjectMgr.GetCreatureData(n))
                {
                    c = map->GetCreature(data->GetObjectGuid(n));
                    if (!c)
                    {
                        guid = data->GetObjectGuid(n);
                        targetMap = data->position.mapId;
                        ox = data->position.x; oy = data->position.y; oz = data->position.z; oo = data->position.o;
                    }
                }
            }
            else
                c = FindByEntry(gm, n);
            if (c)
            {
                live = true;
                dead = !c->IsAlive();
                guid = c->GetObjectGuid();
                ox = c->GetPositionX(); oy = c->GetPositionY(); oz = c->GetPositionZ(); oo = c->GetOrientation();
            }
            else if (kind == "creature_entry")
            {
                // 2. else the DB spawn (the lookup `.go creature id` uses), on this map or on another
                FindCreatureData worker(n, gm);
                sObjectMgr.DoCreatureData(worker);
                if (CreatureDataPair const* pair = worker.GetResult())
                {
                    guid = pair->second.GetObjectGuid(pair->first);
                    targetMap = pair->second.position.mapId;
                    ox = pair->second.position.x; oy = pair->second.position.y; oz = pair->second.position.z; oo = pair->second.position.o;
                }
            }
        }
        else
        {
            GameObject* go = nullptr;
            if (kind == "gameobject")
            {
                if (GameObjectData const* data = sObjectMgr.GetGOData(n))
                {
                    go = map->GetGameObject(ObjectGuid(HIGHGUID_GAMEOBJECT, data->id, n));
                    if (!go)
                    {
                        guid = ObjectGuid(HIGHGUID_GAMEOBJECT, data->id, n);
                        targetMap = data->position.mapId;
                        ox = data->position.x; oy = data->position.y; oz = data->position.z; oo = data->position.o;
                    }
                }
            }
            else
            {
                MaNGOS::NearestGameObjectEntryInObjectRangeCheck check(*gm, n, kSearchRange);
                MaNGOS::GameObjectLastSearcher<MaNGOS::NearestGameObjectEntryInObjectRangeCheck> searcher(go, check);
                Cell::VisitGridObjects(gm, searcher, kSearchRange, true);
            }
            if (go)
            {
                live = true;
                guid = go->GetObjectGuid();
                ox = go->GetPositionX(); oy = go->GetPositionY(); oz = go->GetPositionZ(); oo = go->GetOrientation();
            }
            else if (kind == "gameobject_entry")
            {
                FindGOData worker(n, gm);
                sObjectMgr.DoGOData(worker);
                if (GameObjectDataPair const* pair = worker.GetResult())
                {
                    guid = ObjectGuid(HIGHGUID_GAMEOBJECT, pair->second.id, pair->first);
                    targetMap = pair->second.position.mapId;
                    ox = pair->second.position.x; oy = pair->second.position.y; oz = pair->second.position.z; oo = pair->second.position.o;
                }
            }
        }
        if (guid.IsEmpty())
        {
            chat.SendSysMessage((head + "fail not_found").c_str());
            return false;
        }

        // 4. the spot. Same map: dist yd from the object toward the GM. Another map: along the spawn orientation, as for the spot in front of a boss.
        bool const farMap = targetMap != map->GetId();  // not `far`: MSVC's windef.h defines far as an empty macro
        float dirx, diry;
        if (farMap)
        {
            dirx = cosf(oo);
            diry = sinf(oo);
        }
        else
        {
            dirx = gm->GetPositionX() - ox;
            diry = gm->GetPositionY() - oy;
            float const len = sqrtf(dirx * dirx + diry * diry);
            if (len < 0.1f)
            {
                dirx = cosf(oo);
                diry = sinf(oo);
            }
            else
            {
                dirx /= len;
                diry /= len;
            }
        }
        float sx = ox + dirx * dist, sy = oy + diry * dist, sz = oz;
        float ground = 0.0f;
        if (GroundNear(targetMap, sx, sy, oz, ground))
            sz = ground;
        else
        {
            sx = ox; sy = oy; sz = oz;                          // the height rule failed: the object's own spot
        }
        float const so = atan2f(oy - sy, ox - sx);
        if (!MaNGOS::IsValidMapCoord(sx, sy, sz))
        {
            chat.SendSysMessage((head + "fail not_found").c_str());
            return false;
        }

        if (gm->IsTaxiFlying())
        {
            gm->GetMotionMaster()->MovementExpired();
            gm->GetTaxi().ClearTaxiDestinations();
        }
        if (!gm->TeleportTo(targetMap, sx, sy, sz, so))
        {
            chat.SendSysMessage((head + "fail in_transfer").c_str());
            return false;
        }

        std::string const where = Str("map %u inst %u %s %s guid %s at %.2f %.2f %.2f", targetMap, farMap ? 0u : map->GetInstanceId(), farMap ? "far" : "near",
            live ? "live" : "spawn", GuidText(guid).c_str(), sx, sy, sz);
        std::string const line = dead ? head + "fail dead: the GM was moved to the corpse, " + where : head + "ok " + where;
        chat.SendSysMessage(line.c_str());
        ConsoleLine(line);
        return !dead;
    }

    void LoadD6()
    {
        std::unique_ptr<QueryResult> table(WorldDatabase.Query("SHOW TABLES LIKE 'd6_applied'"));
        if (!table)
            return;
        std::unique_ptr<QueryResult> row(WorldDatabase.Query("SELECT `id`, `rev`, `files`, `applied` FROM `d6_applied` ORDER BY `id` DESC LIMIT 1"));
        if (!row)
            return;
        Field* f = row->Fetch();
        NoteD6(f[0].GetUInt32(), f[1].GetCppString(), f[2].GetInt32(), f[3].GetCppString());
    }
}
