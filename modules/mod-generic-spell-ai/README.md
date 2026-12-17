# mod-generic-spell-ai

The Tortoise generic creature AI `generic_spell_ai` (Tortoise core `src/game/AI/GenericSpellAI.cpp` and `.h`, Nostalrius /
Giperion) for the MCM core. A creature whose `script_name` is `generic_spell_ai` casts the spells of its Tortoise template
columns `spell_id1..4`, with the rules the Tortoise body deduces from each spell:

| spell data | target | first cast after aggro | repeat |
|---|---|---|---|
| heal effect (10) | lowest-health friend in the spell's max range missing at least heal/4; skipped when the heal would overheal a target above 50 % | 0 | 10-20 s |
| positive spell | self | 0 | 10-20 s |
| minimum range >= 2 yd | first of the top ten on the threat list inside the spell's range | 0 | 10-20 s |
| otherwise | current victim | 0 | 10-20 s |
| category 21 (enrage) | self | 60 s | 10-20 s |
| category 44 (charge) | as minimum range | 0-1 ms | 10-12 s |
| category recovery > 1.5 s | as above | 0-5 s | the category recovery |
| summon guardian | as above | as above | the spell's duration |
| divine shield type attributes | as above | 30-50 s | 180-240 s |

Every creature whose spells all have a minimum range over 2 yd starts each spell at 0-3 s instead. An aura spell is not cast
while the target has it, a charm/possess spell only with more than one creature on the threat list, a spell with a target aura
state only when the target has it; a skipped spell is checked again after 500 ms. A spell broken by damage cast on a target
other than the victim drops that target's threat and turns to the second on the threat list. The creature melees as usual.

The MCM core's `creature_template` has no `spell_id1..4`: the conversion carries the Tortoise values in the world table
`tw_x_creature_template`, which the module reads once at startup (the row of the content patch). Without that table the
creatures cast nothing. Spell lists (`spell_list_id`) and EventAI of such a creature are not run, as on Tortoise.

`mod-generic-spell-ai.Enable = 0` registers nothing.

Source files: `GenericSpellAI.h`, `GenericSpellAI.cpp` (the Tortoise body in `namespace mod_generic_spell_ai`; shims: the
template spells come from `tw_x_creature_template`, the guardian duration from `SpellEntry::CalculateDuration()`),
`mod_generic_spell_ai_loader.cpp`. `mod-stormwind-vaults` keeps its own copy of the class for its bosses.
