// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 the MCM contributors
/*
 * server trace. See ServerTrace.h.
 */

#include "lab_trace.h"
#include <cstdio>
#include <ctime>
#include <mutex>

#include "Map.h"
#include "Mcm/McmLab.h"
#include "ObjectAccessor.h"
#include "Creature.h"
#include "Unit.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "CreatureEventAI.h"
#include "CreatureAI.h"
#include "CreatureGroups.h"
#include "CreatureLinkingMgr.h"
#include "ScriptMgr.h"
#include "Cell.h"
#include "CellImpl.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Timer.h"
#include <atomic>
#include <memory>
#include <unordered_map>
#include "Log.h"
#include "Config/Config.h"

#include <algorithm>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <list>
#include <system_error>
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
        uint64 const kCapBytes = uint64(512) * 1024 * 1024;     // per file
        size_t const kMaxBuf = 4 * 1024 * 1024;                 // per map between two flushes
        size_t const kLineSize = 4096;
        size_t const kFreeText = 512;                           // free text is cut here before it is escaped
        size_t const kListMax = 32;                             // items per list of the pull line
        float const kPullRadius = 60.0f;
        uint32 const kPullSecondMs = 2000;

        // The registry: the maps that have a buffer or a file. Lock order: g_regLock, then a MapTrace::lock.
        std::mutex g_regLock;
        std::vector<MapTrace*> g_registry;

        // The state of every map, in the trace's own table (nothing of it sits in Map): the creation time, noted by the Map
        // constructor, and the MapTrace, made at the first use. Guarded by g_mapsLock, which is held for the lookup only (never
        // together with g_regLock or a MapTrace::lock); a MapTrace is not moved or freed until its map is destroyed.
        struct MapEntry
        {
            uint32 createMs = 0;
            std::unique_ptr<MapTrace> trace;
        };
        std::mutex g_mapsLock;
        std::unordered_map<Map const*, MapEntry> g_maps;

        // How many trace locks (g_regLock, a MapTrace::lock) the current thread holds or is taking. EmergencyFlush reads it:
        // try_lock on a std::mutex the calling thread already owns is undefined behaviour (MSVC may even report success),
        // so a crash inside a trace critical section skips the flush. A count, not a flag: the locks nest (registry, then map).
        thread_local unsigned t_lockDepth = 0;

        // The only way the trace takes g_regLock or a MapTrace::lock. The depth goes up before the lock is taken and down
        // after it is released, so the crash path never sees a lock held while the depth says no.
        class TraceLockGuard
        {
        public:
            explicit TraceLockGuard(std::mutex& m) : m_mutex(m)
            {
                ++t_lockDepth;
                m_mutex.lock();
            }
            ~TraceLockGuard()
            {
                m_mutex.unlock();
                --t_lockDepth;
            }
            TraceLockGuard(TraceLockGuard const&) = delete;
            TraceLockGuard& operator=(TraceLockGuard const&) = delete;
        private:
            std::mutex& m_mutex;
        };

        // The config: the dir and the boss list. Held for a copy only, never while another lock is taken.
        std::mutex g_cfgLock;
        std::atomic<bool> g_outdoorMaps(true);                  // ServerTrace.OutdoorMaps: continent maps are traced like instances
        std::string g_dir;                                      // with a trailing '/'
        std::unordered_set<uint32> g_bossEntries;

        void GmTime(time_t t, struct tm* out)
        {
#ifdef _WIN32
            gmtime_s(out, &t);
#else
            gmtime_r(&t, out);
#endif
        }

        std::string FileNameOf(MapTrace const* t)
        {
            struct tm tmv;
            memset(&tmv, 0, sizeof(tmv));
            GmTime(t->createTime, &tmv);
            char name[96];
            snprintf(name, sizeof(name), "trace-%u-%u-%04d%02d%02d-%02d%02d%02d.tsv", t->mapId, t->instanceId,
                tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
            return name;
        }

        // Escapes: `\` `\\`, TAB `\t`, CR `\r`, LF `\n`, any other byte below 0x20 `\xHH`
        void EscapeText(char const* in, size_t inMax, char* out, size_t outSize)
        {
            size_t o = 0;
            for (size_t i = 0; i < inMax && in[i]; ++i)
            {
                unsigned char const c = static_cast<unsigned char>(in[i]);
                char tmp[8];
                size_t n;
                if (c == '\\')
                    { tmp[0] = '\\'; tmp[1] = '\\'; n = 2; }
                else if (c == '\t')
                    { tmp[0] = '\\'; tmp[1] = 't'; n = 2; }
                else if (c == '\r')
                    { tmp[0] = '\\'; tmp[1] = 'r'; n = 2; }
                else if (c == '\n')
                    { tmp[0] = '\\'; tmp[1] = 'n'; n = 2; }
                else if (c < 0x20)
                    { snprintf(tmp, sizeof(tmp), "\\x%02X", unsigned(c)); n = 4; }
                else
                    { tmp[0] = static_cast<char>(c); n = 1; }
                if (o + n + 1 > outSize)
                    break;
                memcpy(out + o, tmp, n);
                o += n;
            }
            out[o] = '\0';
        }

        // every creature within `range` of the object (the pull snapshot's search)
        class AllCreaturesInRange
        {
        public:
            AllCreaturesInRange(WorldObject const* object, float range) : m_object(object), m_range(range) {}
            bool operator()(Unit* unit) { return m_object->IsWithinDist(unit, m_range, false); }
        private:
            WorldObject const* m_object;
            float m_range;
        };

        Ref RefOfGuid(ObjectGuid const& guid)
        {
            Ref r;
            if (guid.IsEmpty())
                return r;
            r.has = true;
            r.entry = guid.IsPlayer() ? 0 : guid.GetEntry();
            r.guid = guid.GetRawValue();
            return r;
        }

        // A creature or game object that is not under a player's control
        bool NpcSide(WorldObject const* o)
        {
            if (!o)
                return false;
            if (!o->IsCreature() && !o->IsGameObject())
                return false;
            return !o->IsControlledByPlayer();
        }

        // The trace of a map, or nullptr when the map is not a dungeon and outdoor maps are not traced (ServerTrace.OutdoorMaps)
        MapTrace* Of(Map* m)
        {
            if (!m || (!m->IsDungeon() && !g_outdoorMaps.load()))
                return nullptr;
            MapTrace* t = nullptr;
            uint32 createMs = 0;
            {
                std::lock_guard<std::mutex> g(g_mapsLock);
                MapEntry& e = g_maps[m];            // a map made before the sink was installed: no creation time noted, now is the best there is
                if (!e.createMs)
                    e.createMs = WorldTimer::getMSTime();
                if (!e.trace)
                    e.trace.reset(new MapTrace());
                t = e.trace.get();
                createMs = e.createMs;
            }
            if (!t->inited)
            {
                t->mapId = m->GetId();
                t->instanceId = m->GetInstanceId();
                t->createTime = m->GetCreateTime();
                t->createMs = createMs;
                t->inited = true;
            }
            return t;
        }

        void Register(MapTrace* t)
        {
            TraceLockGuard g(g_regLock);
            if (t->registered)
                return;
            g_registry.push_back(t);
            t->registered = true;
        }

        void Unregister(MapTrace* t)
        {
            TraceLockGuard g(g_regLock);
            g_registry.erase(std::remove(g_registry.begin(), g_registry.end(), t), g_registry.end());
            t->registered = false;
        }

        // ---- the line writer ----

        // "t_map\tt_pull\t" for the line being appended now. Lock held.
        size_t Head(MapTrace* t, char* hdr, size_t size)
        {
            uint32 const now = WorldTimer::getMSTime();
            uint32 const tMap = WorldTimer::getMSTimeDiff(t->createMs, now);
            int n;
            if (t->pullOn)
                n = snprintf(hdr, size, "%u\t%u\t", tMap, WorldTimer::getMSTimeDiff(t->pullStartMs, now));
            else
                n = snprintf(hdr, size, "%u\t\t", tMap);
            return n > 0 ? size_t(n) : 0;
        }

        // Lock held. `body` is "ev\t...\n" (11 fields).
        void AppendLocked(MapTrace* t, char const* body, size_t len)
        {
            // a capped file, or one that did not open, takes nothing more: the lines are only counted (told once, on `close`)
            if (t->capped || t->openFailed || t->buf.size() + len + 40 > kMaxBuf)
            {
                ++t->dropped;
                return;
            }
            if (t->buf.capacity() == 0)
                t->buf.reserve(64 * 1024);
            char hdr[48];
            size_t const h = Head(t, hdr, sizeof(hdr));
            t->buf.append(hdr, h);
            t->buf.append(body, len);
            ++t->written;
        }

        // A line with an event word and the fields a..f only (who and whom empty). `tail` has the 6 fields a..f joined by TABs.
        // Lock held.
        size_t BareLineLocked(MapTrace* t, char* out, size_t size, char const* ev, char const* tail)
        {
            char hdr[48];
            size_t const h = Head(t, hdr, sizeof(hdr));
            int const n = snprintf(out, size, "%s%s\t\t\t\t\t%s\n", hdr, ev, tail);
            (void)h;
            return n > 0 ? size_t(n) : 0;
        }

        // The `on`/`off`/... lines that carry nothing: ev followed by 10 empty fields
        void AppendBareLocked(MapTrace* t, char const* ev, char const* tail)
        {
            char body[160];
            int const n = snprintf(body, sizeof(body), "%s\t\t\t\t\t%s\n", ev, tail);
            if (n > 0)
                AppendLocked(t, body, size_t(n));
        }

        void AppendLine(MapTrace* t, char const* body, size_t len)
        {
            if (!t->registered)
                Register(t);
            TraceLockGuard g(t->lock);
            if (t->wantOn)
            {
                t->wantOn = false;
                AppendBareLocked(t, "on", "\t\t\t\t\t");
            }
            AppendLocked(t, body, len);
        }

        void RefFields(Ref const& r, char* entryOut, char* guidOut)
        {
            entryOut[0] = '\0';
            guidOut[0] = '\0';
            if (!r.has)
                return;
            snprintf(entryOut, 16, "%u", r.entry);
            if (r.guid)
                snprintf(guidOut, 24, "0x%llx", static_cast<unsigned long long>(r.guid));
        }

        // The whole line: ev, who, whom, then the format that makes the fields a..f joined by TABs (fewer than 6 are padded with
        // empty ones). Everything is formatted here, outside every lock; only the append takes the map's lock.
        void Emit(MapTrace* t, char const* ev, Ref const& who, Ref const& whom, char const* tailFmt, ...)
        {
            thread_local char line[kLineSize];
            char we[16], wg[24], me[16], mg[24];
            RefFields(who, we, wg);
            RefFields(whom, me, mg);
            int h = snprintf(line, kLineSize, "%s\t%s\t%s\t%s\t%s\t", ev, we, wg, me, mg);
            if (h < 0)
                return;
            size_t n = size_t(h);
            size_t const reserve = 8;                           // room for the padding tabs and the newline
            if (n + reserve >= kLineSize)
                return;

            va_list ap;
            va_start(ap, tailFmt);
            int const w = vsnprintf(line + n, kLineSize - n - reserve, tailFmt, ap);
            va_end(ap);
            size_t tailLen = 0;
            if (w > 0)
            {
                tailLen = size_t(w);
                if (tailLen >= kLineSize - n - reserve)
                    tailLen = kLineSize - n - reserve - 1;
            }
            size_t tabs = 0;
            for (size_t i = 0; i < tailLen; ++i)
                if (line[n + i] == '\t')
                    ++tabs;
            n += tailLen;
            for (; tabs < 5; ++tabs)
                line[n++] = '\t';
            line[n++] = '\n';
            line[n] = '\0';
            AppendLine(t, line, n);
        }

        // ---- the file ----

        std::string ResolveDir(std::string dir)
        {
            if (dir.empty())
            {
                // Log keeps LogsDir private and has no getter: read it again, the way Log::Initialize does
                std::string logs = sConfig.GetStringDefault("LogsDir", "");
                if (!logs.empty() && logs.back() != '/' && logs.back() != '\\')
                    logs.append("/");
                dir = logs + "trace/";
            }
            else if (dir.back() != '/' && dir.back() != '\\')
                dir.append("/");
            return dir;
        }

        bool EnsureDir(std::string const& dir, std::string* err)
        {
            std::string d = dir;
            while (d.size() > 1 && (d.back() == '/' || d.back() == '\\'))
                d.pop_back();
            std::error_code ec;
            std::filesystem::path const p(d);
            std::filesystem::create_directories(p, ec);
            if (!ec && !std::filesystem::is_directory(p, ec))
                ec = std::make_error_code(std::errc::not_a_directory);
            if (ec)
            {
                if (err)
                    *err = "cannot create the trace dir " + d + ": " + ec.message();
                return false;
            }
            return true;
        }

        // Opens the file (append) and writes lines 1 and 2 when it is new, then the `open` line. Lock held.
        bool OpenFileLocked(MapTrace* t)
        {
            std::string dir;
            {
                std::lock_guard<std::mutex> g(g_cfgLock);
                dir = g_dir;
            }
            std::string const path = dir + FileNameOf(t);
            t->fp = fopen(path.c_str(), "ab");
            if (!t->fp)
            {
                // once: openFailed stops every later flush before it comes back here
                sLog.outError("[trace] cannot open %s, tracing this map stops", path.c_str());
                t->openFailed = true;
                return false;
            }
            fseek(t->fp, 0, SEEK_END);
            long const pos = ftell(t->fp);
            t->bytes = pos > 0 ? uint64(pos) : 0;               // the cap counts the file, also one an earlier on/off left behind
            char text[512];
            if (pos <= 0)
            {
                struct tm tmv;
                memset(&tmv, 0, sizeof(tmv));
                GmTime(t->createTime, &tmv);
                int n = snprintf(text, sizeof(text), "#trace v1\tmap=%u\tinstance=%u\tcreated_utc=%04d-%02d-%02dT%02d:%02d:%02dZ\tcreate_ms=%u\n",
                    t->mapId, t->instanceId, tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour, tmv.tm_min, tmv.tm_sec, t->createMs);
                if (n > 0)
                {
                    fwrite(text, 1, size_t(n), t->fp);
                    t->bytes += uint64(n);
                }
                static char const header[] = "t_map_ms\tt_pull_ms\tev\twho_entry\twho_guid\twhom_entry\twhom_guid\ta\tb\tc\td\te\tf\n";
                fwrite(header, 1, sizeof(header) - 1, t->fp);
                t->bytes += sizeof(header) - 1;
            }
            char tail[64];
            snprintf(tail, sizeof(tail), "v1\t%u\t%u\t\t\t", t->mapId, t->instanceId);
            size_t const n = BareLineLocked(t, text, sizeof(text), "open", tail);
            fwrite(text, 1, n, t->fp);
            t->bytes += n;
            ++t->written;
            return true;
        }

        // Writes the buffer out and flushes the stream. Lock held. After this the bytes are in the OS.
        void FlushLocked(MapTrace* t)
        {
            // A capped file, or one that did not open, gets nothing more -- not even a `drop` line per flush. The lines are
            // counted in AppendLocked and the count is told once, on the `close` line.
            if (t->capped || t->openFailed)
            {
                t->buf.clear();
                return;
            }
            if (t->buf.empty() && t->dropped == t->droppedReported)
                return;
            if (!t->fp && !OpenFileLocked(t))
            {
                t->buf.clear();
                return;
            }

            char text[256];
            if (t->dropped != t->droppedReported)
            {
                char tail[48];
                snprintf(tail, sizeof(tail), "%llu\t\t\t\t\t", static_cast<unsigned long long>(t->dropped - t->droppedReported));
                size_t const n = BareLineLocked(t, text, sizeof(text), "drop", tail);
                fwrite(text, 1, n, t->fp);
                t->bytes += n;
                t->droppedReported = t->dropped;
            }

            if (t->bytes + t->buf.size() > kCapBytes)
            {
                char tail[48];
                snprintf(tail, sizeof(tail), "%llu\t\t\t\t\t", static_cast<unsigned long long>(t->bytes));
                size_t const n = BareLineLocked(t, text, sizeof(text), "cap", tail);
                fwrite(text, 1, n, t->fp);
                t->bytes += n;
                t->capped = true;
                uint64 const lost = uint64(std::count(t->buf.begin(), t->buf.end(), '\n'));   // the lines of this buffer are not written
                t->dropped += lost;
                t->written -= std::min(lost, t->written);
                t->droppedReported = t->dropped;
            }
            else
            {
                fwrite(t->buf.data(), 1, t->buf.size(), t->fp);
                t->bytes += t->buf.size();
            }
            fflush(t->fp);
            t->buf.clear();
        }

        // One line straight into the open file, past the buffer and past the cap: the `off` and `close` lines must reach a
        // capped file too. Lock held; nothing happens when the file is not open.
        void WriteDirectLocked(MapTrace* t, char const* ev, char const* tail)
        {
            if (!t->fp)
                return;
            char text[256];
            size_t const n = BareLineLocked(t, text, sizeof(text), ev, tail);
            if (!n)
                return;
            fwrite(text, 1, n, t->fp);
            t->bytes += n;
            ++t->written;
            fflush(t->fp);
        }

        // ---- boss and pull ----

        bool InList(std::vector<ObjectGuid> const& v, ObjectGuid const& g)
        {
            return std::find(v.begin(), v.end(), g) != v.end();
        }

        void AppendItem(std::string& list, uint32& count, char const* prefix, Creature const* c)
        {
            ++count;
            if (count > kListMax)
                return;
            char item[96];
            snprintf(item, sizeof(item), "%s%u:0x%llx", prefix, c->GetEntry(), static_cast<unsigned long long>(c->GetObjectGuid().GetRawValue()));
            if (!list.empty())
                list.push_back(',');
            list.append(item);
        }

        void CloseList(std::string& list, uint32 count)
        {
            if (count > kListMax)
            {
                char rest[24];
                snprintf(rest, sizeof(rest), ",+%u", count - uint32(kListMax));
                list.append(rest);
            }
        }

        // The creatures within 60 yd that are in combat and hostile to the players, sorted into free trash and the boss's escort
        // returns the free trash count
        uint32 PullSnapshot(MapTrace* t, Creature* boss, Unit* enemy, char const* ev, char const* firstWord)
        {
            Unit* const ref = enemy ? enemy : boss->GetVictim();
            WorldObject* hostileTo = nullptr;
            if (ref)
            {
                Player* const p = ref->GetCharmerOrOwnerPlayerOrPlayerItself();
                hostileTo = p ? static_cast<WorldObject*>(p) : static_cast<WorldObject*>(ref);
            }

            AllCreaturesInRange check(boss, kPullRadius);
            std::list<Creature*> found;
            MaNGOS::CreatureListSearcher<AllCreaturesInRange> searcher(found, check);
            Cell::VisitGridObjects(boss, searcher, kPullRadius);

            std::string freeList, escortList;
            uint32 freeCount = 0, escortCount = 0, total = 0;
            for (Creature* c : found)
            {
                if (c == boss || !c->IsAlive() || !c->IsInCombat() || c->IsControlledByPlayer())
                    continue;
                if (!boss->IsWithinDist(c, kPullRadius, true))      // the search is 2D: another floor is not in this pull
                    continue;
                if (hostileTo && !c->IsHostileTo(hostileTo))
                    continue;
                ++total;

                if (boss->GetCreatureGroup() && c->GetCreatureGroup() == boss->GetCreatureGroup())
                {
                    AppendItem(escortList, escortCount, "grp:", c);
                    continue;
                }
                CreatureLinkingInfo const* info = sCreatureLinkingMgr.GetLinkedTriggerInformation(c);
                if (info && info->masterId == boss->GetEntry())
                {
                    AppendItem(escortList, escortCount, "link:", c);
                    continue;
                }
                if (c->GetOwnerGuid() == boss->GetObjectGuid() || c->GetCreatorGuid() == boss->GetObjectGuid())
                {
                    AppendItem(escortList, escortCount, "own:", c);
                    continue;
                }
                AppendItem(freeList, freeCount, "", c);
            }
            CloseList(freeList, freeCount);
            CloseList(escortList, escortCount);

            Emit(t, ev, MakeRef(boss), MakeRef(enemy), "%u\t%s\t%s\t%u\t%u\t%s", freeCount, freeList.c_str(), escortList.c_str(),
                unsigned(kPullRadius), total, firstWord ? firstWord : "");
            return freeCount;
        }

        // The boss leaves the pull (it died or left combat). The last one out ends the pull clock.
        void PullRemove(MapTrace* t, Creature* c, char const* how)
        {
            ObjectGuid const guid = c->GetObjectGuid();
            if (t->pull2Boss == guid)
                t->pull2Boss.Clear();
            auto const it = std::find(t->bossesInCombat.begin(), t->bossesInCombat.end(), guid);
            if (it == t->bossesInCombat.end())
                return;
            t->bossesInCombat.erase(it);
            if (!t->bossesInCombat.empty() || !t->pullOn)
                return;
            Emit(t, "pull_end", MakeRef(c), Ref(), "%s\t%u", how, WorldTimer::getMSTimeDiff(t->pullStartMs, WorldTimer::getMSTime()));
            t->pullOn = false;
            t->pullStartMs = 0;
            t->pullFirstBoss.Clear();
        }

        char const* AuraModeWord(uint32 mode)
        {
            switch (mode)
            {
                case AURA_REMOVE_BY_DEFAULT:      return "default";
                case AURA_REMOVE_BY_STACK:        return "stack";
                case AURA_REMOVE_BY_CANCEL:       return "cancel";
                case AURA_REMOVE_BY_DISPEL:       return "dispel";
                case AURA_REMOVE_BY_DEATH:        return "death";
                case AURA_REMOVE_BY_SHIELD_BREAK: return "shield_break";
                case AURA_REMOVE_BY_EXPIRE:       return "expire";
                default:                          return "default";
            }
        }

        // The unit target of a spell, resolved by its guid. Spell::m_targets.getUnitTarget() is a raw pointer that only
        // UpdatePointers() refreshes; Spell::cancel() reaches SendCastResult and finish() without it (the core's own comment
        // in cancel() calls it a possible dangling pointer), so the hooks never read it.
        Unit* SpellUnitTarget(Spell const* spell, WorldObject const* caster)
        {
            ObjectGuid const guid = spell->m_targets.getUnitTargetGuid();
            if (guid.IsEmpty() || !caster->IsInWorld())
                return nullptr;
            return ObjectAccessor::GetUnit(*caster, guid);
        }

        // A spell is traced when its caster or its unit target is NPC side; a triggered one only when its caster is
        bool SpellTraced(Spell const* s, WorldObject const* caster, WorldObject const* target)
        {
            if (!s || !caster)
                return false;
            if (s->IsTriggered())
                return NpcSide(caster);
            return NpcSide(caster) || NpcSide(target);
        }

        bool BossOwner(Unit* owner)
        {
            // (~ThreatManager clears the list while its Unit is being destroyed: only a unit in the world is asked)
            return owner && owner->IsInWorld() && owner->IsCreature() && IsBoss(static_cast<Creature*>(owner));
        }
    }

    // ---------------------------------------------------------------------------------------------------------------
    // config and switch

    Ref MakeRef(WorldObject const* obj)
    {
        Ref r;
        if (!obj)
            return r;
        r.has = true;
        r.entry = obj->IsPlayer() ? 0 : obj->GetEntry();
        r.guid = obj->GetObjectGuid().GetRawValue();
        return r;
    }

    uint8 TableOf(char const* name)
    {
        if (!name)
            return 11;
        // 0 is code (built in C++); the script tables follow in this order
        static char const* const names[] =
        {
            "gameobject_scripts", "quest_end_scripts", "quest_start_scripts", "spell_scripts", "generic_scripts", "event_scripts",
            "creature_spells_scripts", "gossip_scripts", "creature_movement_scripts", "creature_ai_scripts"
        };
        for (uint8 i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
            if (strcmp(name, names[i]) == 0)
                return uint8(i + 1);
        return 11;                                              // other
    }

    static char const* TableWord(uint8 table)
    {
        static char const* const words[] =
        {
            "code", "gameobject", "quest_end", "quest_start", "spell", "generic", "event", "creature_spells", "gossip",
            "creature_movement", "eai", "other"
        };
        return table < sizeof(words) / sizeof(words[0]) ? words[table] : "other";
    }

    void Configure(bool on, std::string const& dir, std::string const& bossEntries)
    {
        // A dir is only taken over once it is known to work, when it matters: the conf asks for the trace on, or a trace is
        // running (its maps open files in g_dir later). With the trace off and not asked for, nothing touches the disk;
        // SetOn(true) checks the dir then.
        std::string const newDir = ResolveDir(dir);
        bool dirOk = true;
        if (on || g_on.load(std::memory_order_relaxed))
        {
            std::string e;
            if (!EnsureDir(newDir, &e))
            {
                dirOk = false;
                sLog.outError("[trace] %s, the trace dir stays as it was", e.c_str());
                // a later GM .trace on falls back to the dir kept (the default when none was taken yet): said here, not silently
                std::string kept;
                {
                    std::lock_guard<std::mutex> g(g_cfgLock);
                    kept = g_dir;
                }
                sLog.outError("[trace] a later .trace on uses %s", kept.empty() ? ResolveDir("").c_str() : kept.c_str());
            }
        }
        {
            std::lock_guard<std::mutex> g(g_cfgLock);
            if (dirOk)
                g_dir = newDir;
            g_bossEntries.clear();
            char const* p = bossEntries.c_str();
            while (*p)
            {
                char* end = nullptr;
                unsigned long const v = strtoul(p, &end, 10);
                if (end != p)
                {
                    if (v)
                        g_bossEntries.insert(uint32(v));
                    p = end;
                }
                else
                    ++p;
            }
        }
        // The conf only switches the trace on: a `.reload config` must not undo a `.trace on` made at run time.
        if (on && dirOk)
        {
            std::string err;
            SetOn(true, &err);                                  // SetOn prints its own error
        }
    }

    bool SetOn(bool on, std::string* err)
    {
        if (on)
        {
            std::string dir;
            {
                std::lock_guard<std::mutex> g(g_cfgLock);
                dir = g_dir;
            }
            if (dir.empty())
                dir = ResolveDir("");
            std::string e;
            if (!EnsureDir(dir, &e))
            {
                // g_on stays as it was: a trace that is already on keeps running (its files are open), one that is off stays
                // off. Only the normal on and off paths flip it.
                sLog.outError("[trace] %s", e.c_str());
                if (err)
                    *err = e;
                return false;
            }
            {
                // the dir works: only now does it become the dir (the default one when the conf never named any)
                std::lock_guard<std::mutex> g(g_cfgLock);
                if (g_dir.empty())
                    g_dir = dir;
            }
            if (!g_on.load(std::memory_order_relaxed))
            {
                g_gen.fetch_add(1, std::memory_order_relaxed);      // before the flag: a hook that sees it on sees the new generation
                g_on.store(true, std::memory_order_relaxed);
                sLog.outString("[trace] on, dir %s", dir.c_str());
            }
            return true;
        }

        if (!g_on.exchange(false, std::memory_order_relaxed))
            return true;

        // .trace off writes an `off` line into every open trace, and the file is closed; the next write after a new
        // .trace on starts with an `on` line
        TraceLockGuard rg(g_regLock);
        for (MapTrace* t : g_registry)
        {
            TraceLockGuard g(t->lock);
            // the lines still in the buffer first (this can cap the file, and a capped flush throws the buffer away), then
            // the `off` line straight into the open file, past the buffer and the cap -- the way CloseMap does it
            FlushLocked(t);
            // a capped or failed file counted lines it never wrote: told here once, so the reset below starts even
            if (t->dropped != t->droppedReported)
            {
                char tail[48];
                snprintf(tail, sizeof(tail), "%llu\t\t\t\t\t", static_cast<unsigned long long>(t->dropped - t->droppedReported));
                WriteDirectLocked(t, "drop", tail);
                t->droppedReported = t->dropped;
            }
            WriteDirectLocked(t, "off", "\t\t\t\t\t");
            if (t->fp)
            {
                fclose(t->fp);
                t->fp = nullptr;
            }
            // off -> on is a full reset: the next .trace on opens the file again and may fail or cap again on its own merits
            t->openFailed = false;
            t->capped = false;
            t->registered = false;
            t->wantOn = true;
            t->pullOn = false;
            t->pullStartMs = 0;
            t->pullFirstBoss.Clear();
            t->bossesInCombat.clear();
            t->pull2Boss.Clear();
        }
        g_registry.clear();
        sLog.outString("[trace] off");
        return true;
    }

    std::string Dir()
    {
        std::lock_guard<std::mutex> g(g_cfgLock);
        return g_dir;
    }

    std::string StatusText()
    {
        if (!On())
            return "trace: off";
        size_t maps;
        {
            TraceLockGuard g(g_regLock);
            maps = g_registry.size();
        }
        char text[64];
        snprintf(text, sizeof(text), ", maps traced %u", unsigned(maps));
        return "trace: on, dir " + Dir() + text;
    }

    bool IsBoss(Creature const* c)
    {
        if (!c)
            return false;
        Map* const m = c->FindMap();
        if (!m || (!m->IsDungeon() && !g_outdoorMaps.load()))
            return false;
        if (c->IsPet() || c->IsControlledByPlayer())
            return false;
        if (c->IsWorldBoss() || c->HasStaticFlag(CREATURE_STATIC_FLAG_2_LOCK_TAPPERS_TO_RAID_ON_DEATH))
            return true;
        std::lock_guard<std::mutex> g(g_cfgLock);
        return !g_bossEntries.empty() && g_bossEntries.count(c->GetEntry()) != 0;
    }

    // ---------------------------------------------------------------------------------------------------------------
    // script steps

    void Step(Map* map, Ref const& who, Ref const& whom, ScriptInfo const& script, char const* result, bool queue)
    {
        MapTrace* t = Of(map);
        if (!t)
            return;
        Emit(t, "step", who, whom, "%s\t%u\t%u\t%u\t%s\t%s", TableWord(script.trace_table), script.id, unsigned(script.trace_step),
            script.command, result ? result : "ran", queue ? "queue" : "direct");
    }

    // ---------------------------------------------------------------------------------------------------------------
    // CreatureEventAI

    void EventAI(Creature* c, WorldObject* invoker, CreatureEventAIHolder const& holder, char const* outcome, int chosen, uint8 phaseAtFire)
    {
        MapTrace* t = Of(c->FindMap());
        if (!t)
            return;
        WorldObject* whom = invoker ? invoker : static_cast<WorldObject*>(c->GetVictim());

        CreatureEventAI_Event const& ev = holder.Event;
        std::string ids;
        bool const random = (ev.event_flags & EFLAG_RANDOM_ACTION) != 0;
        for (int i = 0; i < MAX_ACTIONS; ++i)
        {
            ScriptMap const* a = ev.action[i];
            if (!a)
                continue;
            if (random && i != chosen)
                continue;
            char item[24];
            snprintf(item, sizeof(item), "%s%u", random ? "r:" : "", (!a->empty()) ? a->begin()->second.id : 0u);
            if (!ids.empty())
                ids.push_back(',');
            ids.append(item);
        }

        char timeText[16];
        if (holder.Enabled)
            snprintf(timeText, sizeof(timeText), "%u", holder.Time);
        else
            snprintf(timeText, sizeof(timeText), "off");

        Emit(t, "eai", MakeRef(c), MakeRef(whom), "%u\t%u\t%s\t%s\t%u\t%s", ev.event_id, unsigned(ev.event_type), outcome, ids.c_str(),
            unsigned(phaseAtFire), timeText);
    }

    void EventAITimer(Creature* c, uint32 eventId, uint32 ms, bool chain)
    {
        MapTrace* t = Of(c->FindMap());
        if (!t)
            return;
        Emit(t, "eai_timer", MakeRef(c), Ref(), "%u\t%u\t%s", eventId, ms, chain ? "chain" : "set");
    }

    namespace
    {
        // The result word of a cast attempt. Both paths (the AI's DoCastSpellIfCan and Creature::TryToCast) answer with a SpellCastResult.
        std::string CastWord(uint32 code)
        {
            char const* w = nullptr;
            switch (code)
            {
                case SPELL_CAST_OK:                    w = "ok"; break;
                case SPELL_FAILED_SPELL_IN_PROGRESS:   w = "in_progress"; break;
                case SPELL_FAILED_BAD_IMPLICIT_TARGETS: w = "no_target"; break;
                case SPELL_FAILED_OUT_OF_RANGE:        w = "out_of_range"; break;
                case SPELL_FAILED_TOO_CLOSE:           w = "too_close"; break;
                case SPELL_FAILED_LINE_OF_SIGHT:       w = "no_los"; break;
                case SPELL_FAILED_FLEEING:
                case SPELL_FAILED_STUNNED:
                case SPELL_FAILED_CONFUSED:            w = "state"; break;
                case SPELL_FAILED_NO_POWER:            w = "no_power"; break;
                case SPELL_FAILED_AURA_BOUNCED:        w = "aura_present"; break;
                default: break;
            }
            if (w)
                return w;
            char buf[32];
            snprintf(buf, sizeof(buf), "refused:%u", code);
            return buf;
        }
    }

    void CastTry(Creature* c, Unit* target, uint32 spell, char const* path, uint32 code)
    {
        MapTrace* t = Of(c->FindMap());
        if (!t)
            return;
        std::string const word = CastWord(code);
        Emit(t, "cast_try", MakeRef(c), MakeRef(target), "%u\t%s\t%s", spell, path, word.c_str());
    }

    void LabSelector(Unit* source, char const* text)
    {
        if (MapTrace* t = Of(source->FindMap()))
            Emit(t, "lab_selector", MakeRef(source), Ref(), "%s", text);
    }

    void LabSelectorSum(Unit* source, char const* text)
    {
        if (MapTrace* t = Of(source->FindMap()))
            Emit(t, "lab_selector_sum", MakeRef(source), Ref(), "%s", text);
    }

    void Note(Creature* c, char const* word, uint32 a, uint32 b)
    {
        MapTrace* t = Of(c->FindMap());
        if (!t)
            return;
        Emit(t, "note", MakeRef(c), Ref(), "%s	%u	%u", word, a, b);
    }

    void LabWalk(Unit* walker, char const* word, bool moving, uint32 reissues)
    {
        MapTrace* t = Of(walker->FindMap());
        if (!t)
            return;
        Emit(t, "lab_walk", MakeRef(walker), Ref(), "%s\tmoving %u\treissue %u", word, moving ? 1u : 0u, reissues);
    }

    namespace
    {
        struct CastFailRow
        {
            uint32 entry, spell, tries;                     // tries 0 = until cleared
            std::string word;
            uint64 key;                                     // McmLabInstanceKey of the one instance it holds in; 0 = every map
        };
        std::vector<CastFailRow> g_castFail;                // lab only, a handful of rows; instance maps update on their own threads, so g_castFailLock guards it
        std::mutex g_castFailLock;
        std::atomic<uint32> g_castFailCount{ 0 };           // rows in the table: CastFailTake (every creature cast attempt) takes the lock only when there is one

        // The refusal word to the SpellCastResult both cast paths answer with. false for a word no path knows.
        bool CastFailCode(std::string const& w, uint32& code)
        {
            if (w == "out_of_range")  { code = SPELL_FAILED_OUT_OF_RANGE;      return true; }
            if (w == "too_close")     { code = SPELL_FAILED_TOO_CLOSE;         return true; }
            if (w == "no_los")        { code = SPELL_FAILED_LINE_OF_SIGHT;     return true; }
            if (w == "no_power")      { code = SPELL_FAILED_NO_POWER;          return true; }
            if (w == "state")         { code = SPELL_FAILED_STUNNED;           return true; }
            if (w == "in_progress")   { code = SPELL_FAILED_SPELL_IN_PROGRESS; return true; }
            if (w == "aura_present")  { code = SPELL_FAILED_AURA_BOUNCED;      return true; }
            return false;
        }
    }

    bool CastFailSet(uint32 entry, uint32 spell, std::string const& word, uint32 tries, std::string& err, uint64 key)
    {
        uint32 probe = 0;
        if (!CastFailCode(word, probe))
        {
            err = "unknown result word (out_of_range, too_close, no_los, no_power, state, in_progress, aura_present)";
            return false;
        }
        std::lock_guard<std::mutex> guard(g_castFailLock);
        for (CastFailRow& r : g_castFail)
            if (r.entry == entry && r.spell == spell && r.key == key)
            {
                r.word = word;
                r.tries = tries;
                return true;
            }
        g_castFail.push_back(CastFailRow{ entry, spell, tries, word, key });
        g_castFailCount.store(uint32(g_castFail.size()), std::memory_order_relaxed);
        return true;
    }

    // the rows of one scope: key 0 = those that hold in every map, a key = that instance's
    void CastFailClear(uint64 key)
    {
        CastFailDropInstance(key);
    }

    // the instance is gone: the rows that held in it only go with it
    void CastFailDropInstance(uint64 key)
    {
        std::lock_guard<std::mutex> guard(g_castFailLock);
        g_castFail.erase(std::remove_if(g_castFail.begin(), g_castFail.end(), [key](CastFailRow const& r) { return r.key == key; }), g_castFail.end());
        g_castFailCount.store(uint32(g_castFail.size()), std::memory_order_relaxed);
    }

    std::string CastFailList()
    {
        std::lock_guard<std::mutex> guard(g_castFailLock);
        if (g_castFail.empty())
            return "lab castfail: none";
        std::string out = "lab castfail:";
        char buf[96];
        for (CastFailRow const& r : g_castFail)
        {
            snprintf(buf, sizeof(buf), r.key ? " [%u %u %s x%u here %u]" : " [%u %u %s x%u]", r.entry, r.spell, r.word.c_str(), r.tries, uint32(r.key & 0xffffffffu));
            out += buf;
        }
        return out;
    }

    bool CastFailTake(Creature* c, uint32 spell, bool /*ai*/, uint32& code)
    {
        if (!g_castFailCount.load(std::memory_order_relaxed))
            return false;
        std::lock_guard<std::mutex> guard(g_castFailLock);
        if (g_castFail.empty())
            return false;
        uint64 const key = McmLabInstanceKey(c->FindMap());
        // the instance's own rows first, then the ones that hold everywhere
        for (int pass = key ? 0 : 1; pass < 2; ++pass)
            for (size_t i = 0; i < g_castFail.size(); ++i)
            {
                CastFailRow& r = g_castFail[i];
                if (r.entry != c->GetEntry() || r.spell != spell || r.key != (pass ? 0 : key))
                    continue;
                if (!CastFailCode(r.word, code))
                    return false;
                if (MapTrace* t = Of(c->FindMap()))
                    Emit(t, "lab_castfail", MakeRef(c), Ref(), "%u\t%s", spell, r.word.c_str());
                if (r.tries && --r.tries == 0)
                {
                    g_castFail.erase(g_castFail.begin() + i);
                    g_castFailCount.store(uint32(g_castFail.size()), std::memory_order_relaxed);
                }
                return true;
            }
        return false;
    }

    void Phase(Creature* c, uint8 oldPhase, uint8 newPhase, char const* cause)
    {
        MapTrace* t = Of(c->FindMap());
        if (!t)
            return;
        Emit(t, "phase", MakeRef(c), Ref(), "%u\t%u\t%s", unsigned(oldPhase), unsigned(newPhase), cause);
    }

    // ---------------------------------------------------------------------------------------------------------------
    // spells and auras

    void SpellStart(Spell const* spell)
    {
        WorldObject* const caster = spell->GetCaster();
        if (!caster)
            return;
        MapTrace* t = Of(caster->FindMap());
        if (!t)
            return;
        Unit* const target = SpellUnitTarget(spell, caster);
        if (!SpellTraced(spell, caster, target))
            return;
        Emit(t, "spell_start", MakeRef(caster), MakeRef(target), "%u\t%d\t%s", spell->m_spellInfo->Id, spell->GetCastTime(), spell->IsTriggered() ? "1" : "");
    }

    void SpellFail(Spell const* spell, uint32 result)
    {
        WorldObject* const caster = spell->GetCaster();
        if (!caster)
            return;
        MapTrace* t = Of(caster->FindMap());
        if (!t)
            return;
        Unit* const target = SpellUnitTarget(spell, caster);
        if (!SpellTraced(spell, caster, target))
            return;
        Emit(t, "spell_fail", MakeRef(caster), MakeRef(target), "%u\t%u", spell->m_spellInfo->Id, result);
    }

    void SpellGo(Spell const* spell)
    {
        WorldObject* const caster = spell->GetCaster();
        if (!caster)
            return;
        MapTrace* t = Of(caster->FindMap());
        if (!t)
            return;
        Unit* const target = SpellUnitTarget(spell, caster);
        if (!SpellTraced(spell, caster, target))
            return;
        uint32 hit = 0, missed = 0;
        for (auto const& info : spell->m_UniqueTargetInfo)
        {
            if (info.deleted)
                continue;
            if (info.missCondition == SPELL_MISS_NONE)
                ++hit;
            else
                ++missed;
        }
        Emit(t, "spell_go", MakeRef(caster), MakeRef(target), "%u\t%u\t%u", spell->m_spellInfo->Id, hit, missed);
    }

    void SpellHit(Spell const* spell, Unit* unit, uint32 missInfo, uint32 effectMask)
    {
        WorldObject* const caster = spell->GetCaster();
        if (!caster)
            return;
        MapTrace* t = Of(caster->FindMap());
        if (!t)
            return;
        if (!SpellTraced(spell, caster, unit))
            return;
        Emit(t, "spell_hit", MakeRef(caster), MakeRef(unit), "%u\t%u\t%u", spell->m_spellInfo->Id, missInfo, effectMask);
    }

    void SpellEnd(Spell const* spell, char const* word)
    {
        WorldObject* const caster = spell->GetCaster();
        if (!caster)
            return;
        MapTrace* t = Of(caster->FindMap());
        if (!t)
            return;
        Unit* const target = SpellUnitTarget(spell, caster);
        if (!SpellTraced(spell, caster, target))
            return;
        Emit(t, "spell_end", MakeRef(caster), Ref(), "%u\t%s", spell->m_spellInfo->Id, word);
    }

    void AuraAdd(Unit* target, SpellAuraHolder const* holder)
    {
        if (holder->IsPassive() || !target)
            return;
        MapTrace* t = Of(target->FindMap());
        if (!t)
            return;
        Unit* const caster = holder->GetCaster();
        if (!NpcSide(caster) && !NpcSide(target))
            return;
        Emit(t, "aura_add", RefOfGuid(holder->GetCasterGuid()), MakeRef(target), "%u\t%u\t%d\t%s", holder->GetId(), holder->GetStackAmount(),
            holder->GetAuraMaxDuration(), holder->IsPositive() ? "+" : "-");
    }

    void AuraStack(SpellAuraHolder const* holder, uint32 oldStacks, uint32 newStacks)
    {
        if (holder->IsPassive())
            return;
        Unit* const target = holder->GetTarget();
        if (!target)
            return;
        MapTrace* t = Of(target->FindMap());
        if (!t)
            return;
        Unit* const caster = holder->GetCaster();
        if (!NpcSide(caster) && !NpcSide(target))
            return;
        Emit(t, "aura_stack", RefOfGuid(holder->GetCasterGuid()), MakeRef(target), "%u\t%u\t%u", holder->GetId(), oldStacks, newStacks);
    }

    void AuraRemove(Unit* target, SpellAuraHolder const* holder, uint32 mode)
    {
        if (holder->IsPassive() || !target)
            return;
        MapTrace* t = Of(target->FindMap());
        if (!t)
            return;
        Unit* const caster = holder->GetCaster();
        if (!NpcSide(caster) && !NpcSide(target))
            return;
        Emit(t, "aura_remove", RefOfGuid(holder->GetCasterGuid()), MakeRef(target), "%u\t%s\t%u", holder->GetId(), AuraModeWord(mode), holder->GetStackAmount());
    }

    // ---------------------------------------------------------------------------------------------------------------
    // creature state

    void CombatEnter(Creature* c, Unit* enemy)
    {
        if (c->IsControlledByPlayer())
            return;
        MapTrace* t = Of(c->FindMap());
        if (!t)
            return;
        bool const boss = IsBoss(c);
        if (boss)
        {
            // the pull clock starts here, before the creature's aggro events run
            ObjectGuid const guid = c->GetObjectGuid();
            if (!t->pullOn)
            {
                t->pullOn = true;
                t->pullStartMs = WorldTimer::getMSTime();
                t->pullFirstBoss = guid;
                t->bossesInCombat.clear();
            }
            if (!InList(t->bossesInCombat, guid))
                t->bossesInCombat.push_back(guid);
        }
        Emit(t, "combat_enter", MakeRef(c), MakeRef(enemy), "%s", boss ? "boss" : "");
    }

    void Pull(Creature* c, Unit* enemy)
    {
        if (c->IsControlledByPlayer())
            return;
        MapTrace* t = Of(c->FindMap());
        if (!t || !t->pullOn || !IsBoss(c))
            return;
        uint32 const trash = PullSnapshot(t, c, enemy, "pull", t->pullFirstBoss == c->GetObjectGuid() ? "first" : "add");
        // the pull on the console too, for the client's pull shot and a pull wait_for without a fetch
        if (ServerTrace::TestOn())
            sLog.outString("[trace] pull map %u inst %u boss %u trash %u", c->GetMapId(), c->GetInstanceId(), c->GetEntry(), trash);
        t->pull2Boss = c->GetObjectGuid();
        t->pull2AtMs = WorldTimer::getMSTime() + kPullSecondMs;
    }

    void CombatTimer(Unit* u, uint32 ms, bool wasInCombat)
    {
        MapTrace* t = Of(u->FindMap());
        if (!t)
            return;
        Emit(t, "combat_timer", Ref(), MakeRef(u), "%u\t%u", ms, wasInCombat ? 1u : 0u);
    }

    void CombatLeave(Unit* u)
    {
        Creature* const c = u->ToCreature();
        if (!c || c->IsControlledByPlayer())
            return;
        MapTrace* t = Of(c->FindMap());
        if (!t)
            return;
        bool const boss = IsBoss(c);
        Emit(t, "combat_leave", MakeRef(c), Ref(), "%s", boss ? "boss" : "");
        if (boss)
            PullRemove(t, c, "left");
    }

    void Evade(Unit const* u, char const* reason)
    {
        Creature const* const c = u->ToCreature();
        if (!c || c->IsControlledByPlayer())
            return;
        MapTrace* t = Of(c->FindMap());
        if (!t)
            return;
        Emit(t, "evade", MakeRef(c), Ref(), "%s", reason);
    }

    void Died(Creature* c)
    {
        if (c->IsControlledByPlayer())
            return;
        MapTrace* t = Of(c->FindMap());
        if (!t)
            return;
        bool const boss = IsBoss(c);
        Emit(t, "died", MakeRef(c), Ref(), "%s", boss ? "boss" : "");
        if (boss)
            PullRemove(t, c, "died");
    }

    // A creature leaves the map (despawn, unsummon, grid unload) without ClearInCombat or JUST_DIED: when it is in the open
    // pull, it leaves it, and the last one out ends the pull clock.
    void Despawn(Creature* c)
    {
        MapTrace* t = Of(c->FindMap());
        if (!t || !t->pullOn)
            return;
        PullRemove(t, c, "despawn");
    }

    // ---------------------------------------------------------------------------------------------------------------
    // boss threat

    void ThreatAdd(Unit* owner, Unit* victim, float threat)
    {
        if (!BossOwner(owner))
            return;
        MapTrace* t = Of(owner->FindMap());
        if (!t)
            return;
        Emit(t, "threat_add", MakeRef(owner), MakeRef(victim), "%.0f", double(threat));
    }

    void ThreatStatus(Unit* owner, ObjectGuid const& victim, float threat, bool online)
    {
        if (!BossOwner(owner))
            return;
        MapTrace* t = Of(owner->FindMap());
        if (!t)
            return;
        Emit(t, online ? "threat_online" : "threat_offline", MakeRef(owner), RefOfGuid(victim), "%.0f", double(threat));
    }

    void ThreatRemove(Unit* owner, ObjectGuid const& victim, float threat)
    {
        if (!BossOwner(owner))
            return;
        MapTrace* t = Of(owner->FindMap());
        if (!t)
            return;
        Emit(t, "threat_remove", MakeRef(owner), RefOfGuid(victim), "%.0f", double(threat));
    }

    void ThreatClear(Unit* owner, uint32 refs)
    {
        if (!BossOwner(owner))
            return;
        MapTrace* t = Of(owner->FindMap());
        if (!t)
            return;
        Emit(t, "threat_clear", MakeRef(owner), Ref(), "%u", refs);
    }

    void ThreatTop(Unit* owner, ObjectGuid const& newTop, float threat, ObjectGuid const& oldTop)
    {
        if (!BossOwner(owner))
            return;
        MapTrace* t = Of(owner->FindMap());
        if (!t)
            return;
        char old[24];
        old[0] = '\0';
        if (!oldTop.IsEmpty())
            snprintf(old, sizeof(old), "0x%llx", static_cast<unsigned long long>(oldTop.GetRawValue()));
        Emit(t, "threat_top", MakeRef(owner), RefOfGuid(newTop), "%.0f\t%s", double(threat), old);
    }

    // ---------------------------------------------------------------------------------------------------------------
    // .trace mark

    MarkResult Mark(Map* map, Player* gm, Unit* selection, std::string const& text, std::string& fileOrReason)
    {
        if (!On())
            return MARK_OFF;
        MapTrace* t = Of(map);
        if (!t)
            return MARK_NOT_TRACED;

        char esc[kFreeText * 4 + 1];
        EscapeText(text.c_str(), kFreeText, esc, sizeof(esc));
        Emit(t, "mark", MakeRef(gm), MakeRef(selection), "%s", esc);
        {
            TraceLockGuard g(t->lock);
            FlushLocked(t);                                     // so the file exists and the line is on disk
            // the mark is only on disk when the file is open and takes lines: a failed or capped file must not answer OK
            if (t->openFailed)
                fileOrReason = "the trace file could not be opened";
            else if (t->capped)
                fileOrReason = "the trace file reached its size cap";
            else if (!t->fp)
                fileOrReason = "the trace file is not open";
            else
                fileOrReason.clear();
        }
        if (!fileOrReason.empty())
            return MARK_FAILED;
        fileOrReason = FileNameOf(t);
        return MARK_OK;
    }

    // ---------------------------------------------------------------------------------------------------------------
    // flush and close

    void FlushMap(Map* m)
    {
        MapTrace* t = Of(m);
        if (!t)
            return;

        // the second snapshot of a pull
        if (!t->pull2Boss.IsEmpty() && int32(WorldTimer::getMSTime() - t->pull2AtMs) >= 0)
        {
            ObjectGuid const guid = t->pull2Boss;
            t->pull2Boss.Clear();
            Creature* const boss = m->GetCreature(guid);
            if (boss && boss->IsAlive() && boss->IsInCombat())
                PullSnapshot(t, boss, nullptr, "pull_2s", nullptr);
        }

        // a map that wrote nothing since the last .trace on is in no registry: no file is opened for it (the next .trace off
        // and CloseMap would never close it)
        if (!t->registered)
            return;
        TraceLockGuard g(t->lock);
        FlushLocked(t);
    }

    void CloseMap(Map* m)
    {
        MapTrace* t = nullptr;
        {
            std::lock_guard<std::mutex> g(g_mapsLock);
            auto it = g_maps.find(m);
            if (it != g_maps.end())
                t = it->second.trace.get();
        }
        if (!t || !t->inited || !t->registered)
            return;
        {
            TraceLockGuard g(t->lock);
            FlushLocked(t);                                     // the lines still in the buffer first (this can cap the file)
            // the `close` line goes straight into the file: a capped file takes nothing from the buffer, but it gets this line,
            // which also tells the dropped lines once
            char tail[64];
            snprintf(tail, sizeof(tail), "%llu\t%llu\t\t\t\t", static_cast<unsigned long long>(t->written + 1), static_cast<unsigned long long>(t->dropped));
            WriteDirectLocked(t, "close", tail);
            if (t->fp)
            {
                fclose(t->fp);
                t->fp = nullptr;
            }
        }
        Unregister(t);
    }

    MapTrace* FindMapTrace(Map const* m)
    {
        std::lock_guard<std::mutex> g(g_mapsLock);
        auto it = g_maps.find(m);
        return it == g_maps.end() ? nullptr : it->second.trace.get();
    }

    void OnMapCreated(Map* m)
    {
        std::lock_guard<std::mutex> g(g_mapsLock);
        g_maps[m].createMs = WorldTimer::getMSTime();
    }

    // The map's file closes (the last lines were written by the units UnloadAll removed), then the table forgets it.
    void OnMapDestroyed(Map* m)
    {
        CloseMap(m);
        std::unique_ptr<MapTrace> gone;
        {
            std::lock_guard<std::mutex> g(g_mapsLock);
            auto it = g_maps.find(m);
            if (it != g_maps.end())
            {
                gone = std::move(it->second.trace);
                g_maps.erase(it);
            }
        }
    }

    // Best effort, from the SIGSEGV handler: never blocks, never allocates.
    void EmergencyFlush()
    {
        // The handler runs on the thread that crashed, and that thread may own the registry lock or a map's lock right now.
        // These mutexes are not recursive: try_lock on one the calling thread owns is undefined behaviour (it may even
        // "succeed" on MSVC), so t_lockDepth is checked first and the whole flush is skipped when this thread is inside a
        // trace critical section -- its lines are lost with the crash. A lock another thread holds is fine to try_lock:
        // we cannot get it, skip it, and never block.
        if (t_lockDepth != 0)
            return;
        if (!g_regLock.try_lock())
            return;
        for (MapTrace* t : g_registry)
        {
            if (!t->lock.try_lock())
                continue;
            if (t->fp && !t->capped && !t->buf.empty())
            {
                fwrite(t->buf.data(), 1, t->buf.size(), t->fp);
                fflush(t->fp);
                t->bytes += t->buf.size();
                t->buf.clear();                                 // written: a later flush (the process may live on) must not repeat the lines
            }
            t->lock.unlock();
        }
        g_regLock.unlock();
    }
}

