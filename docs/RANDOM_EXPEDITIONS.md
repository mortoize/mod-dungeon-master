# Random Expeditions

This fork extends [trauntrow/mod-dungeon-master](https://github.com/trauntrow/mod-dungeon-master).
It targets the AzerothCore Playerbot branch and retains the upstream AGPL v3 license.

## Starting a run

Talk to the Dungeon Master and choose **Begin a Random Expedition**:

1. Select **Party (1–5 players)**, **Raid (10 players)** or **Raid (25 players)**.
2. Select **Normal**, **Heroic** or **Mythic** independently of group size.
3. Review the roster, equipped item level, entry requirements and equipment reward band.
4. Select **Enter Random Instance**. The map, theme, enemy models and boss loadouts are rolled now.

Only the group leader starts a run. Every member must be online, alive, outside instances and out of combat.
Bots count toward group power, levels, equipment and capacity. Raid modes require a raid group. Party requires a party or solo character; convert the group first.
A smaller raid can be allowed in configuration, but it retains the selected raid mode's full combat budget.
Existing normal instance bindings are preserved: a map with a binding on any participant is skipped.
Native access requirements still apply. Recommended dungeon level is not used as an artificial entry restriction.

The initial raid scenery catalog contains Onyxia's Lair, Molten Core and Naxxramas.
These are isolated generated encounters, not reproductions of their original boss scripts.
The native raid scripts and native creature AI do not run inside reserved expedition instances.
A conservative party map allowlist excludes vehicle- and scripted-event-dependent layouts.
Ordinary dungeons and raids outside Dungeon Master sessions keep their own scripts and AI.

## Temporary teleport

- `.dm out` returns you to your own position saved before the expedition.
- `.dm in` returns you to the **same instance**, at its safe entrance.
- `.dm leave` ends the expedition, with no completion reward; leader only.

The in-instance Dungeon Master and city Dungeon Masters expose the same actions.
Commands can be placed in ordinary client macros. No addon or client modification is required for these commands.
The stock Dungeon Finder eye menu is not advertised as integrated: it expects a native LFG group/dungeon state.
The custom teleport service supports all three expedition sizes without changing normal RDF state.

Teleport is blocked while dead, in combat, while the expedition group is fighting, while falling/in a vehicle,
or while another teleport is pending. Re-entry requires the original group and the exact reserved instance binding.
A temporary exit does not reroll enemies, loot or difficulty. It does not overwrite your original return point.
Players already outside are not pulled back to the entrance position when the expedition ends.
An empty instance is retained for a configurable absence period (15 minutes by default).
Challenge timers continue while outside. Reconnecting during that period can resume the same run.
Generated instance save data is marked separately; after a server restart, orphaned runs eject players safely.
Full combat-state continuation across a server restart is not supported.

## Scaling and rewards

Each mode/difficulty pair has an independent profile:

`DungeonMaster.Expedition.<Party|Raid10|Raid25>.<Normal|Heroic|Mythic>.<Option>`

See `conf/mod_dungeon_master.conf.dist` for supported options, ranges and defaults.

- **Entry**: min/max level, all-member vs average level policy, maximum level spread,
  minimum group equipped iLvl, optional minimum member iLvl and participant count.
- **Combat**: level snapshot, mode budget, health/damage multipliers and a bounded optional gear modifier.
- **Rewards**: hard equipment iLvl bands, recipient-level requirements, boss drop count and gold caps.

All entry conditions use AND, and exact threshold equality is accepted.
The equipped iLvl metric is the core's `GetAverageItemLevelForDF`: empty counted slots contribute zero;
shirt, tabard, ranged and offhand slots are excluded; heirlooms use the core's level-based approximation.
Group iLvl is the equally weighted average of each participant's equipped metric.

Runs capture their profile and roster at start. Gear changes do not dynamically alter an engaged boss or raise
its loot band. There is no unbounded `current gear + X` reward rule. Better gear retains its gameplay value.
Reloaded profile settings affect newly created runs.

At level 80, the configured mode/tier band applies. Below 80, level-based bands gain 3 item levels per mode/tier step, capped below endgame bands.
Required character level is always checked. A reward pool with no eligible gear yields no equipment.
RequiredLevel checks apply even when widening the candidate search. No suitable gear means gold only.
Shared boss loot uses the party loot system. Personal completion gear/gold goes to connected human clients
inside the exact instance; clientless bots do not multiply a human player's personal completion reward.

## Generated actors and bosses

Creature size is derived from the actual display/model, including origin-centred visual bounds where available.
Ceiling and surrounding collision are sampled at the spawn position. Wide, tall rooms can allow larger bosses;
small rooms force smaller models. Unusable model metadata is rejected rather than leaving an oversized actor.
NPC collision reach is also bounded. Spawn slots are deduplicated and reserved so rares and trash do not overlap.
Navmesh reachability and path distance guide encounter placement; separated raid bosses do not share one pack.

Bosses receive a seeded combination of validated spell primitives, timing and a health-triggered intensity phase.
The initial catalog includes elemental bolts, cleave, interruptible recovery, ground fire and bounded raid adds.
Narrow rooms and low-level runs exclude unsuitable mechanics. The boss nature is announced without a spell list.
Players still receive cast/visual warnings during combat. Playerbot avoidance is considered, but visual client
playtesting remains necessary, especially with modified HD creature models.

A wipe resets the same surviving encounter; it does not reroll the run or reward a new kill.
Live adds, hazards and scheduled combat work are cleaned up on reset/end. Corpses retain ordinary loot-roll time.
A seed, mode, tier, level, equipped iLvl and reserved instance ID are logged for each run.
New leaderboard categories encode mode/tier as `100 + mode*10 + tier` (zero-based mode/tier), preserving old rows.
Full seed/profile provenance is in the server log rather than new character database columns.

The existing legacy Roguelike party mode remains available separately. Its upstream progression and rewards
are retained; the new expedition entry/loot profiles apply to Random Expeditions.

Dungeon Finder cannot be queued while any group member has an active expedition.
On temporary exit, keep the original group and instance difficulty to use Teleport In.
Ending a run releases only its own instance binding; other dungeon saves are preserved.

Templates requiring their original waypoint path are excluded from generated actor pools.
Generated bolt damage overrides are resolved by spell effect type; slow auras and weapon percentages retain native units.

Login also releases orphaned DM bindings for participants who were outside when the server restarted.
The operator console supports `dm end <runId>`; it grants no completion rewards.

Raid themes are rolled only when the loaded raid catalog contains suitable enemies for that theme.

When random expeditions are enabled, the NPC exposes the expedition modes and does not apply the
legacy roguelike's shared Kings spell change. To use the older progression mode instead, disable
`DungeonMaster.Expedition.Enable`, keep `DungeonMaster.Roguelike.Enable` enabled and restart the server.
