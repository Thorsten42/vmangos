# Fixes for TortoiseWoW

This branch (`tortoise-1181`) carries TortoiseWoW 1.18.1 on current VMaNGOS.
On the way, it fixed problems that TortoiseWoW's own core and world database
still have, as of Tortoise `48cb227` (`1181dev`). This page lists them for
TortoiseWoW's maintainers, so they can take what they want.

How to read it:

- The **Commit** column gives the fork commit's subject. Commit ids change
  when the branch is rebased, so look a commit up with
  `git log --grep="<subject>" development..tortoise-1181`. Each commit
  message explains the problem in full and credits whoever found it.
- The commits are written against current VMaNGOS (east const, newer APIs).
  Most code fixes are a few lines and port back by hand. Data fixes are
  VMaNGOS migrations; check the columns against Tortoise's schema.
- **Issue** and **PR** numbers are TortoiseWoW's, on
  `github.com/tortoise-wow/tortoise-wow`.
- Where Michael Serajnik's fork (`mserajnik/tortoise-wow`, branch
  `pre-hardfork`) has the same fix in Tortoise's own code, that commit is
  named: it is the easier one to take.

## Gameplay bugs reported on TortoiseWoW's tracker

| Problem in TortoiseWoW | Commit | Source |
| --- | --- | --- |
| Intimidating Shout's script refuses the selected enemy for all three effects, so the cower (20511) never lands on it | Warrior: Intimidating Shout makes the selected enemy cower | issue #532 |
| Arcane Rupture's script moves both modifiers to the missiles' mask and adds one per effect: missiles do 60% more damage, the cost does not change | Mage: Arcane Rupture raises Arcane Missiles' damage and cost by 20% | issue #559 |
| Blackjack's script cancels every proc of Sap, its own Vanished (14093) included | Rogue: Blackjack returns the rogue to stealth after Sap | issue #604 |
| Armor of Wrath (set 674): the 3-piece proc has no family mask, the 5-piece names Unarmed only, the 8-piece "jump targets" modifier does nothing on a capped spell | Armor of Wrath: the three set bonuses work | issue #683 |
| Enchantment 267 (Premium Fishing Lure) has spell 8086 in SpellItemEnchantment.dbc: the lure teaches Fire Nova Totem and gives no fishing skill | Premium Fishing Lure gives 125 fishing skill, not Fire Nova Totem | issue #672 |
| Scripted procs (Adrift Strikes, Shadowguard, Ten Storms Lightning Shield, Magic Absorption) answer in OnProc and skip the proc cooldown | Scripted procs keep their proc cooldown | issue #663 |
| The quest rebuild (`20260507165648_world.sql`) made every reputation reward positive: 99 slots that should cost standing give it | Quests that cost reputation take it again | issue #530 |
| The loot rebuild (`20260511053220_world.sql`) put referenced world-drop groups on creatures at their share of the group and lost the group's own chance: 18 groups drop a blue or epic from every kill. Seven more keep such a group as a reference of its own and roll it at 100% (a Diseased Wolf, an Entropic Horror, an Infernal Bodyguard: one of ten blues from every kill; Zevrim Thornhoof, Hydrospawn and Pusillin: a class book; Nefarian) | Loot: rare world drops no longer fall from every kill | issue #484 |
| The trainer rebuild (`20260508064255_world.sql`) left `reqlevel` 0 on profession ranks, Mail, Plate Mail and Elixir of Fortitude: a level 1 character learns Artisan and Plate Mail | Trainers: professions, Mail and Plate Mail ask for their level again | issue #565 |
| BroadcastText's load check names EmoteId1/2 as "EmoteId2/3" (VMaNGOS's text too) | BroadcastText: the emote warnings name the fields they check | issue #502 |
| No Mercy For The Wicked (41906) cannot be completed: the Shadowforge Cage (3000203) is empty, and `go_shadowforge_cage` only credits the High Elf starter quest (80207) | No Mercy For The Wicked: the Shadowforge Cage holds a High Elf Refugee and counts for the quest | issue #556 |

## Crashes, memory errors and threading

