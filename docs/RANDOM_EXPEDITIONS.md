> Current combat/gating behavior is documented in [COMBAT_SCALING.md](COMBAT_SCALING.md).
> The implementation below describes the earlier expedition foundation; formula3 replaces its gear cap and leash rules.

# Random Expeditions

This fork extends [trauntrow/mod-dungeon-master](https://github.com/trauntrow/mod-dungeon-master)
for the AzerothCore Playerbot core. The license remains AGPL v3.

## Playing

The Dungeon Master offers Party, Raid10 and Raid25, with a separate Normal/Heroic/Mythic choice.
Every member, including bots, must meet `DungeonMaster.Admission.MinLevel` (default 10) and the
selected profile's level, equipment and participant rules. Exact thresholds are accepted.
When roguelike is enabled, its separate action remains available alongside Random Expeditions.
The historical standalone classic selector is an internal compatibility flow, not an additional modern NPC action.
The leader starts the run; everyone must be online, alive, outside instances, out of combat and ready
to teleport. Native access restrictions and existing bindings remain respected.

Explanation, requirements, unavailable choices, statistics and GM protection warnings are NPC body text.
Only available actions become buttons. The server checks admission again when Enter is selected.
The public preview reveals the boss nature, group mode, difficulty and reward rules; individual spells
and HP thresholds remain a surprise. `.dm inspect <sessionId>` is an operator-only diagnostic.

The full selected connected layout determines the boss roster, independently of Party/10/25.
Maps have explicit Adapted, SourceProfiled or Excluded status in `DMMapProfileData.cpp`.
A source profile is research evidence, not proof that its vehicle, platform, event or route works.
Only adapted profiles enter the pool. Layout-specific entrances avoid cross-wing teleports.
Supported gate/device adapters retain traps, native utility behavior and required helpers; original raid
reward chests cannot leak native loot. Complex source-profiled layouts remain disabled until adapted.

## Stable runs and teleport

A run has a durable 64-bit RunId, seed, fixed roster, layout, configuration snapshot and planned actors.
Random 1-3 total boss phases use 0-2 unique decreasing HP thresholds. Healing never reverses phases;
burst crossings do not cast every skipped phase at once. Wipes reset the same plan.
Only approved, dependency-checked spell roots pass runtime validation. Fire, Frost, Shadow and physical
mechanics share targeting, telegraph, action-spacing and hazard budgets. Native encounter AI is not reused.

`.dm out` returns to the original saved position; `.dm in` returns to the same reserved instance.
Death, combat, group combat, falling, vehicles and pending teleports block the operation. Leader travel
coordinates available bot companions. New backfill does not change the original roster. A kicked/leaving
member permanently loses return eligibility through the native group event, even after rapid reinvitation; earned rewards are retained. Leader changes preserve the run.
After the last human leaves, the empty-run grace period expires even if bots remain.
Disabling the module stops new admission; ownership and damage protections remain during active-run drain.

Actors carry RunId/map/instance/actor/encounter identities. An absent or unloaded creature is never a kill.
Only confirmed deaths receive credit. Population is planned once and activated near participants within
the configured active-actor budget. Required guardians have priority and reserved capacity; entrance trash
cannot occupy every slot while later guardians wait. Combat or damaged actors are never evicted to make room.
Before any player teleport, the reserved map and complete plan are prepared. Required bosses are
probed one at a time for model, arena, movement-envelope and phase-plan validity; successful fit metadata
is frozen for staged activation. A failed required boss rejects admission instead of shortening a raid.

## Scaling and rewards

Each `DungeonMaster.Expedition.<Mode>.<Tier>` profile controls admission, combat and loot.
The core equipped item level metric is captured at admission, with a bounded gear influence.
Level and item-level limits apply to fallback gear too; personal gear checks race, faction, class,
required skill/spell and actual equipment proficiency. Shared corpse loot uses the core loot and roll system.
Pending Need/Greed rolls postpone completion and forced-end cleanup. Remaining rolls are resolved through the native group-roll path after a bounded timeout; aborting a run cannot simply delete an open roll.

Native KillRewarder is the single XP path, retaining realm, rested, group and pet rules. The DM XP
multiplier is applied once through the player XP hook. All creatures inside a private generated instance default to no native rewards. Only verified planned
boss/trash/rare deaths opt back into native XP. This also covers unclaimed temporary creatures during their
deferred ownership check, retained environmental helpers and player-ineligible native event summons.
Generated actors suppress native reputation, honor,
quest/achievement/instance credit, template loot/gold and permanent raid binding. Ordinary instances
retain the default core policy.

Eligible recipients are captured at each real boss death, and at the final kill for completion.
The initial message is “defeated, saving”; completion and reward entitlement are confirmed only after the
atomic death/recipient transaction commits. The final transaction also records completed run state and
the modern run result. Exit/floor progression waits for this acknowledgement, without retaining Session
pointers in database callbacks. A hard crash before this commit is an unconfirmed safe-abort; a crash
after commit keeps the pending claims for restart delivery. This is asynchronous commit acknowledgement,
not a claim that in-memory combat survives a pre-commit crash. Event intents commit in order per run;
a failed earlier boss cannot be overtaken by final completion, while other runs can continue.
Personal completion equipment and gold are mailed; leaving or disconnecting during the exit countdown
does not erase them. Bot personal rewards are excluded by default.
At effective run level 80 and recipient level 80, Party awards Emblem of Triumph (47241), while both
raid sizes award Emblem of Frost (49426). Defaults are 1 per boss plus 2 on completion. Every mode/tier
has independent counts; item 0 or count 0 disables that reward. An optional daily cap uses UTC days.
A scaled level 80 old dungeon can qualify; a native 80 map scaled below 80 does not.

Reward claims use a unique RunId/event/recipient/kind key. New item persistence, mail attachment,
mail and delivered state share a transaction; in-memory mail appears only after confirmed commit.
Failed delivery retains a pending claim with retry/backoff diagnostics. Cap decisions retain their earned day.
Map-thread death hooks enqueue pointer-free reward values. A bounded world worker (64-event/64-claim batches, bounded outstanding commits and admission backpressure) uses a dedicated prepared
database pool and asynchronous reads/commits. A locked UTC budget row, unique earn key and conditional budget
update commit together, including zero-amount capped decisions. The item, mail and delivered state use the same
connection and transaction; no player pointer crosses a database callback.
The complete run gold budget is bounded; corpse gold and personal completion share it.

## Models, bots and legacy mode

Central candidate filtering rejects targets/dummies, aircraft, flying-only roles, helpers, vehicles and
unusable models, while retaining valid ground Mechanical and Dragonkin candidates. Every combat spawn
and reset normalizes faction 14 and aggressive reaction. GM protection is explained; it is never silently disabled.
Model bounds, floor, ceiling, walls and the full permitted movement envelope determine fit. Boss target
heights default to 4/7/12 by room size, and combat reach is bounded separately. Alternate models/positions
are tried before a required arena fails. The AI leash cannot exceed the validated movement envelope.
HD client model compatibility still requires the user's visual test.

Temporary summons are checked again after their synchronous creation factory returns. Explicit exact-run
claims keep planned actors and owned event waves; an unclaimed native summon is quarantined rather than
automatically adopted because its summoner was owned. Player-controlled companions remain external.
The registered passive warning helper is retained in modern, legacy and roguelike runs. Reviewed native
`go_flames`/`go_heat` triggers and the provisioner retain their original environment behavior and earn no rewards.
Pit of Saron uses its own exact-run stalker/icicle adapter, with native tunnel entry/exit conditions and
immediate run-end cleanup; these helpers never receive combat-actor model or stat scaling.

A scoped core/Playerbot bridge replaces native map encounter routing only inside generated instances.
Bots receive public, already telegraphed hazards; they never receive future phase or target choices.
Legacy roguelike progression uses its own capped 60000 aura. Native Greater Blessing of Kings (25898)
and global SpellInfo are unchanged. MaxBuffs is effective and floor growth is bounded.

Legacy and roguelike starts use the same admission, private reservation, actor ownership, staged population,
geometry, loot and durable claim paths. Legacy floor emblems inherit Party.Normal rules. Each roguelike floor
has a fresh RunId plus its stable parent RunId and floor epoch; boss/event identifiers cannot suppress the next
floor's rewards. Configuration, difficulty, themes, mechanics, map pool, growth, buffs and transition timing are
frozen for the complete roguelike run. `DungeonMaster.Roguelike.GoldCapCopper` (default 100000000 copper) bounds
the entire run, including all floors and terminal bonus. A graceful end adds the original tier-based terminal
bonus for recipients who earned a completed floor; wiping keeps earned floor rewards without this extra bonus.
Outside-floor teleport and ending remove only the owned aura. Existing statistics are updated in place.

## Persistence and validation

Apply only the additive module SQL updates when upgrading; do not reapply the destructive upstream
base setup or move city NPC spawns. New character tables hold run blueprints, participants, actor plans,
encounter outcomes, reward claims, UTC budgets, persisted cooldowns and profile-separated run results.
Legacy statistics remain intact. The journal migration creates eight additive tables.
Restart intentionally aborts unfinished combat and recovers orphan bindings; earned claims remain deliverable.
Full combat-state restart continuation is not implemented.

Implementation and evidence status is tracked in
[the implementation record](expeditions/dungeon-master-complete.IMPLEMENTATION.md).
Pure policy tests and successful compilation do not establish full map traversal, real aggro, economy crash
recovery, bot combat, latency or client visual/cache/currency acceptance. Those checks remain explicit release gates.
