# Review wanted: open questions about 1.18.1 content

This branch (`tortoise-1181`) takes a fix from another fork of the Tortoise
core only when a second source confirms it: VMaNGOS's world, the 1.18.1
client's own data, pfQuest-turtle's database (extracted from the original
realm) or a bug report with evidence. The claims below have no second source
yet, so they are not on the branch.

If you played the original 1.18.1 realm, have screenshots, videos, packet
logs or database pages from it, or know the code in question, your answer
decides the item.

- **How to answer:** reply where this page was linked, with the item's
  number. This fork has no issue tracker.
- **What counts:** a screenshot or short video is best. "I remember that
  ..." helps too; say that it is from memory.
- **Names:** herzeleid is `herzeleid1337/tortoise-wow`, branch `dev`.
  Serajnik is `mserajnik/tortoise-wow`, branch `pre-hardfork`, with data
  from Capybara Paradise. Issue and PR numbers are TortoiseWoW's.

What the branch already fixed is in [tortoise_fixes.md](tortoise_fixes.md).

## Vendors, trainers and spawns

### 1. Anna Lacroix: what does she sell?

- **Claim:** the Syndicate Quartermaster (80946) sells 13 reputation items
  ([issue #607](https://github.com/tortoise-wow/tortoise-wow/issues/607), [PR #608](https://github.com/tortoise-wow/tortoise-wow/pull/608), [herzeleid `fd7eec0`](https://github.com/herzeleid1337/tortoise-wow/commit/fd7eec0b4f4c9b46aa980a9ad6f0bab4b6734f54)).
- **Here:** she sells the mask (81080) only. pfQuest-turtle lists nothing
  else at her, and Tortoise's maintainer found no evidence for more.
- **Question:** what is in her vendor window on the original realm, and at
  which Syndicate standing?

### 2. Taeldras Seastrider: where does he stand?

- **Claim:** the weaponsmith (62097) belongs in Alah'Thalas
  ([herzeleid `a5b8d75`](https://github.com/herzeleid1337/tortoise-wow/commit/a5b8d759690c36d99796f5d5ae2f810ba3d8f1a8)).
- **Here:** he has a template and wares but no spawn. pfQuest-turtle has no
  position for him, and Serajnik's restored spawns leave him out.
- **Question:** does he stand anywhere on the original realm, and where?

### 3. Sakgoth Ironjaw and Duln Ashtotem: which service?

- **Claim:** Sakgoth Ironjaw (62032, "Trainer of Arms") is a trainer and
  Duln Ashtotem (63054, "Grimtotem Envoy") a stable master
  ([Serajnik `46aecdc`](https://github.com/mserajnik/tortoise-wow/commit/46aecdcd58cb54419d11ee382797f667da60ed74)).
- **Here:** both only talk and give quests.
- **Question:** what do they offer on the original realm? For Sakgoth: which
  skills does he teach?

### 4. Class trainers: costs and required levels

- **Claim:** the class trainers' costs and levels are wrong.
  [herzeleid `ac0eb11`](https://github.com/herzeleid1337/tortoise-wow/commit/ac0eb1147c101c134ed5c79b23bda93344ae0ece) sets vanilla's values, [Serajnik `2ffa85a`](https://github.com/mserajnik/tortoise-wow/commit/2ffa85ab239c2cc0c1fc5310e3615649938060e9) sets Capybara
  Paradise's. The two do not agree with each other.
- **Here:** TortoiseWoW's rebuilt lists. The required levels follow the
  1.18.1 client's spell data.
- **Question:** screenshots of a class trainer's window on the original
  1.18.1 realm, with the costs and the character's level visible. Spells that
  1.18.1 moved to another level are the most useful.

### 5. Slam and other lessons missing on some trainers

- **Claim:** some trainers lack single lessons ([herzeleid `ac0eb11`](https://github.com/herzeleid1337/tortoise-wow/commit/ac0eb1147c101c134ed5c79b23bda93344ae0ece)).
- **Here:** 11 of 36 warrior trainers do not teach Slam. Serajnik's
  comparison with Capybara Paradise's lists found no missing lessons beyond
  the nine trainers this branch restored.
- **Question:** does every warrior trainer on the original realm teach
  Slam, the ones in the starting areas too?

### 6. Quest NPCs that stand nowhere

31 creatures of the 1.18.1 additions start or end a quest but have no spawn.
Some are summoned by a script or an event and are fine that way. For nine,
pfQuest-turtle has a position, so they can be added from it: Thaldon Thunderbrew (62201), Hal'togg Hornfang (62202), Brewfest Reveler (62205), Brewfest Reveler Brendo (62208), Ralwen Ivon (62582), Rethevus (62741), Rubertus Wildbrand (63205), Fahesa Steelweaver (63207), Esoch Steelweaver (63208).

**Question** for the others: where do they stand on the original realm, or
what summons them?

| Entry | Name | One of their quests |
| --- | --- | --- |
| 60669 | Tyrande Whisperwind | Word to the High Priestess (42091) |
| 60679 | Spirit of the Turtle | Celebrations of a Bountiful Year (39978) |
| 60683 | The Greater Spirit of Harmony | United in Cooperation (39977) |
| 60972 | Bogpaw Truthsay | Dragonkin Annoyance! (40683) |
| 61053 | Chen Stormstout | A Pandaren Brewmaster (40684) |
| 61054 | Stormwind Commoner | A Pandaren Brewmaster (40684) |
| 61055 | Orgrimmar Commoner | The Return of Stormstout (40685) |
| 61138 | Jamey | A Programmer? (40747) |
| 61612 | Postworker Katya Hastings | A Letter From Gadgetzan (41099) |
| 62105 | Malorne | Under The Vibrant Moonlight (41398) |
| 62611 | Anthoros Fallwind | Gamemaster's Boons (41743) |
| 65019 | Chromie | Return to Kheyna (80409) |
| 80100 | Nert Blastentom | A New Ad-Venture (80100) |
| 80101 | Sprat Nozzleton | Venture Vultures (80101) |
| 80129 | Imp | Fancy Letter (80118) |
| 80202 | Kathy Wake | Clearing Out Vermin (80203) |
| 81041 | Kheyna Spinpistol | A Glittering Opportunity (80395) |
| 91243 | Gowlfang | Reunite Tribe-Tribe! (40679) |
| 91299 | Little Grizlik | Grizlik's Wish (55050) |

## Behaviour on the original realm

### 7. Rift Tear: does the enchant bind the item?

- **Claim:** an item enchanted with Rift Tear stays tradable ([issue #685](https://github.com/tortoise-wow/tortoise-wow/issues/685),
  [herzeleid `ab1e407`](https://github.com/herzeleid1337/tortoise-wow/commit/ab1e4079a44a4e89a44c046edc8e99ae31a46493)).
- **Here:** it binds. The 1.18.1 client's own enchantment data (449) has the
  soulbound flag.
- **Question:** does the item become soulbound on the original realm?

### 8. Dabbling In Darkness and Creature of the Void

- **Claim:** the goblin warlock quest "Dabbling In Darkness" does not lead
  into "Creature of the Void" ([issue #571](https://github.com/tortoise-wow/tortoise-wow/issues/571)).
- **Here:** Gan'rul Bloodeye offers Creature of the Void (1501) to goblin
  warlocks with or without the first quest. Not played through.
- **Question:** what exactly fails, on which core, and at which step?

### 9. The Touch Of Zanzil: quest text

- **Claim:** the quest's text misleads the player ([issue #686](https://github.com/tortoise-wow/tortoise-wow/issues/686);
  [herzeleid `ab1e407`](https://github.com/herzeleid1337/tortoise-wow/commit/ab1e4079a44a4e89a44c046edc8e99ae31a46493) rewrites it).
- **Here:** TortoiseWoW's text, unchanged.
- **Question:** what does the quest log say on the original realm? A
  screenshot settles it.

### 10. Sap and Blind: weapon procs and poisons

- **Claim:** Sap and Blind must not trigger weapon procs or poisons
  ([herzeleid `1992010`](https://github.com/herzeleid1337/tortoise-wow/commit/19920102e37691840fdf4710a958d705fb1c37a4)).
- **Here:** they can, as in VMaNGOS, whose proc rules follow 1.12 evidence.
- **Question:** is there evidence from 1.12 or the original realm that a
  Sap or Blind applies a poison or triggers a weapon enchant, or that it
  never does?

### 11. Whitemane and Mograine: when can they be looted?

- **Claim:** the first boss's corpse stays locked until both are dead
  ([herzeleid `0ad33b4`](https://github.com/herzeleid1337/tortoise-wow/commit/0ad33b49fc79cf1ecca318923912ca345957f0e8)).
- **Here:** VMaNGOS's script, unchanged.
- **Question:** is there a problem to fix (Mograine looted before his
  resurrection, loot lost), and how did the original realm handle it?

### 12. Fear: movement and animations

- **Claim:** feared units cower between runs, pause 750 to 1500 ms, keep
  speed bonuses from the first run and do not break on fully absorbed damage
  ([herzeleid `c55bdba`](https://github.com/herzeleid1337/tortoise-wow/commit/c55bdba1a69cf91dfbe32fcd496c6970f7693ffc)).
- **Here:** VMaNGOS's fear movement.
- **Question:** which of these points can be shown for 1.12 or the original
  realm (videos), and which are a matter of taste?

### 13. Greetings outside holidays

- **Claim:** NPCs whose gossip menu has only holiday texts need a default
  text, and NPCs without any text say "Greetings, $N." ([herzeleid `ac0eb11`](https://github.com/herzeleid1337/tortoise-wow/commit/ac0eb1147c101c134ed5c79b23bda93344ae0ece),
  [herzeleid `a5b8d75`](https://github.com/herzeleid1337/tortoise-wow/commit/a5b8d759690c36d99796f5d5ae2f810ba3d8f1a8)).
- **Here:** the Stormwind menus 9020, 9026, 9377, 9380 and 9486 carry
  holiday texts only, so their NPCs show no greeting on a normal day.
- **Question:** what do these NPCs say on a normal day on the original
  realm?

### 14. A Stormwind guard patrol

- **Claim:** one Stormwind patrol route is broken ([herzeleid `ac0eb11`](https://github.com/herzeleid1337/tortoise-wow/commit/ac0eb1147c101c134ed5c79b23bda93344ae0ece) repairs
  it).
- **Here:** VMaNGOS's waypoints, unchanged.
- **Question:** which patrol is it, and where does it get stuck?

### 15. Naxxramas above the Plaguelands: height

- **Claim:** the necropolis (object 181056, spawn 45843) floats too low at
  139 and belongs at 250 ([herzeleid `1992010`](https://github.com/herzeleid1337/tortoise-wow/commit/19920102e37691840fdf4710a958d705fb1c37a4)).
- **Here:** 139, as in VMaNGOS's world.
- **Question:** how does it look from Light's Hope Chapel in the 1.18.1
  client: does that client's model need another height than 1.12's?

### 16. Zalsu the Wanderer's greeting, a second cross and bouquets

- **Claim:** Zalsu has a greeting text, and the grave in Elwynn has a
  second Withered Cross and bouquets ([herzeleid `fd7eec0`](https://github.com/herzeleid1337/tortoise-wow/commit/fd7eec0b4f4c9b46aa980a9ad6f0bab4b6734f54)).
- **Here:** Zalsu and one cross stand at pfQuest-turtle's positions; the
  text and the extra objects have no source.
- **Question:** what does Zalsu say on the original realm, and what stands
  at the grave?

## Needs a test in game

### 17. Shaman and Warrior set bonuses

- **Claim:** several raid, PvP and Ruins of Ahn'Qiraj set bonuses do nothing
  or the wrong thing ([herzeleid `a7646cb`](https://github.com/herzeleid1337/tortoise-wow/commit/a7646cbcc129488230be0956f8bbed223beb3a8f), [herzeleid `8219e2a`](https://github.com/herzeleid1337/tortoise-wow/commit/8219e2a152b1d9acdf9ed46425c37ff5af948b76), [herzeleid `803a79f`](https://github.com/herzeleid1337/tortoise-wow/commit/803a79f41ca26c7394e1cbabe1d82b7ad2d9f6a1)).
- **Here:** not tested set by set.
- **Question:** which bonus fails for you on this branch or on the Tortoise
  core? Name the set, the number of pieces and what happens.

### 18. Mage: Accelerated Arcana

- **Claim:** the cooldown reduction ignores cast speed modifiers
  ([issue #374](https://github.com/tortoise-wow/tortoise-wow/issues/374), open, from Tortoise's maintainer).
- **Here:** not tested.
- **Question:** how does the talent behave on the original realm: the
  cooldown with and without a haste effect?

### 19. Vendors: gold cap and distance

- **Claim:** a sale that would pass the gold cap loses the excess
  ([herzeleid `175e6e2`](https://github.com/herzeleid1337/tortoise-wow/commit/175e6e2641ab0f196df62912cfdbb6549f5e4559)), and a vendor clicked from too far away answers "This
  merchant doesn't like you" ([herzeleid `7bec3a3`](https://github.com/herzeleid1337/tortoise-wow/commit/7bec3a36e840c06e4407d189b46aa0842eaabb4a)).
- **Here:** both as in VMaNGOS, which has the same behaviour.
- **Question:** a review of the two patches is welcome: are they right for
  1.12 clients?

### 20. Black Ash Coalpits: exploration experience

- **Claim:** the goblin starting area gives no exploration experience
  ([herzeleid `90ab416`](https://github.com/herzeleid1337/tortoise-wow/commit/90ab41664e8de580f485b6d5a0855a15eb2994ad)).
- **Here:** it gives experience, unlike the other starting areas.
- **Question:** did discovering it give experience on the original realm?

### 21. Gilneas: drop rate of items 61680 and 61681

- **Claim:** the two items drop at 3% each ([herzeleid `1992010`](https://github.com/herzeleid1337/tortoise-wow/commit/19920102e37691840fdf4710a958d705fb1c37a4)).
- **Here:** 6% each.
- **Question:** what does the original realm's database page say?

### 22. Nine quest scenes written from the quest texts

- **Claim:** none; TortoiseWoW's data has these quests, creatures and spells,
  but not the step that counts the goal. The branch fills it in from the quest
  texts and similar 1.12 scenes ("Nine quests that nothing gave credit for can
  be completed").
- **Here:** The Eternal Sleeper (41397) calls Vithekus from the brazier. Under
  The Vibrant Moonlight (41398) calls Malorne, and the Nightmare Pursuer
  attacks him 10 seconds later. The Dreamer's Challenge (41861) ends when
  Rethevus has 20% health left and fails after 10 minutes or 40 yards away.
  Rabine's blessing for Fangorn (41963, 41962) lasts an hour. An Unusual
  Interference (41652) is offered 30 seconds after the radio was switched on.
  The lines with text ids from 8100000 and 9100000 are the branch's own.
- **Question:** how did these scenes run on the original realm, and what did
  the characters say?

### 23. Which way the restored creatures and objects face

- **Claim:** none; pfQuest-turtle lists places without a height or a direction.
- **Here:** 52 creatures and 65 objects stand at its places. Their direction is
  an estimate, and so is the gold of two creatures without a loot list (62063,
  62619).
- **Question:** does one of them look wrong to you (Frosty in the seven cities
  at Winter Veil, Grommash Hellscream, the pirate camp in Azshara)?

### 24. How the Sproutling heals

- **Claim:** the notes of 2025-08-15 and 2025-08-27: the Sproutling of the Idol
  of the Forgotten Wilds attacks nobody, heals allies and scales with the
  druid's healing power.
- **Here:** it stays where it sprouted and casts Herbal Mend (36725, 80 to 110
  plus the druid's healing power) on the most wounded of the druid and the
  group, five times in its 12 seconds.
- **Question:** did it heal players outside the group, and did it follow?

### 25. Values the patch notes do not name

- **Claim:** the notes say that something was changed, not to what.
- **Here:** Schematic: Enchanted Thorium Shells drops from Cannon Master Willey
  at 6%, the elite murlocs of the Vile Reef come back after 10 minutes instead
  of 30, Sha'ni Proudtusk's spirit stays 5 minutes instead of one, and four
  quests of Northwind (41637, 41680, 41681, 41691) have the level of the part
  before them.
- **Question:** do you know the original's values?

## Keeping this page

An item leaves this page when it is decided: ported (then it is in
[tortoise_fixes.md](tortoise_fixes.md)) or declined with the evidence in the
commit that removes it. New unconfirmed claims are added with their links.