// The lab implements the sink seam by forwarding to its own functions above . Installed by Install().
namespace
{
    struct LabTraceSink final : ServerTrace::ITraceSink
    {
        ServerTrace::Ref MakeRef(WorldObject const* obj) override { return LabTrace::MakeRef(obj); }
        uint8 TableOf(char const* tablename) override { return LabTrace::TableOf(tablename); }
        void Step(Map* map, ServerTrace::Ref const& who, ServerTrace::Ref const& whom, ScriptInfo const& script, char const* result, bool queue) override { LabTrace::Step(map, who, whom, script, result, queue); }
        void EventAI(Creature* c, WorldObject* invoker, CreatureEventAIHolder const& holder, char const* outcome, int chosen, uint8 phaseAtFire) override { LabTrace::EventAI(c, invoker, holder, outcome, chosen, phaseAtFire); }
        void EventAITimer(Creature* c, uint32 eventId, uint32 ms, bool chain) override { LabTrace::EventAITimer(c, eventId, ms, chain); }
        void Phase(Creature* c, uint8 oldPhase, uint8 newPhase, char const* cause) override { LabTrace::Phase(c, oldPhase, newPhase, cause); }
        void CastTry(Creature* c, Unit* target, uint32 spell, char const* path, uint32 code) override { LabTrace::CastTry(c, target, spell, path, code); }
        bool CastFailTake(Creature* c, uint32 spell, bool ai, uint32& code) override { return LabTrace::CastFailTake(c, spell, ai, code); }
        void Note(Creature* c, char const* word, uint32 a, uint32 b) override { LabTrace::Note(c, word, a, b); }
        void SpellStart(Spell const* spell) override { LabTrace::SpellStart(spell); }
        void SpellFail(Spell const* spell, uint32 result) override { LabTrace::SpellFail(spell, result); }
        void SpellGo(Spell const* spell) override { LabTrace::SpellGo(spell); }
        void SpellHit(Spell const* spell, Unit* unit, uint32 missInfo, uint32 effectMask) override { LabTrace::SpellHit(spell, unit, missInfo, effectMask); }
        void SpellEnd(Spell const* spell, char const* word) override { LabTrace::SpellEnd(spell, word); }
        void AuraAdd(Unit* target, SpellAuraHolder const* holder) override { LabTrace::AuraAdd(target, holder); }
        void AuraStack(SpellAuraHolder const* holder, uint32 oldStacks, uint32 newStacks) override { LabTrace::AuraStack(holder, oldStacks, newStacks); }
        void AuraRemove(Unit* target, SpellAuraHolder const* holder, uint32 mode) override { LabTrace::AuraRemove(target, holder, mode); }
        void CombatEnter(Creature* c, Unit* enemy) override { LabTrace::CombatEnter(c, enemy); }
        void Pull(Creature* c, Unit* enemy) override { LabTrace::Pull(c, enemy); }
        void CombatLeave(Unit* u) override { LabTrace::CombatLeave(u); }
        void CombatTimer(Unit* u, uint32 ms, bool wasInCombat) override { LabTrace::CombatTimer(u, ms, wasInCombat); }
        void Evade(Unit const* u, char const* reason) override { LabTrace::Evade(u, reason); }
        void Died(Creature* c) override { LabTrace::Died(c); }
        void Despawn(Creature* c) override { LabTrace::Despawn(c); }
        void ThreatAdd(Unit* owner, Unit* victim, float threat) override { LabTrace::ThreatAdd(owner, victim, threat); }
        void ThreatStatus(Unit* owner, ObjectGuid const& victim, float threat, bool online) override { LabTrace::ThreatStatus(owner, victim, threat, online); }
        void ThreatRemove(Unit* owner, ObjectGuid const& victim, float threat) override { LabTrace::ThreatRemove(owner, victim, threat); }
        void ThreatClear(Unit* owner, uint32 refs) override { LabTrace::ThreatClear(owner, refs); }
        void ThreatTop(Unit* owner, ObjectGuid const& newTop, float threat, ObjectGuid const& oldTop) override { LabTrace::ThreatTop(owner, newTop, threat, oldTop); }
        void FlushMap(Map* m) override { LabTrace::FlushMap(m); }
        void CloseMap(Map* m) override { LabTrace::CloseMap(m); }
        void MapCreated(Map* m) override { LabTrace::OnMapCreated(m); }
        void MapDestroyed(Map* m) override { LabTrace::OnMapDestroyed(m); }
        void EmergencyFlush() override { LabTrace::EmergencyFlush(); }
        void OnConfig() override { LabTrace::OnConfig(); }
        void NoteD6(uint32 id, std::string const& rev, int32 files, std::string const& applied) override { LabTrace::NoteD6(id, rev, files, applied); }
        void TestTick(uint32 diff) override { LabTrace::TestTick(diff); }
        void NoteModules(char const* built, char const* dynamic, std::vector<std::string> const& loaded) override { LabTrace::NoteModules(built, dynamic, loaded); }
        void NoteKill(Creature const* victim) override { LabTrace::NoteKill(victim); }
        void NoteNewInstance(uint32 mapId, uint32 instanceId) override { LabTrace::NoteNewInstance(mapId, instanceId); }
    };
    LabTraceSink s_labTraceSink;
}

namespace LabTrace
{
    void OnConfig()
    {
        bool const on = sConfig.GetBoolDefault("ServerTrace.Enable", false);
        g_outdoorMaps.store(sConfig.GetBoolDefault("ServerTrace.OutdoorMaps", true));
        Configure(on, sConfig.GetStringDefault("ServerTrace.Dir", ""), sConfig.GetStringDefault("ServerTrace.BossEntries", ""));
        ConfigureTest(on);
    }

    void Install()
    {
        ServerTrace::SetSink(&s_labTraceSink);
        OnConfig();
    }
}