| Problem in TortoiseWoW | Commit |
| --- | --- |
| A transmog "ResetTransmog" request with a bag, bank or keyring slot writes visible item fields past the equipment slots, up to past the update fields (assert) | TortoiseWoW's transmogrification |
| Transmog replica ids count up from 0 and can shadow real item entries | TortoiseWoW's transmogrification |
| `character_variables` values are formatted into the query unescaped | Character variables and TortoiseWoW's .xp command |
| Guild bank tab names and icons are not escaped, random property names are not null-checked, locked tabs are only refused in the client | TortoiseWoW's guild bank |
| The Shellcoin price count is not atomic: gossip on two map threads can sell two coins at one price and lose a count | TortoiseWoW's Shellcoin exchange and .shellcoin |
| Shop purchases run on a thread of their own and take the tokens before checking the bags | TortoiseWoW's shop |
| A hardcore guild master's death changes the guild leader on the dying character's map thread, while the new leader may be on another map | TortoiseWoW's hardcore mode |
| Delayed lambdas in `random_scripts_1` hold raw pointers to objects other than the event's owner (97 of them); they now capture guids. The lost sheep's 20% chance reads an uninitialised array; Zul'jin's guards and a quest credit's template are used without null checks | Tortoise scripts: random_scripts_1 (Tortoise's quests, events and NPCs) |
| World boss and event scripts: the Overseer's web target is kept as a pointer, a rare's Immolate passes its select flags as the spell id, summons are used without null checks | Tortoise scripts: world bosses and events from Tortoise's events/ |
| Anub'Rekhan's scarab despawn loops forever on a null entry; Sylvanas's delayed Revantusk lines keep an NPC pointer | Merge Tortoise's script changes that apply without conflicts |
| Huhuran tests `CAST_OK` inverted for her berserk cast | Tortoise scripts: Temple of Ahn'Qiraj |
| `PMonsterEmote` calls `va_start` after a `bool` parameter (undefined); `isFacing` wraps the angle wrongly | TortoiseWoW script API for the Tortoise instances (part 2) |
| `WorldObject::GetReactionTo` reads `UNIT_FIELD_FLAGS` of both sides for the possessed-unit rule without asking whether they are units: a trap without an owner has no such field, so the first target it finds ends the server in an assertion | TortoiseWoW: a possessed unit follows the rules for player controlled units |
| The MoveSpline clamp's once-a-minute log throttle is shared by all map threads without being atomic | MoveSpline: clamp a negative segment instead of asserting |
| `GiveNegativeXP` divides by `100 / percent`: division by zero above 100% and wrong for percentages that do not divide 100 | TortoiseWoW's leveling challenges |
| `AddSC_hinterlands` registers npc_rinji's `Script` object a second time as `go_lards_picnic_basket` (no `new Script` between them): `~ScriptMgr` frees it twice, and mangosd aborts with a double free at shutdown | Merge Tortoise's changes to the zone scripts |

## Rules that do not do what they mean

