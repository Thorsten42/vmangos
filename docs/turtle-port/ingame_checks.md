# In-game checks for agents

Changes on `tortoise-1181` that are live but were never (fully) seen in game,
written so that an AI agent can check them on a test realm. Each check has an
id, what to do and what to look for. State: 2026-12-21.

A check counts as done only with evidence: a log line, a value read from the
game's UI or a screenshot. "The data looks right" is not a check; that part
was already done.

## What you need

- **A realm built from this branch**, on a machine you control
  ([README](../../README.md), "Building and running"). Never run checks on a
  realm other people play on.
- **A test account of its own** with the top GM level and one character. A
  login kicks whoever holds the account, so never use a player's.
- **The 1.18.1 client's files** (the install folder with `Data/`).
- **benilla**, a from-scratch 1.12.1 client that can be driven by environment
  variables without a person: fork
  [Thorsten42/benilla](https://github.com/Thorsten42/benilla), branch
  `tortoise_version` (the branch that speaks the 1.18.1 protocol). Its
  `docs/CONTRIBUTING.md`, "Running it unattended", and `docs/METHOD.md`,
  "The local server", are the full reference; the part needed here follows.

## Driving benilla

Build once (`cargo build --release -p benilla`, needs a display to run), link
the client install as `WoW` at the repo root (or set `WOW_DATA` to its `Data`
folder), then start one run per check from the repo root:

```bash
WOW_HOST=127.0.0.1:3724 WOW_USER=<account> WOW_PASS=<password> WOW_CHAR=<character> \
WOW_UNATTENDED=1 WOW_NOSOUND=1 \
WOW_PROBE_CHAT=".server info" \
WOW_PROBE_LUA='ProbeLog("level="..UnitLevel("player").." zone="..GetRealZoneText())' \
WOW_LIVE_SHOT=/tmp/check.png WOW_LIVE_SHOT_AT=20 \
WOW_PROBE_EXIT_AT=30 \
target/release/benilla > /tmp/check.log 2>&1
```

| Variable | What it does |
| --- | --- |
| `WOW_USER`, `WOW_PASS`, `WOW_CHAR` | The test account and its character; without them the client waits at the login screen. Keep the password out of logs and reports |
| `WOW_UNATTENDED=1`, `WOW_NOSOUND=1` | Declares a scripted run: own state folder, no dialogs, non-zero exit on a failed login, no sound |
| `WOW_PROBE_CHAT="<line>[;<line>...]"` | Types the lines into chat once in the world, from `WOW_PROBE_CHAT_AT` seconds (default 8), `WOW_PROBE_CHAT_EVERY` seconds apart. GM commands go here. Replies are logged as `net: server says` |
| `WOW_PROBE_LUA="<chunk>"` | Runs Lua in the live UI at `WOW_PROBE_LUA_AT` seconds (default 10). `ProbeLog(text)` writes a `probe-log:` line. The game's whole 1.12 Lua API is there (quest log, gossip, trainer, target, buffs) |
| `WOW_LIVE_SHOT=<png>` | One screenshot at `WOW_LIVE_SHOT_AT` seconds (default 12) |
| `WOW_PROBE_EXIT_AT=<seconds>` | Ends the run |

Read the result with
`grep -E "probe-log:|server says|probe-chat:" /tmp/check.log`.

Notes:

- Order the timers: commands first, Lua some seconds later, the screenshot
  after that, the exit last. A teleport needs a few seconds before the next
  step sees the new place.
- One run does one thing. For a sequence that depends on answers (accept,
  then hand in), use several runs; the character keeps its state.
- Useful GM commands of this core: `.go creature <guid>`, `.go xyz x y z map`,
  `.tele <name>`, `.lookup creature|quest|item <text>`, `.list creature
  <entry>`, `.npc info` (on the target), `.quest add|complete|remove <id>`,
  `.additem <id> [count]`, `.levelup [n]`, `.learn <spell>`, `.cast <spell>`,
  `.cheat god on`. `.help <command>` prints the syntax.
- To talk to an NPC from Lua: `TargetByName("<name>", true)`, then
  `InteractUnit("target")` (the fork's ClassicAPI layer), then read
  `GetGossipOptions()`, `GetGossipAvailableQuests()`,
  `GetNumTrainerServices()` and `GetTrainerServiceInfo(i)` a second or two
  later (a second `WOW_PROBE_LUA` run, or an `OnUpdate` timer in the chunk).
- After each check read the server's `DBErrors.log` and the `ERROR` lines of
  `Server.log`. A line that the start alone did not give belongs in the
  report.
- Fights by GM command are fine on a test realm: `.cheat god on` keeps the
  character alive, `.damage <amount>` hits the target, `.die` kills it,
  `.respawn` brings the creatures around back. This shows that a scene or a
  drop works, not how a fight feels to a player; the checks under "Checks
  that need real play" stay open until a person has played them.
- A second group member without a second client: `.bot hire <class>
  [level=<n>]` (the TortoiseBots module) hires a companion into the party.
- Two clients: start two runs with two test accounts at the same time. Each
  unattended run keeps its own state folder, so they do not disturb each
  other. Set the timers so that one side acts first and the other reads the
  result some seconds later.
- A battleground alone: `WOW_PROBE_BG=wsg|ab|av` queues at the battlemaster,
  accepts the invite, enters and logs a census from inside. It switches the
  realm's battleground test mode (`.debug bg`) on and back off, which is
  announced to everyone online.

## Reporting

The report is read by another agent that fixes what you found, and it cannot
ask you back. It has to be able to reproduce every result from the report
alone. Give it to the person who pointed you here, as one text or Markdown
file; the fork takes no issues.

### Head of the report

Once, at the top:

- **Realm:** the core revision that `.server info` prints, the branch
  commit it was built from if you know it, and the date of the world dump
  or the newest applied migration (`SELECT MAX(id) FROM migrations` in the
  world database).
- **Local differences:** your own commits, modules built in, changed
  settings in `mangosd.conf`. Say "none" if there are none.
- **Client:** benilla's build line from its log (`benilla build ...`), and
  which client patches or HD packs the install has.
- **Baseline:** the lines of `DBErrors.log` and the `ERROR` lines of
  `Server.log` after a fresh start, before any check, or their count if
  they are the known ones.
- **Date** of the run.

### One entry per check

| Field | What to write |
| --- | --- |
| Id | The check's id from this file (`T1`). For something that is not on the list, `NEW` and a short title |
| Result | `ok`, `differs`, `partly` (say which part was not done) or `not possible` (say why) |
| Character | Race, class, level, faction; relevant state such as quests done, skill values, group members. Never the account name or password |
| Steps | The exact commands and Lua chunks, in order, with their timers: the run's command line without the credentials is best |
| Expected | What this file says, or what you expected and why |
| Seen | The values as read, not a summary: the `probe-log:` and `server says` lines, copied |
| Ids | Every creature, object, quest, item and spell involved, with its entry id and, for a spawn, its guid and position (`.npc info`, `.gobject target`) and the map |
| Server log | New lines in `DBErrors.log` and new `ERROR` lines in `Server.log` since the baseline, copied, or "none" |
| Evidence | The screenshot file, the log file |
| Repeats | How often you tried and how often it happened (`3 of 3`). For chances: the number of tries and hits |

For a `differs` entry add:

- **What the original does**, if you know it, and from where (a video, a
  database site, the Tortoise core's code or data, your own memory). Say
  plainly when you do not know: a guess labelled as a guess is useful, a
  guess written as a fact is not.
- **Whether it comes from this port.** If you can, try the same on a plain
  VMaNGOS realm or on a TortoiseWoW realm and say which of them shows it
  too.
- **Your reading of the cause**, separate from what you saw, and marked as
  yours.

### Example

```
Id: T1 (Horsekeeper Geringt)
Result: differs
Character: human warrior 40, Alliance
Steps: WOW_PROBE_CHAT=".go creature 2571234" WOW_PROBE_LUA_AT=16
  WOW_PROBE_LUA='TargetByName("Horsekeeper Geringt",true) InteractUnit("target")'
  second run, WOW_PROBE_LUA='ProbeLog("n="..GetNumTrainerServices())'
Expected: a trainer window with horse riding
Seen: probe-log: n=0
  net: server says - Horsekeeper Geringt has nothing to teach you
Ids: creature 61234 (guid 2571234, map 0, -8870.1 652.3 96.2), spell 33388
Server log: none new
Evidence: t1-geringt.png, t1-geringt.log
Repeats: 2 of 2; a level 40 dwarf gets the same
Original: unknown
Port or not: not tried elsewhere
My reading: npc_trainer has no row for entry 61234 (guess, not queried)
```

### What makes a report hard to use

- "Works" or "broken" without the values that were read.
- Names without ids: several NPCs and quests share a name.
- Several checks in one entry, or one check spread over the report.
- A result from a realm with local changes that the head does not name.
- Fixes applied on the way without saying so. Report first; if you changed
  data or code to go on, list each change.
- Private data: account names, passwords, e-mail addresses, IP addresses,
  other players' character names. Leave them out of logs and screenshots.

## Checks an agent can do alone

| Id | What changed | Do | Expect |
| --- | --- | --- | --- |
| T1 | Nine trainers got their trainer flag and lists back: Ragnaz, Mhulf Nighthorn, Ornak Starstrider, Sprite of Aessina, Ortak Runetotem, Elder Krasheen, Horsekeeper Geringt, Twinkie Boomstick, Mayten Boomrifle | Go to each, interact, list the trainer services | A trainer window with a sensible list for the NPC's class or skill; Geringt teaches horse riding, Mayten Boomrifle Mail |
| T2 | Stable masters Leander Hering (Northwind), Farwyn Barleynight (Grim Reaches), Badel Wildlance and Hula Swiftmane (Moonwhisper Coast) got the stable master flag | With a hunter character and a pet, interact | The stable window opens; a pet can be stabled and taken back |
| S1 | 91 Loch Modan spawns restored from VMaNGOS's data | Visit Ironband's Excavation Site, the island in the Loch and the Silver Stream Mine; screenshot each | Populated; nothing stands inside the 1.18.1 models there; four troggs and kobolds patrol |
| S2 | Zalsu the Wanderer (Tanaris), the Withered Cross (Elwynn, west of the Fargodeep Mine), Moonfeather (Thalassian Highlands, a pool of two points) | Go to each | Zalsu gives and takes The Farraki Ancient; the cross takes After All This Time and stands on a grave, not beside one; only one Moonfeather exists at a time |
| S3 | Blasted Lands: 15 creatures with new guids; Westfall tin veins (pool moved) | Visit | Creatures stand and behave normally; tin veins spawn in Westfall |
| S4 | Continent instance borders for Tortoise's zones | Cross into Balor and Windhorn Caverns and across the middle of the Eastern Kingdoms | No loading gaps, creatures on the far side visible |
| S5 | Stormwind City Guard 79859 has a waypoint on the edge of the gate's deck (it cut through the stone there at the start of its descent to the lake) | `.go xyz -9022 446 90.5`, select the guard that walks down the stone slope beside the gate and repeat `.gps` over two patrol loops (3 minutes each), or take shots with `WOW_SHOT_REQUIRE="Stormwind City Guard"` | `Z` stays within 0.3 of `FloorZ` on the whole patrol; in the shots its feet are on the stone where the level deck ends, and it does not stop at that point |
| S6 | The dry shore beside deep water has a navmesh (it was cut out with the whole map chunk, so creatures there did not move in a fight). Needs game data extracted with a generator that has the commit "MoveMapGen: the shore of deep water keeps its navmesh" | `.go xyz 6836.3 -1958.3 551.2 1` (Felwood, the furbolg camp on the lake's shore), GM mode off, `.cheat god on`, select a Deadwood Den Watcher about 30 yards away, `.mmap path`, then `.damage 1` and repeat `.gps` | The path is type 1, not 8; the furbolg runs up and attacks instead of standing still |
| S7 | The eight permanent Flares of Justice outside Stormwind's gate are gone | Teleport away and back to `.go xyz -9085 420 94 0`, screenshot within two seconds of arriving, facing southwest | No blue-white flash with a ring on the road; during Stormwind Rendezvous (6402) Squire Rowe's flare still goes off there |
| S8 | A creature comes to a player who stands on the edge of the walkable area (it stood still and gave up, although it had a path) | `.go xyz -7537.2 964.7 49.4 0` (Northwind stadium), select guard 2584826, `.gm off`, `.damage 5`, then `.gps` on it every second | The guard runs the 41 yards and attacks |
| S9 | Narrow passages across a line between two sub tiles of the navmesh are open (stairs, doorways and ramps ended there, and creatures behind them did not move in a fight). Needs game data extracted with a generator that has the commit "MoveMapGen: narrow passages across a sub tile line stay open" | `.gm on`, `.go xyz -10411.7 421.2 40.2 0` (the crypt at Raven Hill), select Skeletal Raider 5093, `.mmap path`; the same at `.go xyz 398.7 -4589.6 75.1 1` (Razor Hill, the tower path) with Razor Hill Grunt 7297 | The path is type 1 both times, not 4 |
| S10 | A creature's summon whose spell has no radius stands beside its owner, not inside it (spell 33399, the Frostmane Tamers' bears) | Start outside the instance, then `.go xyz -7506 -3408 201 822` (Frostmane Hollow); `.gps` with each of the two standing tamers (guids 2596382, 2596383) and then with its Tamed Ice Claw Bear selected; screenshot | Each bear is about 3.5 yards to the left of its tamer |
| S11 | Creatures of the 1.18.1 world that have mana on TortoiseWoW have it here too (276, class 2 instead of 1) | `.gm on`, start outside the instance, then `.go creature 2596345` (Hailar the Frigid 63130 in Frostmane Hollow), select it, `.unit statinfo`; `.cast 10876 triggered` (Mana Burn), `.unit statinfo` again | Power type 0, Max Mana 1187, Max Health 2791; the mana is lower after the burn |
| S12 | The Stockade jailbreak in Stormwind brings 7 rioters, not 14 | Stay near Warden Thelwater (`.go creature 89325`) until his event starts, 30 minutes after the area loads; count the Defias rioters (5043) | 7 appear, and those nobody fights are gone 20 seconds later |
| S13 | Enticing Negolash (619) lays the feast out on the Ruined Lifeboat | `.gm on`, `.go xyz -14650 150 6 0`, `.quest add 619`, `.quest complete 619`, hand in at the lifeboat, then `.gm off` (a GM also sees objects that are not spawned); screenshot | Buzzard wings, bread and wine (20 objects) on the boat for two minutes, and Negolash comes and speaks of a feast |
| S14 | With group loot, a corpse stops sparkling for a player who has nothing left in it; with the TortoiseBots module and `AiPlayerbot.HireLoot = 0`, a hired companion keeps no loot turn | Two characters in a group, a creature that drops a green and a white item; kill it several times and roll on the green one. Then the same alone with a hired companion | On the other player's turn the lootable bit of `UNIT_DYNAMIC_FLAGS` goes out when the roll ends; with the companion, the white item is in the window at every kill, and an emptied corpse can be skinned |
| S15 | 476 goods at 164 vendors are for sale again | In the Winter Veil Vale (map 813) list the goods of Rosemary Riley (`.go creature 2573516`), Vesstra Nightbreath (2573538), Bomarn Fireaxe (2573518) and Min'tu (2573542); any innkeeper during Love is in the Air | 10, 5, 4 and 1 goods; the innkeepers' Valentine goods only while that event runs |
| S16 | Frosty (50661) stands in seven cities at Winter Veil and leads into the Winter Veil Vale | `.event start 2` when Winter Veil is off; `.go creature 2598105` (Stormwind) to 2598111 (Ironforge, Undercity, Alah'Thalas, Darnassus, Thunder Bluff, Orgrimmar), `.gm off`, talk to him, take his offer | He stands free and faces the passers-by; the offer brings the character to map 813 with its people, and there is a way back |
| S17 | 52 creatures and 65 quest objects stand at their places again (creature guids 2598105 to 2598158, object guids 5039002 to 5039084) | Go to a sample with `.go creature` and `.go object`, screenshot each | On the ground, not in a wall, and not with the back to the path. Report wrong facings with the guid |
| S18 | Respawn times of the original realm in Northwind, the Grim Reaches, Balor and the raids | `.die` a normal creature of these zones, e.g. `.go creature 2584442`, and wait; the same with a vein or a chest | The creature is back after 2 minutes, an elite after 10 |
| S19 | Guards show the way to the survival trainer | Ask a guard of each city and of a starting area for "Survival". Not tried yet: Orgrimmar and Alah'Thalas | A marker at the trainer's place on the map. Thunder Bluff has no survival trainer and no option |
| S20 | Nadia Geringt sells horses to humans and to players exalted with Stormwind | `.go creature 2584387`, `.gm off`, talk to her as a human and as another race | Seven goods for the human, a refusal for the others |
| S21 | Benedict's Chest in Tiragarde Keep calls one marine in 2 minutes at most | `.go xyz -224 -5098 49.4 1` with a Horde character, `.gm off`, empty the chest twice within a minute (destroy the first envelope) | One Kul Tiras Marine, not two |
| S22 | Townspeople of the original game talk and walk as in VMaNGOS | `.gm on`; `.go creature 54766` (Commander Eligor Dawnbringer in Light's Hope Chapel), `.respawn` him, stay five minutes; `.go creature 90445` (Erich Lohan) and 79811 (Shellene) in Stormwind, `.respawn` each, stay a minute; follow Janey Anship (86596) through Stormwind; greet the Langston sisters (79746 and 2555145) with `/wave` and `/rude` | The commanders argue about the Ashbringer, then Jessica Chambers serves supper and everybody thanks her (seen); Lohan and Shellene call out to passers-by; the three apprentices walk together and talk; the sisters answer the greeting and the rude gesture (seen) |
| S23 | 56 elites, rares and world bosses TortoiseWoW added outdoors use abilities; which ones is an estimate | `.go creature 2573057 1` (Tel Co. Enforcer), 2575436 (Custodian Mathias), 2588226 (Cinder Scale Dragonspawn) and 2567397 (Tanglemoss), god mode, `.gm off`, `.damage 20`, fight each for a minute. They are friendly, neutral or on patrol and fight only once damaged | Each casts at least one ability; tell us if one feels far too strong or too weak for its level |
| S24 | The Deadmines as in VMaNGOS, with TortoiseWoW's additions | `.go creature 79168` and kill Rhahk'Zor, `79223` Sneed's Shredder, `79206` Gilnid; use the gunpowder (`.go xyz -107 -619 14 36`), then the cannon (`.go xyz -107 -658 8 36`); fight Mr. Smite (`79337`) below two thirds of his health and VanCleef (`79336`) below half | The door behind each boss opens and a patrol comes; Sneed jumps out of the shredder; the cannon breaks the Iron Clad Door and Smite yells twice; Smite stomps and changes weapons; VanCleef calls two Blackguards. Jared Voss (`2582921`) and the Masterpiece Harvester (`2582924`) stand in the foundry |
| S25 | Wailing Caverns: the lords and the awakening of Naralex | `.go creature 18675` (Disciple of Naralex); kill the four lords (Anacondra stands at one of 27350, 26252, 18687 and 301002, `.npc info` shows which; Cobrahn 27380, Pythas 87107, Serpentis 38148), talk to the Disciple with `.gm off` (in GM mode the escort fails at once), start the event and walk with him, clearing the way | He offers the event only after the fourth lord; ambushes on the way, two waves at Naralex, then Mutanus; Naralex wakes. If the Disciple dies, he is back at the entrance after a moment and can start again |
| S26 | The Stockade: bosses in changing cells | Reset the instance a few times (`.instance unbind all` outside) and look for Targorr, Dextren Ward and Bruegal Ironknuckle | Targorr and Dextren Ward are always there but not always in the same cell, Bruegal only sometimes |
| S27 | Blackfathom Deeps: Lorgus Jett, shrine, Baron Aquanis, Morridune | Visit the four places of Lorgus Jett (`.go creature 2643`, `26173`, `26329`, `27414`); kill Kelris (`.go creature 27424`), light the four fires beside him with `.gm off` (in GM mode the waves turn back), kill the four waves; use the Fathom Stone (`.go xyz -781 -66 -45 48`); kill Aku'mai (`.go creature 27433`) and walk to the altar behind him | Lorgus Jett stands at only one of them; a fire does nothing before Kelris is dead, then each calls another wave; the portal opens after the last unit dies; the stone calls Aquanis once; Morridune appears at the altar |
| S28 | Stones of Binding (651): a column of light at each stone | `.quest add 651`, `.go xyz -847 -3268 80 0` and use the stone with its key; the same at the other stones | A column of light stands on the stone for about a minute |
| S29 | Speakers of the original game say their own lines again | Talk to Jen'shan (`.go creature 7649`) and Xor'juul (`7972`) as anyone but a hunter, and to Rhiannon Davis (`38069`) | The two trolls send you to your own trainer; Rhiannon once had to sew her arm back on, unless Love is in the Air runs |
| S30 | A training dummy ends the attack of someone who walked away | `.gm off`, hit an Expert Training Dummy (`.go creature 1260049`) a few times, walk 25 yards away and wait 40 seconds without pressing anything (a teleport ends every fight, so walk) | The attack stops by itself within about 30 seconds and the character leaves combat; hitting the dummy without a pause goes on as long as you like |
| S31 | A Tauren in shallow water is not swimming yet | With a Tauren, `.go xyz -900 -5350 0 1`, `.gm off`, `.aura 12566`, then walk slowly into deeper water; stop before the character begins to swim and eat something. Once more with a night elf druid in Travel Form | Plainsrunning and Travel Form end when the character begins to swim, not before; food works as long as the character stands |
| S32 | Cho'Rush the Observer holds the staff of his class | `.gm on`, `.go xyz 829 476 37.5 429`; for 1 (mage), 2 (shaman) and 3 (priest): `.instance setdata 9 1`, select Cho'Rush, `.die`, `.respawn` | A red jeweled staff as mage, a silver feathered one as shaman, a long silver one as priest |
| S33 | Creatures keep their costume after the place was empty (only during the Feast of Winter Veil) | From elsewhere on Kalimdor `.go xyz 6410 518 8.7 1`, log out there, nobody else near Auberdine; after five minutes log in again and look at the two Winter Revelers | Both are dressed night elves, not white or bare humans; `.npc info` names a display other than the native one |
| S34 | The Evolving Ectoplasm in Wailing Caverns has a model in every color | `.gm on`, `.go creature 27379`; god mode, `.gm off`, `.damage 5` on it and let it fight for a minute | It changes color every 11 to 19 seconds (blue, red, green, black) and is never a checkered cube |
| S35 | Three crates and three items have the pictures they lacked | `.gm on`, `.go xyz -1768 -4225 4 0` (beer garden of the dwarven farm in the Arathi Highlands); `.additem 5364`, `4780` and `42023` | Crates between the tables, no placeholder cubes; none of the three icons is a red question mark |
| S36 | A druid who changes from one form straight into another keeps the new model | Night elf druid with Cat, Travel, Dire Bear and Moonkin Form; cast one after the other without leaving the old form, in any order, then cancel the last one. `.npc info` does not work on players: take a screenshot after each | The new form's animal each time, the night elf only after the last form was cancelled |
| Q1 | A one-time hand-in quest shows a golden "!" instead of a golden "?" | Stand before Bubulo Acerbus (Ironforge, wool donation) at level 12+ without Wool Cloth; screenshot | Golden "!" over him; the quest window's Continue button is disabled without 60 Wool Cloth; a repeatable hand-in quest still shows a blue "?" |
| Q2 | Onu in Darkshore, "Onu is meditating" | With The Master's Glaive handed in and The Twilight Camp not done, open his gossip | He offers exactly one quest, the other "Onu is meditating" |
| Q3 | Matrix Punchographs 3005-B and 3005-C in Gnomeregan | With Data Rescue incomplete and the fitting card, open each | Card text and option only while Data Rescue is incomplete; the right card, not yet the next one |
| Q4 | Quest scripts taken from VMaNGOS: the scenes in "Quest scenes" below | `.quest add`, `.quest complete`, then accept or hand in at the NPC | The scene plays to its end, nobody stays without a quest flag, the quest can be handed in |
| Q5 | Ten quests that nothing gave credit for: the table "Restored quest scenes" below | `.quest add` with a fitting character, `.gm off`, then do what the table says | The credit comes and the quest can be handed in |
| Q6 | Vile Dwarven Pigs (41682) counts the Dark Iron Gunpowder Kegs for the Horde | `.quest add 41682` with a Horde character, `.go xyz -7019 -692 170 0`, `.gm off`, use the keg, "Blow up the keg" | The fuse burns, the keg explodes, 1 of 15 in the quest log |
| Q7 | The radio offers An Unusual Interference (41652) | A character from level 48 on without the quest switches the radio on (minimap button or `.radio 1`) and waits 30 seconds out of combat | Static instead of music and the quest window; it can be accepted or declined. While a quest shared by a group member waits for an answer, it does not come |
| Q8 | Lost quest items can be replaced: the orphan's whistles, the Amulet of Draconic Subversion | With the quest active and the item destroyed, talk to Orphan Matron Nightingale (`.go creature 79806`), Battlewail (6512) or Myranda the Hag (45245) | An option that hands out the item, and only then |
| F1 | Fishing levels for Tel'Abim and five more zones; Moonwhisper Coast fishes Azshara's sea fish | Fish there at skill below and above the zone's level (205 or 330) | Catches below the level get away; the fish match the list |
| I1 | Illusion items and `.toggleillusions` | Use one, use it again, use it shapeshifted | A model, the model gone, nothing while shapeshifted; with `.toggleillusions` others show their own model |
| I2 | Skin change tokens | Use one, relog | The new skin at once and after the relog; a message for a token without that gender |
| I3 | Item scripts: scaler, hair dye, schnapps, winter tree, roleplay effect, Holystrike libram, holy wings, soulwell ritual, gnome enlargement, tauren shrink | Use each once | The effect once per use; a consumed item works although it is gone; nothing when the use spell failed |
| I4 | Guild tabard teleport, `.guild house on/off` | Give a guild a house, use the tabard | Teleport to the house |
| G1 | GM flight: Toggle GM Flight Mode (spell 56046), Flying Riding Gryphon (47036) | Cast, fly, land | Flight works and the movement anticheat stays quiet |
| M1 | Core texts 3, 283, 712, 717, 6615 | Trigger a system message, a GM announcement, a battleground queue announcement | Printed with the right values, no raw `%s` |
| M2 | Stand-state changes are handled in the spell packet queue | `/sit`, `/stand`, eat and drink, cast while seated | Each works; a seated cast stands up first |
| M3 | The base is VMaNGOS of 2026-12-26: a class for every server packet, an accepted trade names the state of the offer, NPCs talk up to 5.56 yards from centre to centre, prices rounded as the client shows them | Trade with a hired companion and with a second character, and change the offer once before accepting; repair, post an auction and fly; read a book; buy with too little money; step back from a vendor's window slowly | A trade closes for both sides, an accept for an older offer does not; the money taken is the money shown; the book opens; the right message; the window stays open for about five and a half yards |
| L1 | Quest loot module (only when `mod-twow-quest-party-loot` is built in): `.qpl status` | Run the command | It answers with the module's settings |

## Checks an agent can do with fights or a bot

| Id | What changed | Do | Expect |
| --- | --- | --- | --- |
| C1 | Loot: seven 100% reference rolls back to VMaNGOS's chances | Kill Diseased Wolves, Entropic Horrors and Infernal Bodyguards with `.die`, open the loot and read it (`GetNumLootItems()`, `GetLootSlotLink(i)`), 20 kills each; the same for Zevrim, Hydrospawn and Pusillin with `.respawn` | No blue item on every kill; a class book from the three bosses only rarely |
| C2 | Auction bids | Put an item up with a second character or a bot's auction, bid, raise your own bid, buy out; read the money before and after (`GetMoney()`) | Raising your own bid costs only the difference; a buyout costs the buyout price |
| C3 | Mail saves | Send items and money to another character of the account, relog, take them | Nothing duplicated or lost |
| C4 | VMaNGOS: AoE traps fire only with a player inside the spell radius | Walk over dungeon traps in god mode | They still trigger |
| C5 | VMaNGOS: pet dismiss sounds | Dismiss a hunter and a warlock pet, also one of Tortoise's custom pets; trace the sound (`WOW_MOVE_TRACE=<file> WOW_MOVE_TRACE_TAGS=snd`) | The dismiss sound is in the trace; no server errors |
| C6 | Stable swap with a dismissed pet | With a hunter: stable swap while the active pet is dismissed, and once where the summon fails | A failed summon leaves both pets in their old slots |
| C7 | Battleground queues change only on the world thread | `WOW_PROBE_BG=wsg`; in a second run queue and leave the queue by hand (`AcceptBattlefieldPort(1, nil)`) | The invite comes, the port works, the census prints from inside; leaving empties the queue slot |
| C8 | VMaNGOS: Alterac Valley recall spells 22563 and 22564 | `WOW_PROBE_BG=av`, then use the recall | The recall lands at the own side's base |
| C9 | Quest loot module (when `mod-twow-quest-party-loot` is built in) | Hire a bot, give both a "collect N" quest (`.quest add`), kill the quest's creatures, loot | Each member who needs the item gets a copy of their own; after misses the next chance is higher (`.lootluck`) |
| C10 | Quest chains merged from VMaNGOS (234 quests) and its quest corrections since 2019 (1,244 quests) | A sweep instead of play: for a list of quests, with a character of each race of the quest's faction at the quest's level and with its prerequisites completed (`.quest complete`), open the quest giver and read `GetGossipAvailableQuests()` | The quest is offered by the right NPC, once, not before its prerequisites; High Elves and Goblins get their faction's quests. Report the quests that differ, with the race |
| C11 | Escorts and scenes with fights: Emi Shortfuse and Kernobee in Gnomeregan, the escorts and wave scenes in "Quest scenes" | Start the scene in god mode, kill what attacks with `.die`, follow to the end | The scene runs to its end and the quest completes. This does not replace P1 |
| C12 | Spitelash naga in Azshara use VMaNGOS's abilities | `.go creature 35324`, fight several kinds in god mode; with Fragmented Magic (9364) polymorph them with a mage | They cast their abilities, flee and step back; a polymorphed naga brings Polymorph Clones that count for the quest |
| C13 | Ighal'for does not die during his ritual | `.go creature 2590846` (map 818), god mode, `.cast 24111 triggered` and `.cast 51239 triggered` on him, `.damage 9200`, wait 50 seconds. `.damage` alone skips the script and kills him | His health stops above 0, three waves of imps, then Mergothid appears and can be attacked. After a reset Mergothid is gone |
| C14 | The Sproutling of the Idol of the Forgotten Wilds heals | A druid with less than full health: `.cast 36726 triggered`, once alone, once in a group | About five heals of 80 to 110 plus healing power in 12 seconds for the most wounded; it attacks nothing |
| C15 | Script fixes nobody has seen in a fight yet: Krug Skullsplit's Mortal Strike, Nefarian's corrupted totems, Snowball without his frost rage, Thaurissan's runes | Let Krug fight a silithid; a shaman under Nefarian's class call, then `.die` him; hit Snowball with 30 frost spells; `.die` Thaurissan while a rune ticks | Mortal Strike hits the enemy; the totems vanish; no rage; the rune fades |
| C16 | High Inquisitor Whitemane resurrects Mograine | `.go xyz 1146 1398 33 189`, god mode, `.gm off`, bring Mograine (3976, guid 40029) to 1 health, then Whitemane (3977, guid 39946) below half | "Arise, my champion!", Mograine stands up with full health, and both can be killed |
| C17 | Creatures of the original game fight as in VMaNGOS | `.go creature GUID`, `.respawn`, `.gm off`, god mode: War Golem 69116, Captain Gerogg Hammertoe 51820 (Horde character), Dark Iron Saboteur 12042, Mai'Zoth 523, Syndicate Watchman 16302; bring them low with `.damage` | Lock Down; Shield Wall below 30% health; two lines and an explosion near death; frost and fire area spells; the watchman runs away below 15% |
| C18 | Darkmaster Gandling (Scholomance) runs on VMaNGOS's scene | `.instance unbind all`, god mode, `.die` on his six teachers (guids 48867, 48925, 48946, 48854, 48863, 48857 on map 289), then `.go xyz 181 -5 76 289`, `.gm off`, attack him and wait a minute | He appears with a yell once the sixth teacher is dead; every now and then he sends somebody into a teacher's room, the door closes and Risen Guardians attack; it opens when they are dead |
| C19 | Pyroguard Emberseer (Upper Blackrock Spire) runs on VMaNGOS's scene | `.go xyz 144 -279 92.5 229`, god mode, `.gm off`, `.cast 16533 triggered`, kill the seven Blackhand Incarcerators with `.die`, wait 70 seconds | The doors close, he grows in three steps, yells and attacks; the doors open after his death |
| C20 | The Tomb of the Seven and Hurley Blackbreath (Blackrock Depths) run on VMaNGOS's scenes | Tomb: `.go creature 91020`, `.gm off`, talk to Doom'rel and accept, kill each dwarf with `.die` when he comes. Hurley: `.go xyz 913 -150 -49 230`, `.gm off`, destroy the three Thunderbrew kegs (objects 43097 to 43099) | One dwarf after another, Doom'rel last, then the chest; Hurley walks in with his cronies and attacks |
| C21 | Aurius helps against Baron Rivendare (Stratholme) | `.instance unbind all`, `.go creature 53297`, hand in The Medallion of Faith (5122), then fight the Baron (guid 54241) in god mode for half a minute and kill him | Aurius arrives and fights, falls to his knees after the Baron's death, then offers Aurius' Reckoning (5125) |
| C22 | Omen in Moonglade (Lunar Festival) runs on VMaNGOS's scene | `.event start 7`, `.go xyz 7555.4 -2867.7 460.3 1`, god mode, 21 times `.npc summon 15885`; afterwards `.event stop 7` | Minions of Omen after the third rocket, Omen after the twentieth |
| C23 | Blackwing Lair's Suppression Devices slow whoever stands near them | `.go gobject 232793`, `.gm off`, god mode, stay ten seconds | The aura Suppression Aura (22247) every five seconds, movement and attack speed go down; a rogue can switch a device off |
| C24 | 24 creatures of the 1.18.1 world cast the abilities TortoiseWoW gave them | `.go creature GUID`, `.respawn`, `.gm off`, god mode, fight each for 30 seconds: 2596478, 2596377, 2596362, 2564021, 2563818, 2564084, 2565743, 2565630, 2565192 | They cast now and then, not without end; the times between two casts are estimates |
| C25 | Raids for 20 and 40 players scale to the players inside (`RaidScaling.*` in `mangosd.conf`) | `.gm on`, `.go xyz -12029.8 -1707.9 45 309`, `.gm off`, select High Priest Venoxis, `.npc info`; then `RaidScaling.Enable = 0` and `.reload config` | Alone he has 40% of his 214,587 health, the share of the lower limit of 8 players; switched off, all of it. Hired bots count as players. Spells keep their full damage, as on the original |
| C26 | Timbermaw Hold (map 819): ten bosses and thirteen kinds of ordinary enemies fight with their abilities | One boss after the other with a raid; the positions are in the creature table. Alone: `.cheat god on` and `.damage 100000 0` for the phases (with the 0: without it the damage passes the scripts by) | Karrsh turns demon at half health; Kodiak gets up again after 25 seconds unless Rotgrowl falls too; Ursol sleeps until his two guards beside him are dead or somebody strikes him; Kronn opens four Dimensional Portals in the corners after about 8 seconds: a click leads into the dream, where only his Dreamform, Dreadful Miasma and Xavian Images are, and back after 30 seconds; everybody but druids gets Intruder of the Dream there, the four nearest hired bots come along, and Miasma left alone for a minute comes out as Invading Miasma; he falls and rises after 10 seconds unless the Dreamform is healed to full; two Withermaw Corrupters stand beside Ursol before the fight; four braziers beside Karrsh, Rotgrowl, Kronn and Partath, doused with the Essence of Purification, open the way to Ursol; at 30% he is held for about two minutes; the Torch of Purifying Embers calls Peroth'arn once Ursol is dead and refuses at once anywhere else; while nobody stands in the beam of Selenaxx's crystal, Doom gathers on him, and at twelve stacks it kills the raid; the beam lets go of him 40 yards away (estimated); Peroth'arn throws dirks until his shield (300,000) is broken and somebody disarms him; without a real warrior a hired one does it. Timers are read from the combat logs of four raids |
| C27 | Tower of Karazhan (map 814): the ways, its 522 creatures, Rupturan, Mephistroth, the Queen of the chess event, the Doom of Medivh | Walk up the ramp in Deadwind Pass (`.go xyz -11025 -2015 95.2 0`) through the door with the Upper Karazhan Tower Key (`.additem 61234`; GM mode passes without it). The orb stands at `-10940 -2008 276 814`, Kruul at `-7190 -2878 14 814`. Phases alone: `.cheat god on` and `.damage 100000 0` | The door turns players without the key away and leads the others into the Tower and back; hired bots need no key. The orb wants the Scepter of Medivh (`.additem 41415`) once, then it is open for the raid, and leads to the Rock of Desolation; when Kruul is dead the Gate of Desolation opens and leads to Mephistroth. Rupturan breaks into three fragments and the Felheart, and is dead when they are. Mephistroth rests in the middle at half health while the shards burn. The Queen comes when the first chess piece falls; who bears Dark Subservience has eight seconds to `/bow` before her. The Echo of Medivh puts a stack of Doom on everybody every 21 seconds; five of them are the end of the raid |
| C28 | Tower of Karazhan: the hunt for the Gemstone of Zhan and Pa'dal | The trades are listed in order in `gemstone_of_zhan.cpp`; bring a Gargantuan Tel'Abim Banana (60955) and Flint and Tinder (4471). Pa'dal stands at `-11049.8 -1964.2 96.5 814` | Each ghost or object offers its trade only to the owner of the item it wants and not twice; items are kept. The three shards buy the gemstone at the Pedestal Plaque (`-11014.6 -1870.7 166 814`). Pa'dal offers one trip per dead boss |
| C29 | Stormwrought Ruins (map 818): every enemy's spells, targets and times follow a recording of the original realm (May 2026, two runs) | Fight each kind of enemy with a group, then all bosses, Ighal'for until Mergothid is released | Enemies swing between their casts and follow their target. The Stormreaver Sorcerer is the exception: Frost Nova as soon as someone is in melee range, then Frostbolt after Frostbolt from where it stands. The Hunter shoots only at a target out of reach. The Berserker enrages below 30% health, the Brutish Felguard below 50%. Theodorus's Blizzard ticks for 140, Balor's Mind Flay for about 140. Ighal'for's ritual brings three level 38 imps after 5, 19, 33 and 47 seconds, Mergothid after 48. Mergothid "fixates on" his target about 5 seconds after his release and casts Binding of Mergothid for 5 seconds (850 a tick; out of sight or with him stunned it fails), then again every 25 to 31 seconds; Curse of Mergothid follows after 11 seconds, then every 21 to 23; about every 27 seconds he "gazes into the rift!" and three level 40 imps come. Estimates, seen at most once per fight in the recording: the repeats of Oronok's Shadow Burst, Death Coil and Shadow Bolt, Dagar's Infected and Slavering Bite, Stormsong's Stun Bomb, Theodorus's Blizzard and Ighal'for's spells |
| C30 | Thorn Gorge (map 821): the battleground can be played | Queue at a battlemaster (Fahesa Steelweaver in Orgrimmar, Rubertus Wildbrand in Darnassus) or from the minimap's list, with at least five players or bots a side (TortoiseBots: `AiPlayerbot.RandomBotBgEnabled = 1` and a random bot pool of the level); play to the end, for each side once with quest 42098 (Alliance) or 42099 (Horde) in the log | Gates open after the preparation; a base is claimed by standing at it and gives its graveyard; points every 3 seconds are 1, 2 and 5 for one, two and three bases; the flag counts only at a base of the carrier's team and brings 75, 85 and 100; it falls when the carrier dies; 1600 points win, and a win completes the quest. Four bases (10 points, 500 for a flag), the time to claim a base, the power-ups' places and the honor are our own choice: say if you know better |

## Checks that need two clients

| Id | What changed | Do | Expect |
| --- | --- | --- | --- |
| D1 | Paladin Hands do not replace Blessings | Two paladins and a target: Hand and Blessing in both orders, a second Hand from the same paladin, a Hand from each | Hand and Blessing stay together; the same paladin's second Hand replaces the first; two paladins' Hands stack |
| D2 | Trade saves | Trade items and money between two characters, relog both | Nothing duplicated or lost |
| D3 | Battleground group queue | Two characters in a party queue together | Both get the invite to the same battleground |
| D4 | Mage Ignite | Two mages, each alone in a copy of the same dungeon, both crit with fire spells | Each Ignite ticks only for its own mage's damage |

## Checks that need real play

An agent can prepare these, but a person has to play them.

| Id | What changed | Look for |
| --- | --- | --- |
| P1 | Gnomeregan, reworked by VMaNGOS | Played as a group: Emi Shortfuse's escort (waves, both blasts, Grubbis), Kernobee's escort with the Alarm-a-bomb, Thermaplugg (gnome faces, bombs, door), trash packs and patrols, the Dark Iron Ambassador's rare spawn |
| P2 | Shaman Ancient Rites wolf lunge, hunter Lock and Load | The wolf bites only when it reaches the target (a GM cast does not trigger it); Lock and Load procs only for targets in the trap's line, also with a height difference |
| P3 | Raid loot trade | A raid member who zoned in after the boss died cannot receive its loot by trade; chest loot goes to everyone in the instance; the two-hour trade window survives a relog |
| P4 | Anything a player notices while levelling | A quest offered too early, twice or by the wrong NPC; an objective that never counts; an odd reward |

## Quest scenes (check Q4)

"Scene on" says when the replaced script runs. "(seen)": the scene was played
to its end on a test realm by a scripted client, so only its looks are open. The
scenes that were missing in TortoiseWoW's data have their own table below.

| Level | Quest | Where | Side | Scene on | Look for |
| --- | --- | --- | --- | --- | --- |
| 7 | Collecting Kelp (112), The Escape (114) | Elwynn Forest | Alliance | hand-in | |
| 10 | The Glowing Fruit (930) | Teldrassil | Alliance | hand-in | |
| 10 | The Shimmering Frond (931) | Teldrassil | Alliance | hand-in | Denalan's lines, the fronds sprout |
| 10 | Ulag the Cleaver (1819) | Tirisfal Glades, warrior quest | Horde | the tomb's seal | Ulag comes out and attacks (seen) |
| 11 | A New Plague (492) | Tirisfal Glades | Horde | hand-in | |
| 11 | Tormus Deepforge (1680) | warrior quest | Alliance | accept | |
| 11 | Wild Hearts (429) | Silverpine Forest | Horde | hand-in | |
| 15 | Pyrewood Ambush (452) | Silverpine Forest | Horde | accept | Three waves; completes when the last councilman dies, also by Faerleia's blow; fails if she dies |
| 17 | Cave Mushrooms (947) | Darkshore | Alliance | accept | |
| 18 | Raptor Horns (865) | The Barrens | both | hand-in | |
| 18 | Plundering the Plunderers (2381) | rogue quest | Horde | accept | Wrenix's hint, then his Gizmotronic Apparatus goes off (seen) |
| 20 | Counterattack! (4021) | The Barrens | Horde | accept | Horde defenders against waves of kolkar, then Warlord Krom'zar and his banner (seen) |
| 20 | The Shattered Salute (2460) | rogue quest | Horde | accept | Shenthul shows the salute and answers yours with "Well done!" (seen) |
| 22 | The Defias Brotherhood (166) | The Deadmines | Alliance | hand-in | |
| 22 | The Rethban Gauntlet (1699) | warrior quest | Alliance | hand-in | |
| 22 | The Test of Righteousness (1806) | paladin quest | Alliance | accept | Jordan Stilwell forges |
| 23 | Call of Water (96, 100) | shaman quest | Horde | accept | One Minor Manifestation of Water; the Water Spirits walk their path and vanish |
| 23 | Call of Water (1103) | shaman quest | Horde | hand-in | |
| 23 | Vorsha the Lasher (6641) | Ashenvale | Horde | accept | Muglash walks to the brazier; put it out: two waves of naga, then Vorsha (seen) |
| 24 | In Search of Thaelrid (1198) | Blackfathom Deeps | Alliance | hand-in | |
| 24 | Klaven's Tower (2359) | rogue quest | Alliance | accept | |
| 26 | Alien Egg (4821) | Thousand Needles | Horde | hand-in | Shows VMaNGOS's egg |
| 28 | Raene's Cleansing (1028), Forsaken Diseases (1011) | Ashenvale | Alliance | hand-in | |
| 30 | A Noble Brew (336) | Stormwind | Alliance | hand-in | |
| 30 | Sully Balloo's Letter (637) | Ironforge | Alliance | hand-in | |
| 30 | The Binding (1795) | warlock quest | both | accept | |
| 30 | Wait for Sirra to Finish (401) | Duskwood | Alliance | hand-in | Watcher Cutford spawns (seen); his 57-point walk with his lines not yet |
| 31 | The Thandol Span (632) | Wetlands | Alliance | accept | |
| 31 | The Attack! (434) | Stormwind | Alliance | accept | Tyrion's spybot walks into the castle as Tyriona; Lescovar and Marzon meet in the garden and fight |
| 35 | Captain Vimes (1220), Suspicious Hoofprints (1284) | Dustwallow Marsh | Alliance | hand-in | |
| 35 | Digging Through the Dirt (254) | Duskwood | Alliance | hand-in | |
| 35 | Gizmo for Warug (1371) | Desolace | both | hand-in | |
| 35 | Gnomer-gooooone! (2843), Rig Wars (2841) | Gnomeregan | Horde | accept | |
| 37 | Headhunting (582) | Stranglethorn Vale | Horde | hand-in | Nimboya's heads |
| 37 | Patrol Schedules (330) | Stranglethorn Vale | Alliance | hand-in | |
| 37 | Pearl Diving (705) | Badlands | both | hand-in | |
| 38 | Book of the Ancients (6027) | Desolace | both | the Serpent Statue | Lord Kragaru rises (seen) |
| 39 | Indurium (1108) | Thousand Needles | both | hand-in | |
| 40 | Down the Scarlet Path (1052) | Desolace | Alliance | hand-in | |
| 40 | Mana Surges (1957) | mage quest | both | accept | Tabetha walks |
| 40 | Prospect of Faith (723, 724) | Badlands | Alliance | accept, hand-in | |
| 40 | Rituals of Power (1951) | mage quest | both | hand-in | Tabetha says where she keeps the book (seen) |
| 40 | Solution to Doom (709) | Uldaman | both | hand-in | Theldurin kneels and stands up |
| 42 | Nothing But The Truth (1391) | Duskwood | Horde | hand-in | |
| 44 | Get the Gnomes Drunk (1120), Get the Goblins Drunk (1121), Zanzil's Mixture and a Fool's Stout (1119) | Thousand Needles | both | hand-in | |
| 45 | Expert Blacksmith! (2765) | blacksmithing | both | accept | |
| 45 | Rescue OOX-22/FE! (2767) | Feralas | both | accept | Escort |
| 46 | Freed from the Hive (4265) | Feralas | Alliance | accept | |
| 47 | The Platinum Discs (2278) | Uldaman | both | accept and hand-in | |
| 48 | Proof of Deed (3182) | Loch Modan | Alliance | hand-in | |
| 48 | Rescue OOX-09/HL! (836), Rescue OOX-17/TN! (648) | The Hinterlands, Tanaris | both | accept | Escort |
| 48 | Suntara Stones (3367) | Searing Gorge | Alliance | accept | Two ambushes on the way; near the gate a marksman shoots Dorius, his letter lies beside him (seen) |
| 50 | Did You Lose This? (3321) | blacksmithing | both | accept | |
| 50 | Seeing What Happens (2946, 2966) | Ironforge, Thunder Bluff | Alliance, Horde | hand-in | |
| 50 | Shadoweaver (3379) | tailoring | both | hand-in | |
| 52 | A Gnome's Assistance (3941) | Un'Goro Crater | both | hand-in | |
| 52 | Disharmony of Flame (3906) | Blackrock Mountain | Horde | hand-in | |
| 52 | Passing the Burden (3448) | Ironforge | Alliance | hand-in | |
| 52 | Seeking Spiritual Aid (5158) | Felwood | both | hand-in | |
| 53 | Bloodpetal Sprouts (4144) | Un'Goro Crater | Alliance | hand-in | |
| 53-58 | The cauldrons: Felstone Field (5218), Dalson's Tears (5221), Writhing Haunt (5224), Gahrron's Withering (5227) | Western Plaguelands | both | hand-in | |
| 53 | The Northern, Eastern and Western Pylon (4285, 4287, 4288) | Un'Goro Crater | both | "I want to examine this pylon" | A text of its own for each pylon, and the credit (seen) |
| 55 | A Plague Upon Thee (6389, 6390) | Western Plaguelands | both | accept | |
| 55 | Kroshius' Infernal Core (7603) | warlock quest | both | hand-in | Niby's infernal turns out to be a chicken (seen) |
| 55 | Pamela's Doll (5149) | Eastern Plaguelands | both | hand-in | |
| 55 | To Serve Kum'isha (2521) | Blasted Lands | both | hand-in | |
| 57 | Fragments of the Past (5247) | Eastern Plaguelands | Alliance | hand-in | |
| 57 | Heroes of Old (2701, 2702) | Blasted Lands | both | accept | |
| 58 | Breaking the Ward (3508), Azsharite (3602) | Azshara | both | accept | Loramus staggers; then he whispers what to do (seen) |
| 60 | Araj's Scarab (5803, 5804), Catalogue of the Wayward (5164) | Western Plaguelands | both | hand-in, accept | |
| 60 | Avast Ye, Admiral! (4621) | Stranglethorn Vale | both | hand-in | |
| 60 | Barov Family Fortune (5341, 5343) | Scholomance | both | hand-in | |
| 60 | The Heart of Hakkar (8183) | Zul'Gurub | both | hand-in | The Heart still lights the emitters |
| 60 | The Madness Within (7461) | Dire Maul | both | hand-in | |
| 60 | The Medallion of Faith (5122) | Stratholme | both | hand-in | Aurius joins the fight against Baron Rivendare, falls, and then offers Aurius' Reckoning (5125) |
| 60 | The Brokering of Peace (8484), Assaulting Hateforge (40489) | Ironforge | Alliance | hand-in | King Magni's yell |

## Restored quest scenes (check Q5)

These scenes were written for this branch from the quest texts; see item 22 of
[review_wanted.md](review_wanted.md). Report anything that contradicts what you
remember from the original.

| Level | Quest | Where | Side | Do | Look for |
| --- | --- | --- | --- | --- | --- |
| 31 | Free Merchandise (41815) | Stormbreaker Point, Balor | Horde | Talk to Grexx | He gives and takes the quest |
| 50 | The Everlook Broadcast Hijacking (41649) | Winterspring, `.go xyz 6782 -4662 724 1` | both | Use the recording box | Its buttons; credit after the right one |
| 55 | Not Alone (41956) | Winterspring, Felwood and Ashenvale: `.go xyz 6732 -5135 694 1`, `7031 -2106 588`, `2252 -1434 85` | both | Walk to the three furbolg settlements | One discovery each |
| 58 | Legend of Eskhandar (41547) | Feralas, `.go xyz -3321 2398 43 1` | both | Use the tree | The Spirit of Eskhandar appears and speaks |
| 60 | The Eternal Sleeper (41397) | The Hinterlands (Seradane), `.go xyz 1192 -4271 229 0` | druids | Burn the incense in the brazier | Vithekus wakes and speaks |
| 60 | Under The Vibrant Moonlight (41398) | Twilight Grove, `.go xyz -10365 -421 65 0` | druids | Use the Dreamsight Gem on the stone ramp | Malorne appears, 10 seconds later the Nightmare Pursuer attacks him |
| 60 | The Dreamer's Challenge (41861) | Moonglade, `.go creature 2598144` | druids | Challenge Rethevus | He attacks at once, gives up at 20% health and can be fought again |
| 60 | The Power of the Goddess (41745) | Hyjal, `.go creature 2577167` | both | Bring the scythe to Arch Druid Dreamwind | She cleanses it |
| 60 | Wisdom of Ten Thousand Years (41963) | Moonglade, `.go creature 42332` | both | Talk to Rabine Saturna | Her blessing for one hour |
| 60 | Fangorn, Lord of Eternity (41962) | Moonglade, `.go creature 2596163` | both | Talk to Fangorn with the blessing and without it | He is understood only with it |
