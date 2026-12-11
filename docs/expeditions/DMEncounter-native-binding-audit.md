# Ported-root native script binding audit

Read-only inspection of the local isolated world fixture before the new DM world migration. No production state was changed. Direct positive/negative bindings, spell-rank membership and inherited negative-first-rank assignments were checked for every root below. All three queries returned zero native rows.

| Root | Mechanism | Native binding | Rank/inherited binding | Runtime policy |
|---:|---|---|---|---|
| 47773 | Firebomb | None | None | Only exact DM script names accepted; unexpected native binding excludes this root |
| 56908 | Flame Breath | None | None | Only exact DM script names accepted; unexpected native binding excludes this root |
| 28794 | Rain of Fire | None | None | Only exact DM script names accepted; unexpected native binding excludes this root |
| 61924 | Lava Burst | None | None | Only exact DM script names accepted; unexpected native binding excludes this root |
| 28478 | Frostbolt | None | None | Only exact DM script names accepted; unexpected native binding excludes this root |
| 47772 | Ice Nova | None | None | Only exact DM script names accepted; unexpected native binding excludes this root |
| 62597 | Frost Nova | None | None | Only exact DM script names accepted; unexpected native binding excludes this root |
| 49034 | Blizzard | None | None | Only exact DM script names accepted; unexpected native binding excludes this root |
| 68982 | Phantom Blast | None | None | Only exact DM script names accepted; unexpected native binding excludes this root |
| 57942 | Shadow Bolt Volley | None | None | Only exact DM script names accepted; unexpected native binding excludes this root |
| 71001 | Death and Decay | None | None | Only exact DM script names accepted; unexpected native binding excludes this root |
| 16856 | Mortal Strike | None | None | Only exact DM script names accepted; unexpected native binding excludes this root |
| 15578 | Whirlwind | None | None | Only exact DM script names accepted; unexpected native binding excludes this root |
| 72149 | Shockwave | None | None | Only exact DM script names accepted; unexpected native binding excludes this root |
| 53509 | Pound | None | None | Only exact DM script names accepted; unexpected native binding excludes this root |
| 15284 | Cleave | None | None | Only exact DM script names accepted; unexpected native binding excludes this root |
| 8599 | Enrage | None | None | Only exact DM script names accepted; unexpected native binding excludes this root |

The world update installs17 `spell_dm_cast_lifecycle` bindings and the scoped destination adapter bindings. It deletes/recreates only those exact module-owned script names for those exact root IDs; unrelated native bindings are preserved. `AvailableEncounterMechanics()` checks the loaded effective bindings again, after SpellMgr/rank loading, so a later native binding is not assumed safe from this earlier fixture report.

Native casters have no DM AI generation and these scripts do not alter them. The caster AI explicitly prevents native difficulty remapping, so an approved root cannot turn into an unchecked heroic child. Runtime SpellInfo effect/category/trigger/area checks remain additional gates; this binding report alone is not a combat validation.