| Problem in TortoiseWoW | Commit |
| --- | --- |
| Hardcore gravestones: the lifetime (level x level x 2 minutes) is passed in milliseconds where seconds are taken, so every stone stays until the restart; the template entry counts up from the highest loaded one, so after a restart the client shows new graves under old names | TortoiseWoW's hardcore mode: gravestones |
| The Infernal/Doomguard damage rule against hardcore characters compares the attacker's entry where the victim's is meant | TortoiseWoW's hardcore mode: spell, damage, duel and logout protections |
| A weapon-dependent resistance aura needs a fitting main hand on every aura of a player, so Sunder Armor and Expose Armor do nothing on an unarmed player | Weapon-bound armor and resistance auras follow the main hand |
| `IsNoStackSpellDueToSpell`'s exception holds only when Atiesh's aura came first | TortoiseWoW: aura stacking rules |
| Elune's Grace: the script casts the triggered spell of every effect of the aura, but only the third has one, so each blow against the priest writes "unknown spell id 0" to the log twice | Priest: TortoiseWoW's priest spell scripts |
| Moonclaw (45851) adds its 1% on every stat re-apply, not only on the real apply | TortoiseWoW: Improved Shadowform and Moonclaw |
| The pet Avoidance block in `DealDamage` (46023/46024) halves the damage the pet deals; aura 194 already reduces the area damage it takes | TortoiseWoW: mounting while morphed |
| `.guildname` checks the rank with an operator slip that happens to work; `.copy` refuses during `.unstuck`'s cooldown, a leftover of the command it was copied from | TortoiseWoW's shop tokens: .petname, .guildname and .copy redeem them |
| Illusion items: a viewer with illusions off (`.toggleillusions`) sees an illusioned druid in human form when the druid shifts, since only a flag is kept; using an illusion item in a form or under a transform resets that model while the aura stays | TortoiseWoW: illusion items |
| A disbanded guild keeps its `guild_house` row, and the teleport script reads the cache from map threads while `.reload housing` rewrites it unlocked | TortoiseWoW: guild houses |
| Toggle GM Flight Mode (56046) does not check the account level, unlike other GM tool spells | TortoiseWoW: GM flight mode and the flying mount aura |
| `CastItemUseSpell` hands the item to the item script after its use spell ran: a spell that uses up an item bought since the last save deletes it at once (`Item::SetState`), so the hair dye script reads freed memory | TortoiseWoW: item scripts |
| The test boss `boss_custom_spell` leaks a spell entry per cast | Tortoise scripts: battleground and miscellaneous scripts Tortoise's world names (not ported) |
| Stormwind Vaults: the instance script tests the entry constants (`if (NPC_BLACK_BRIDE) bride_killed = true;`), not the boss that died, so the first boss kill opens the vault door to Arc'tiras | TortoiseWoW: Stormwrought Ruins, Stormwind Vaults, Karazhan halls scripts |
| The Hands of Protection, Freedom and Sacrifice keep the blessing family flag (`0x10000000`), so `GetSpellSpecific` files them as Blessings: a Hand replaces the same paladin's Blessing on the target and the other way round, which the 1.17 change to Hands ruled out (reported on Discord) | TortoiseWoW: Hands do not replace the paladin's Blessing |
| Dark Iron Gunpowder Kegs (2020173) look only at the Alliance quest Darker than Iron (41677). Horde players cannot light one for Vile Dwarven Pigs (41682), whose 15 credits come from nowhere else | Tortoise scripts: Balor explosives, Northwind keg and the first caravan |
| Sprout Sproutling (36726, Idol of the Forgotten Wilds) summons a creature without a script: it fights what is near and never heals, although its Herbal Mend (36725) exists | The Sproutling of the Idol of the Forgotten Wilds heals |
| Damage over time goes on during Ighal'for's ritual, 48 seconds in which nobody can attack him: he dies before Mergothid is free, and the fight is over | TortoiseWoW: Stormwrought Ruins, Stormwind Vaults, Karazhan halls scripts |
| Arc'tiras adds Frost Nova to his spell list at 35% health and never takes it out: after a wipe he casts it from the start, and once more often with every try | TortoiseWoW: Stormwrought Ruins, Stormwind Vaults, Karazhan halls scripts |
| The Rune of Detonation and the Rune of Combustion go on ticking after Sorcerer-Thane Thaurissan's death | Tortoise scripts: Molten Core |
| 20 quest scenes run on the player's event queue. A player who leaves in the middle takes the timers along, and the scene's characters (Magus Ariden Dusktower is one) stay unselectable until the restart | Tortoise scripts: random_scripts_1; Tortoise scripts: random_scripts_3 |
| Varimathras comes to talk in To Catch a Rat (80722) and attacks the players around him | Tortoise scripts: random_scripts_1 (Tortoise's quests, events and NPCs) |
| Snowball gets enraged by 30 frost spells, which the patch notes took out | Tortoise scripts: world bosses and events from Tortoise's events/ |
| A control panel of A Deal Worth Taking (41762) that was used already opens an empty window | Merge Tortoise's changes to the zone scripts |

## Found by Simon4242's review

Simon4242 (`github.com/Simon4242`) had this branch reviewed and sent 35
findings. These are the confirmed ones that are in TortoiseWoW's own code
as well. Kill Command (41827) was left as it is: the pet strikes the
hunter's selected enemy, whichever enemy the hunter crit. The spell and its
text come from The Burning Crusade, where the crit only unlocks the command:
in CMaNGOS TBC (`KillCommand` in `ClassScripts/Hunter.cpp`) the crit sets a
caster aura state without a target, and the pet strikes its own victim, or
the hunter's target when it has none. That the strike lands from any
distance is TortoiseWoW's behaviour and stays as well.

| Problem in TortoiseWoW | Commit |
| --- | --- |
| Scarlet Citadel, Mariella: `CheckIfPlayerDied` ends the sacrifice phase inside its loop over `m_vPossibleVictim`, and `EndScraficePhase` clears that vector (the loop goes on over freed memory) | TortoiseWoW: Black Morass and Scarlet Citadel scripts |
| Mariella's sacrifice phase starts when nobody in the room can be sacrificed, and does not end when its victims leave the instance: she heals until the enrage | TortoiseWoW: Black Morass and Scarlet Citadel scripts |
| Mariella's void zone loop runs `i <= NUMBEROFSUMMONERS`: three void zones for the two it is set to | TortoiseWoW: Black Morass and Scarlet Citadel scripts |
| Scarlet Citadel, Ardaeus: evading calls `Reset`, which clears the list of his summoned guards, before `JustReachedHome` despawns the guards on that list; after a wipe they stay | TortoiseWoW: Black Morass and Scarlet Citadel scripts |
| Group finder: `PickRole` gives each player the first free role of tank, healer, damage in queue order. A tank/healer queued before a pure tank takes the tank's place, and five players who make a valid group get no offer | TortoiseWoW's group finder (LFT) |
| Group finder: an offer can take members of two existing groups, and `CompleteOffer` adds players one by one. When one cannot join (second premade, logged off, joined a group since), the offer is cancelled and the players added before stay in a group they never accepted | TortoiseWoW's group finder (LFT) |
| Item restore binds whatever `StoreNewItemInInventorySlot` returns. For a stackable item that can be a stack the player already had, which becomes soulbound as a whole | TortoiseWoW's PvP currency, custom merchants, item restore, raid trade, account binding |
| Item restore: rows older than 30 days are only deleted at startup; the list and the purchase have no age check | TortoiseWoW's PvP currency, custom merchants, item restore, raid trade, account binding |
| Hardcore death and level announcements read every online player's `HardcoreMessageLevel` from `m_variables` on the announcing character's map thread, while the owner's thread may write that map | TortoiseWoW's hardcore mode |
| A hardcore death reaches `characters.mortality_status` only with the next save, while the announcement and the `hardcore_deaths` row are immediate: after a crash in between the character is alive again | TortoiseWoW's hardcore mode |
| Character dumps leave out `character_aura_suspended`: a Supercharged Chronoboon Displacer arrives without its buffs and is consumed for nothing | TortoiseWoW: Chronoboon Displacer, race and name change tokens |
| The daily reset takes every daily with status complete: also one that is finished but not handed in yet. `RemoveQuest` takes it out of the quest log with its quest items, and the offline `DELETE` has no `rewarded` check | Daily quests |
| The talent reset removes Touch of Shadow (18791) and Burning Wish (18789), but not Demonic Sacrifice's other two buffs, Fel Stamina (18790) and Fel Energy (18792) | TortoiseWoW: talent reset removes the Demonic Sacrifice buffs |
| `XP::Gain` decides by the group's highest member whether the kill experience rates apply. With `Rate.XP.Kill` other than 1 a Turtle Mode member under a higher normal member gets the rate, and a normal member under a higher Turtle Mode member does not | TortoiseWoW's leveling challenges |
| Efflorescence ("replaced by another Druid") heals on every removal by stack: also when the druid replaces their own Rejuvenation or Regrowth with another rank | A refreshed HoT or replaced spell specific is removed "by stack" |
| Lock and Load's line for Aimed Shot is tested in X and Y only: a unit on the floor above or below the shot's path is hit | Hunter: TortoiseWoW's hunter spell scripts |
| `s_igniteContributions` is keyed by the victim's guid. A spawn has the same guid in every copy of its dungeon, so two groups in the same dungeon share one entry: threat shares of mages who are not there, and one Ignite's end erases the other's shares | Mage: TortoiseWoW's mage spell scripts |
| Ancient Rites: the spirit wolf's lunge damage (58247) is cast after `distance / 24` seconds, as a triggered spell without a range check. A wolf that takes a detour or never arrives bites from where it stands | Shaman: TortoiseWoW's shaman spell scripts |
| The raid loot trade window (`m_tradeAllowedUntil`, the allowed players) lives in the `Item` object only: a relog or disconnect within the ten minutes ends it | TortoiseWoW's PvP currency, custom merchants, item restore, raid trade, account binding |
| The quest reward and exploration messages show the experience that was computed, not what `GiveXP` gave: with experience off, for a sober Brewmaster or a Heroic character they name experience that was not given. A quest that brings the character to the level cap reports the cap's bonus money, which was not paid | Quest and exploration messages tell the experience that was given |

## Bugs in code TortoiseWoW shares with VMaNGOS

Found in VMaNGOS's own code while porting. TortoiseWoW's copy of that code
has the same problem (checked against `48cb227`), so each is listed with
the place in Tortoise.

| Problem in TortoiseWoW | Commit | Where in Tortoise |
| --- | --- | --- |
| The auction bid's funds check asks for the full offer. The high bidder raising their own bid pays only the difference, and a buyout costs the buyout price whatever was offered: bids the character can pay are refused (found by Simon4242's review) | Auction house: a bid needs the money it costs | `HandleAuctionPlaceBid`, `if (price > pl->GetMoney())` |
| Sending a mail writes three transactions (the item leaves the inventory, the mail, the sender's inventory and money): a failure in between loses the item or keeps money the mail already carries (found by Simon4242's review) | Mail: a sent mail is saved in one transaction | `HandleSendMailCallback` in `MailHandler.cpp` |
| A finished trade saves each side in a transaction of its own: a database failure or crash between the two keeps half a trade (found by Simon4242's review). The fix joins them only where one database worker orders both characters' saves | Trade: both sides are saved in one transaction where that is safe | `HandleAcceptTradeOpcode`, the two `SaveInventoryAndGoldToDB` calls |
| `CMSG_STANDSTATECHANGE` is handled in the map packet queue, `CMSG_CAST_SPELL` in the spell queue, which `Map::Update` works off first. A client that stands up and casts in the same frame (the ClassicAPI library's `autoStand`) has the cast checked while still sitting: "You must be standing to do that" | Stand-state changes are handled in the spell packet queue | `Opcodes.cpp`, `PACKET_PROCESS_MAP` for the opcode |
| `LootStoreItem::conditionId` has 16 bits: a loot row with a condition above 65535 looks up the cut number and is skipped, so the item never drops | Loot conditions above 65535 are read whole | `LootMgr.h:115`, `LootMgr.cpp:119` |
| With group loot everyone may open a corpse while an item above the threshold is in it. When its roll ends, or a member who does not have the turn closes the corpse, the lootable flag is not sent again: the corpse keeps sparkling for members who have nothing left in it and opens an empty window | A corpse stops sparkling when nothing is left for the player | `Group::CountTheRoll`; `DoLootRelease` in `LootHandler.cpp`, `HIGHGUID_UNIT` |
| Triage (6622, 6624) gives its credit to the whole group | Triage, Krug Skullsplit and Nefarian's corrupted totems | `npc_doctorAI::EndEvent` in `random_scripts_0.cpp` |
| Krug Skullsplit casts Mortal Strike on himself | Triage, Krug Skullsplit and Nefarian's corrupted totems | `npc_krug_skullsplit.h:279` |
| Nefarian's corrupted totems stay after the fight, and shamans under his class call put up more | Triage, Krug Skullsplit and Nefarian's corrupted totems | `boss_nefarian.cpp`, `JustDied` and `EnterEvadeMode` |
| A second row of one player in `corpse` ends every start of the server: `ObjectAccessor::AddCorpse` asserts that the player has none yet. Nothing in the table forbids a second row, and one stays behind when the server refused to load a corpse (type or position) and the player died again | VMaNGOS: Fix two server crashes: auction bid above buyout, second corpse row (#3632) | `ObjectMgr::LoadCorpses`, `Corpse::SaveToDB` |
| The training dummy drops an attacker who stopped hitting it, and Jaina one she teleported away, with `_removeAttacker`: the creature forgets the attacker, the attacker keeps attacking the creature. When the creature is gone, the server reads freed memory (the attack stop message names a guid made of garbage) | Training dummy and Jaina end an attack on both sides | `npc_training_dummyAI` in `random_scripts_0.cpp`, `npc_lady_jaina_proudmooreAI` in `dustwallow_marsh.cpp` |
| The collision height of Tauren and gnomes leaves out the scale of their look: 1.65 yards for a Tauren man, 2.23 in the client. The server counts him as swimming in 1.24 yards of water, the client lets him walk down to 1.67, and in between he cannot start Ghost Wolf, Travel Form, food or drink and loses Plainsrunning. In another form the server takes that form's height, the client keeps the character's own: a night elf man loses Travel Form in 1.25 yards of water and walks until 1.83 | Unit: the collision height follows the unit's scale | `Unit::UpdateModelData`, `Unit::GetCollisionHeight`, `Unit::GetMinSwimDepth` |
| A creature that loses an aura when its grid goes idle and gets it back when the next player arrives is shown to that player without it, for as long as they stay: the change was never queued, so the old value looks as if it had been sent. The Winter Revelers in the Auberdine inn stand there as untextured humans | Creatures reset in an idle grid reach the next player as they are | `ObjectGridStoper::Visit` in `ObjectGridLoader.cpp` |

## World data

| Problem in TortoiseWoW's world | Commit | Source |
| --- | --- | --- |
| 51 recurring events end between 2025 and 2031 (Hourly Bells already stopped; the Stranglethorn Fishing Extravaganza stops on 1 January 2027); July 4th starts on 4 June | Recurring events run through 2037 | Serajnik `8dc3e19`, `fe88df2` |
| Seven creatures stand inside models (a hut in Silverpine, a tree, a prison floor, a deck, a stilt hut, a cage, a table) | Seven creatures no longer stand inside models | Serajnik `97e18fb` |
| 35 NPCs have templates, quests, wares and trainer lists but no spawn (Alah'Thalas vendors, Darkgrovel trainers, 23 rares, Bao Mao, ...); 15 templates name equipment rows that are missing | 69 spawns the 1.18.1 world lost come back | Serajnik `97e18fb` |
| Four stable masters of the new zones (Leander Hering 62161, Farwyn Barleynight 62401, Badel Wildlance 62909, Hula Swiftmane 63058) have `npc_flags` 0: hunters cannot open their stables | Stable masters in Northwind, the Grim Reaches and Moonwhisper Coast open their stables | reported on Discord |
| The Grim Reaches update (`20260513233443_world.sql`) deleted 293 Loch Modan spawns and a later update restored a part: 91 are still missing (Ironband's Excavation Site with Boss Galgosh and Magosh, the island in the Loch, the Silver Stream Mine kobolds) | Loch Modan: 91 spawns TortoiseWoW's Grim Reaches update deleted come back | issues #554, #579; aloofbit `b6bfc4b` |
| Zalsu the Wanderer (62726, quest 41811), the Withered Cross (2020241, ends quest 41859) and the rare Moonfeather (61789) have templates and quests but no spawn | Zalsu the Wanderer, the Withered Cross and Moonfeather get their spawns | issues #664, #673, #572; herzeleid1337 `fd7eec0`, `a42a778` |
| Five class trainers of the Grim Reaches and Moonwhisper Coast lost the trainer flag, two more (Elder Krasheen, Horsekeeper Geringt) came without flag and list, Twinkie Boomstick has no list, Mayten Boomrifle no Mail | Nine trainers who taught nothing teach again | Serajnik `1983056`, `46aecdc` |
| Alah'Thalas Sentinel 2581365 floats 5.8 yards above the Windrunner Pier deck | Alah'Thalas Sentinel at Windrunner Pier stands on the deck | |
| Moon Priestess Amara's patrol (VMaNGOS's waypoints) walks through the Dolanaar inn over its furniture; the new route needs a `creature_movement.straight_path` column | Moon Priestess Amara's patrol no longer crosses the Dolanaar inn's furniture | |
| Suzi Test Object 1 (148500) links a spell focus as its trap: an error on every start | Suzi Test Object 1: drop the linked trap that is not a trap | |
| The loot rebuild (`20260511053220_world.sql`) lists some items twice per gameobject or item, once per group, and REPLACEs them into `gameobject_loot_template` and `item_loot_template`, which are keyed by (entry, item): 88 rows vanish. Gemstone clusters can open empty, High Quality Ammo Crates keep one of six groups, the Gordok Tributes, Knot Thimblejack's Cache and the Earthen Lieutenant's Trove lose a group. On Tortoise, keying both tables with `groupid` as well (as `creature_loot_template` already is) and loading the rebuild again restores them | Loot groups that TortoiseWoW's loot rebuild overwrote come back | UpsetLobster (the gemstone clusters) |
| Onu in Darkshore offers "Onu is meditating" (960) to every Alliance character at any time, and twice (960 and 961) during The Master's Glaive: quest 960 lacks its previous quest, its condition, its repeatable flag and its text | Onu is meditating: one quest at a time | VMaNGOS `c1db8e8f6` |
| About 200 old quests keep the chain data of VMaNGOS's 2019 world (previous and next quest, exclusive group) that VMaNGOS has corrected since: quests offered too early, twice (Mortal Champions at Kandrostrasz) or by the wrong NPC; 99 more have an outdated minimum level or method | Quest chains: VMaNGOS's current chain data where TortoiseWoW kept 2019's | VMaNGOS |
| About 1,240 old quests keep texts, objectives, rewards and requirements of VMaNGOS's 2019 world that VMaNGOS has corrected since (rewards, reputation, emotes, objectives, level limits, races, flags) | Quests: VMaNGOS's corrections since 2019 where TortoiseWoW kept the old data | VMaNGOS |
| Teleport: Alah'Thalas (52615) and Portal Effect: Alah'Thalas (52619) have no `spell_target_position` row | Teleport: Alah'Thalas and its portal arrive in Alah'Thalas | UpsetLobster |
| Balor, Northwind, the Grim Reaches, Gilneas and Moonwhisper Coast have no fishing loot and no fishing skill level: every catch is empty (the fix uses vanilla zones of the same level as a stand-in) | Fishing in Balor, Northwind, the Grim Reaches, Gilneas and Moonwhisper Coast | UpsetLobster (Gilneas) |
| Blackrock Mountain, Gillijim's Isle, Lapidis Isle, Tel'Abim, The Great Sea and North Sea have no fishing skill level: any skill catches something on every cast, and every cast logs that the area is not defined. The two seas have no fishing loot either. Moonwhisper Coast, a sea coast, has a lake's fish | Fishing levels for Tel'Abim and five more zones, sea fish on Moonwhisper Coast | UpsetLobster |
| Eight permanent Flares of Justice (181987) stand on one spot outside Stormwind's gate (`20260821154713_world.sql`, among the survival trainers' camps), so the signal of the quest Stormwind Rendezvous goes off for everyone who comes near; the quest's script summons its own | Stormwind's gate: the quest's signal flare is not a permanent object | |
| Twelve creatures on the Moonwhisper Coast (Blackroot furbolgs, three Moonstrider Fledglings, a Nightpelt Cub, an Arcane Infused Gardener) spawn 1.3 to 3.6 yards inside the terrain and find no path in a fight | Twelve creatures on the Moonwhisper Coast no longer spawn inside the ground | found while testing the navmesh |
| Warden Thelwater's summon script for the Stockade jailbreak (171902) and the rioters' walk scripts (504301-504303) hold every row twice, with a despawn type that keeps them until they die: 14 Defias rioters instead of 7, and they pile up every half hour | Stockade jailbreak: seven rioters who leave again | |
| Enticing Negolash (619): the 20 objects of the feast on the Ruined Lifeboat are missing, and the quest's script respawns object 0 twenty times | Enticing Negolash: the feast lies on the lifeboat | |
| 470 goods are missing at 164 vendors, 13 of them sell nothing at all (three vendors of the Winter Veil Vale, Innkeeper Shyria's Valentine goods, Simple and Star Wood, the food and reagents of the officers' quarters) | Vendors: 476 goods at 164 vendors are for sale again | VMaNGOS (302), pfQuest-turtle `0bc7bf4` (174) |
| The Lunar Festival and Love is in the Air are switched off (`disabled` 1 in `game_event`), so Testaments Of True Love (41274) cannot be done | Game events: the Lunar Festival and Love is in the Air take place | VMaNGOS |
| 52 creatures and 65 objects are missing at their places. Frosty (50661) stands nowhere, and his talk is the only way into the Winter Veil Vale (map 813). Grommash Hellscream, Rethevus, the Black Tooth Grin's officers, the pirate camp in Azshara, books, eggs, mushrooms and the spell focus of the Dreamsight Gem are missing too, so 13 quests cannot be done. Six creatures have no loot list | 52 creatures and 65 quest objects the 1.18.1 world lost come back | pfQuest-turtle `0bc7bf4` |
| Nine quests have a goal that nothing counts: 41397, 41398, 41547, 41649, 41745, 41861, 41956, 41962, 41963. Nobody gives or takes Free Merchandise (41815) | Nine quests that nothing gave credit for can be completed | quest texts; how the scenes run is an estimate, see [review_wanted.md](review_wanted.md) |
| An Unusual Interference (41652) has no quest giver. Its text is what a listener of the Everlook Broadcasting radio hears | The radio offers An Unusual Interference | quest text |
| More than 60 changes that the patch notes since August 2025 name are not in the world, because the first dump is older. Loot and goods: Black Lotus, Broodcommander Axelus, Talen (3846) drops trade goods, half of the catches in the Undercity and on three isles are empty, Meilosh lacks two goods | Loot, goods and items: corrections from the 1.18.1 patch notes | patch notes |
| The same for quests: The Icy Menace (50321) wants four players of the original realm as targets, To Survive in the Jungle, Core of the Elements, The Wrath of Malgan, a lost orphan's whistle cannot be replaced | Quests: corrections from the 1.18.1 patch notes | patch notes |
| The same for people, creatures and objects: Baron Bloodbane, Bookie Herod, the Hillsbrad Tailor, Nemasra and Grammon stand nowhere, immunities, guards, sizes, copper veins in the Deadmines, Nadia Geringt sells horses to everyone, Benedict's Chest calls a marine at every opening | People, creatures and objects: corrections from the 1.18.1 patch notes | patch notes; VMaNGOS; pfQuest-turtle |
| 2,697 creatures and 287 objects of the new zones, dungeons and raids were placed by hand and come back after 300 seconds. The original realm has 2 minutes for most creatures, 10 for elites, 15 minutes to 36 hours for veins, herbs and chests, seconds for quest objects and 7 days in raids | Respawn times of the original realm | pfQuest-turtle `0bc7bf4` |
| Seven kinds of Spitelash naga in Azshara use none of their abilities (the script `mobs_spitelashes` only knows the polymorph quest) | Spitelash naga: VMaNGOS's abilities | VMaNGOS |
| City guards and the guards of the starting areas do not know the survival trainers | City guards show the way to the survival trainers | patch notes |
| 175 creatures of the original game fight and talk as in VMaNGOS's 2019 world: 59 of them do nothing at all, others miss abilities, lines or never run away, 20 use the old random spell script | Creatures of the original game: VMaNGOS's corrected fights | VMaNGOS |
| Cho'Rush the Observer (14324) rolls priest, shaman or mage, and his script loads the weapon that goes with it (12070 to 12072), but no such rows exist: he always holds the mage's staff. VMaNGOS has the same fault | Cho'Rush the Observer holds the staff of the class he rolled | found by Kalistoking (MCM core, `mod-dire-maul`); the staffs from CMaNGOS |
| Timbermaw Hold (map 819) has no instance script, no reset time and no spells for its enemies: the bosses only strike, the barrier (300606) stays shut, and Ursol and Peroth'arn stand nowhere. The bosses have the health of a scaled-down raid, for example Karrsh 526,640 of 1,316,600 | Timbermaw Hold: the ten bosses and their company fight | combat log of a full raid |
| The Tower of Karazhan (map 814) has no way in, no instance script and 298 of its 523 creatures are missing; 29 kinds of enemies only strike. Rupturan has no abilities, Mephistroth stands nowhere, the Queen of the chess event and the Doom of Medivh are missing, and Sanv Tas'dal opens the rift at 50% health instead of 40%. Incantagos drops his Ley-Beam on himself instead of on the tank. The hunt for the Gemstone of Zhan has no script and most of its objects are not placed, so nobody can finish the Scepter of Medivh; Pa'dal only talks; the Tower key opens nothing | Tower of Karazhan: the ways, the missing enemies and the last two bosses | combat logs of three full raids, a recording of the hunt |

## Extractors and map data

These change the server's collision, line of sight, liquid and navigation
data. They need a new extraction.

| Problem in TortoiseWoW | Commit | Source |
| --- | --- | --- |
| Placements in the edited map files reuse unique ids; the assembler keeps one model per id, so 210 buildings and about 8,400 doodads have no collision, line of sight or navmesh (the Dark Iron towers above the Slag Pit) | Vmap extractor: placements that share a client id keep their own spawn id | issue #675; Cilverkrow's twow-core `f110c77` fixes it in the assembler |
| A model is only in the tiles whose ADT lists it: 144 buildings are missing from 220 tiles (no navmesh in Stormwind Keep, the Slag Pit, Blackrock Mountain) | Vmap assembler: a model is listed in every map tile it reaches into | PR #679 finds the cause; this is the fix proposed there |
| A WMO placement's bound is the ADT's, not its collision's: Michael Serajnik counted 107 placements whose collision reaches more than half a yard past it | Vmap assembler: a WMO placement's bound holds all of its collision | Serajnik `8e54352` |
| Submerged WMO passages (Fray Island, Karazhan Crypt shaft, two caves) have no water | Vmap extractor: submerged WMO passages hold water | Serajnik `bba6ac6` |
| Liquid cells the client draws dry are extracted as water | Map extractor: liquid cells the client draws dry are dry | Serajnik `29aa60b` |
| Models with the same file name in different folders share one file (the custom farm's walls on every stock farmhouse) | Vmap extractor: models that share a file name get a file each | PR #610 |
| The edited WDT/ADT files (no MWMO, version 19, MCLQ offsets out of the chunk, garbage MH2O) are handled by dropping checks instead of reading them | Extractors: read TortoiseWoW's Noggit-edited map files | |
| A map chunk with any dark water loses its whole navmesh, dry shore included: 619 spawns on the two continents (the furbolg camp at the lake in northern Felwood, Camp Mojache, the Plaguelands' coast) cannot path and stand still in a fight | MoveMapGen: the shore of deep water keeps its navmesh (ground down to 60 yards below the surface is kept) | Thaldran named the Felwood camp; VMaNGOS has the same code |
| A map tile's navmesh is built from 25 x 25 sub tiles whose outlines are simplified one by one, so a narrow passage across one of the lines between them is often not linked: stairs, doorways and ramps end there, and creatures behind them stand still in a fight (202 spawns on the two continents: the way into Jaedenar, the crypt at Raven Hill, the tower path at Razor Hill, parts of Balor) | MoveMapGen: narrow passages across a sub tile line stay open | found while looking into Peter Turbo's report about Balor; VMaNGOS has the same code |
| Recast numbers a mesh's edges with 16 bits, so a map tile with more than 65535 edges loses links at random: about 4,000 in the two big tiles of Upper and Lower Karazhan | Recast: meshes with more than 65535 edges keep all links | found while comparing the rebuilt navmesh with the old one; VMaNGOS and current Recast have the same code |
| MPQ list files are read past their end; a failed extraction exits 0; files outside DBFilesClient count as DBCs; a navmesh that failed to initialize is used | Extractors: read MPQ list files without reading past their end; Map extractor: exit with an error when the extraction fails; Map extractor: only DBC files in DBFilesClient count as DBC files; MoveMapGen: a navmesh that failed to initialize is not used | Serajnik `43b9986`, `c4451bb`, `1f6b19b`, `9154235` |

## TortoiseWoW pull requests merged and tested here

Open or closed without a merge on TortoiseWoW; each runs on this branch.

| PR | What | Commit |
| --- | --- | --- |
| #613 | Yearly events count leap days wrongly and start a day late | Yearly events: count only the leap days after the start |
| #671 | `.quest complete` leaves spell-cast objective counters at 0 | Quests: .quest complete fills spell-cast objective counters |
| #678 | Dragonmaw Retreat's Reserve Gate never opens. The PR looks the gate up by guid in `OnObjectCreate`, which finds nothing there: this commit opens the object it is given | Dragonmaw Retreat: the Reserve Gate opens when Zuluhed the Whacked dies |
| #680 | Long paths run out of A* nodes | Pathfinding: an A* node pool of 8192 for long paths |
| #610 | Models that share a file name | Vmap extractor: models that share a file name get a file each |
| #668 | Transmog of loaded player dumps, GM item commands and replicas | Transmog: a loaded dump starts without looks, GM item commands refuse replicas |
| #590 (closed) | Ardaeus reads past his spawn point arrays | Scarlet Citadel: Ardaeus's call for help stays inside his spawn points |
| #592 (closed) | Pusillin's spell timer starts uninitialised | not needed: VMaNGOS's database version of Pusillin replaces the script |
| #594 (closed) | Black Morass summons An Unknown Entity twice | Black Morass: one An Unknown Entity per instance |

## VMaNGOS fixes TortoiseWoW does not have

TortoiseWoW took VMaNGOS changes by hand up to about mid-2024. VMaNGOS's
`development` has gained over a thousand commits since then (pathing,
creature AI, waypoints, line of sight, spells, data). This branch has all of
them. They are not listed here, since they are VMaNGOS's own work:
`git log development` shows them, and `docs/turtle-port/turtle_hunks.tsv`
shows which parts of Tortoise's upload were VMaNGOS code to begin with.

## Keeping this list

A commit that fixes something TortoiseWoW also gets wrong, or that takes in
an unmerged TortoiseWoW pull request, adds its row here in the same change
(this file belongs to the branch's first commit; see `AGENTS.md`, "The
commit series"). Remove a row when TortoiseWoW fixes the problem itself.
