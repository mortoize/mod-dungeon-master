# Generated encounters and source-backed map adapters

This document describes the implemented encounter engine. It does **not** certify every map, spell, bot reaction or HD-client visual as tested in play. The separate support matrix records excluded and researched-only content. The local validation record remains separate from production deployment.

## Encounter plans

Each planned boss has a stable, source-backed `EncounterId`. Its immutable plan uses the run seed and that identifier, independently of grid loading order or other bosses' combat RNG. Resetting the same actor preserves the plan. A restarted run follows the module's safe-abort policy, rather than inventing a new continuation.

The engine draws **one to three total phases**, including the initial phase. Defaults draw zero to two distinct HP boundaries in the inclusive15–85% window, with at least20 percentage points between consecutive boundaries. Configuration validates that its requested phase count fits the HP window. Each phase has two to five distinct, compatible mechanisms and a Fire, Frost, Shadow or physical emphasis. A new phase changes its loadout; speeding the same loadout up is not treated as a phase.

HP progression is monotonic. Healing cannot reverse it. A large hit that crosses both boundaries selects the last reached phase and starts one grace window. It does not queue attacks from skipped phases, clamp boss HP or create an invulnerability phase. Death stops the timeline. A common action interval and a per-boss ground-area budget prevent simultaneously overdue mechanics from bursting together.

The accepted timing settings are captured with the run. `EncounterSettings` controls phase minimum/maximum, HP window/gap, transition grace, action spacing and ground-area cap. Member count, effective level, mode, tier and the validated movement radius constrain selection. Mechanics requiring mandatory outside rescue or an unverified interrupt are excluded. Stuns/roots do not share a phase with movement-required attacks or another full control effect.

## Ported mechanisms and runtime safeguards

`DMEncounterCandidateStatus.json` preserves the full4748-root DBC+SQL research inventory, including source references, effects, target data, trigger closure, missing dependencies and script bindings. It is an evidence index, **never a pool of randomly cast spell IDs**. The first33 reviewed definitions have17 ported roots and16 explicit adapter-required exclusions.

| Family | Ported roots |
|---|---|
| Fire |47773 Firebomb;56908 Flame Breath;28794 Rain of Fire;61924 Lava Burst |
| Frost |28478 Frostbolt;47772 Ice Nova;62597 Frost Nova;49034 Blizzard |
| Shadow |68982 Phantom Blast;57942 Shadow Bolt Volley;71001 Death and Decay |
| Physical |16856 Mortal Strike;15578 Whirlwind;72149 Shockwave;53509 Pound;15284 Cleave;8599 Enrage |

These are adapted mechanisms, not complete native boss scripts. Pound53509 is a normalized victim strike; Anub'arak's original channel and burrow sequence are not implicitly imported. Blizzard49034 is the Novos ground root, not Sapphiron's autonomous helper. Wailing Souls, Frost Blast, Shared Suffering, Dark Matter and the other dependency-heavy candidates remain excluded until their complete bespoke adapter is available.

Before a root can enter a runtime plan, `AvailableEncounterMechanics()` checks its loaded `SpellInfo`, expected damage category, absence of unapproved triggers, required module script bindings and absence of an unexpected native SpellScript/area restriction. Weapon-percentage effects retain weapon-percentage semantics; flat damage is applied only to actual school-damage or periodic-damage effects. The module never changes global `SpellInfo` values.

The phased AI overrides the core's `CanUseNativeSpellDifficulty` seam. Its approved root cannot silently become an unreviewed heroic/raid-size child because the chosen map has another native difficulty. DM mode/tier and snapshot damage remain authoritative. Ordinary creatures and players keep the default native behavior.

Rain of Fire, Blizzard and Death and Decay use explicit owned `DynamicObject`/`DynObjAura` adapters. The core's normal persistent-area handler does not honor per-cast radius/duration overrides consistently; the DM adapter creates the native spell visual/aura with the same radius and lifetime published to observers. Phase/reset/death cleanup removes those areas and their auras.

`spell_dm_fixed_destination` fixes Firebomb's announced ground destination for DM casters. `spell_dm_cast_lifecycle` snapshots a unique AI generation and suppresses a missile's hit effects if its phase/run has since reset, ended or died. Native casters opt out. Both bindings are installed by the narrowly scoped, idempotent module world update; existing unrelated spell bindings remain intact.

## Visible warnings and bots

Area warnings are public before their damage. Ground markers use an owned passive Shadow Fissure visual helper16129/display15294, with no native AI, rewards, threat, selectable interaction or combat role. Its lifetime ends with the warning; all owned helpers are removed during phase/reset/death/despawn cleanup. Front attacks hold the boss position/orientation during the warning. Movement never expands beyond the separately validated movement envelope.

`PublicEncounterHazards` publishes only announced circle/cone geometry, spell ID, activation/expiry, owner and map/instance/run scope. It contains no plan seed, future phase or unannounced target. Cone angles follow the actual native target selector; the caster's collision-contact region is published separately. Actual execution adjusts expiry for delayed updates/projectile travel. Bots can react to these public warnings while normal class/role rotations continue.

The source-backed helper graphic, client radius rendering, HD model changes, animation timing and bot movement still require actual visual/combat acceptance. A server-side existence check does not prove a client-visible marker or successful dodge.

## Map and environment contracts

`DMMapProfileEvidence.json` and the compiled catalog cover all77 DBC dungeon/raid entries. An `Adapted` profile has implemented source-backed arena/environment rules and is eligible for per-run geometry/route proof. It is not a claim that every room has passed a live-client walkthrough. `SourceProfiled` entries remain out of selection with an explicit reason; unused/development maps are excluded. Individual disconnected wings can carry their own unready status.

The default boss count is the complete selected layout. Deadmines has7 arenas, Molten Core10 and Naxxramas15. Event bosses have explicit source arenas: Sneed uses the Shredder's actual ground location, Majordomo uses its native event position and Ragnaros uses the ground-standing event staging platform. Naxxramas includes its spell-credit Four Horsemen encounter as one arena. Group capacity is not a boss-count limit. Invalid count ranges cannot manufacture extra arenas.

Scarlet Monastery uses four separate rosters/entrances. Dire Maul retains three explicit researched wings; East/North are eligible, while West remains closed until its five pylon/guard events have an approved generated-trash mapping. Its force field is not opened unconditionally. Naxxramas preserves canonical core encounter-slot ordering so its native hub AreaTrigger reads the same authoritative boss states; partial-count overrides are rejected for that map.

The environment director reads boss state from the authoritative `InstanceScript`. It stores only device activation and owned event-wave counters. Native `DoorData` passage/room conditions become explicit graph rules; passage gates wait for completion and room gates close only while their encounter is active. Future unlockable gates do not make a valid later arena disappear from the initial roster.

Implemented device adapters include:

* Deadmines' powder chest, cannon/ironclad door, original levers and guardian doors. Powder is required and consumed once; repeats cannot consume it again.
* Blackfathom's four braziers and owned guardian waves. All activated waves must be defeated before the final door opens. Shrine/altar buffs retain guarded native use after their guardian dies.
* Uldaman's keystone and temple/vault doors. The generated run uses the original device as a direct solo-compatible activation, without requiring an off-map quest staff or three players.
* Scholomance's Kirtonos brazier/room gate and Gandling's six-guardian progression.
* Steamvault's two independently guarded access panels and their shared chamber gate.
* Gundrak's three altars and native statue/bridge states. The lowered statues/collision use `GO_STATE_ACTIVE_ALTERNATIVE` after the native five-second delay; collision SmartAI explicitly receives `SetData(0,1)`. A boolean open-door substitution is insufficient. Eck uses its native grounded home arena.
* Nexus containment spheres: the final guardian requires both three kills and the actual sphere interactions.
* Halls of Stone's Tribunal and Sjonnir consoles/gates. The generated Tribunal guardian uses the real Tribunal room; Brann's initial spawn is not mistaken for that arena.
* Utgarde Keep's bellows/forge pairs and portcullises; Pinnacle's mirror/sphere activation and guardian doors.
* Naxxramas' wing portals and Sapphiron waterfall gate, plus the single canonical encounter-state mapping. An unlocked portal permits its original GOOBER/spell28444 use out of combat; a locked portal stays blocked. Physical gates retain their own guarded policy.
* Razorfen Downs' gong: the native first ten-actor and second four-actor waves use their source positions, explicit generated ownership and confirmed-death counters. The third valid activation releases the planned guardian; repeated/early/combat uses cannot advance it. The native SmartAI counter path is replaced rather than mixed with generated AI.
* Dire Maul East's Ironbark passage is an explicit ward interaction after Zevrim, with the original alternative door state; Alzzin waits for it. North retains Fengus's utility key chest and uses Mol'dar completion for the inner door. West remains fail-closed until its five-pylon/guard contract is adapted.
* Pit of Saron's source tunnel icicle hazard: own-run stalker36848 and icicle36847 helpers retain the69424→69426→69425/70827 spell chain, native entry/exit trigger geometry and original bounded cadence. The tunnel requires both prerequisite guardians, stops at exit/final guardian/teardown, pauses without eligible presence and never becomes a combat/reward actor.

Original raid reward chests are blocked. Explicit utility containers remain usable. Ordinary free doors, buttons, traps and transports retain native type behavior rather than being globally deleted/opened/vetoed. Unclaimed non-DB native creatures are checked on the map queue after the synchronous creation factory returns. Only an exact-run claim, registered warning visual, player ownership or reviewed environment source can retain them. Unknown native summons are quarantined and have no native XP/loot/credit window. Native `go_flames`/`go_heat` trigger sources retain their original fire auras and lifetime; the exception does not admit arbitrary trigger entries. Run end immediately stops the owned Pit hazard producer.

Native boss combat scripts are not run alongside generated AI. Generated event adapters replace their documented combat/start progression; unrelated quest credit, escort lore and native raid rewards are not restored by enabling a map profile.

## Model and geometry policy

The shared actor filter rejects targets/dummies, aircraft/vehicles, flight-only actors, noncombat helpers and unusable models. Verified ground Mechanical, Dragonkin and Giant types remain eligible. The same policy applies to combat actors; environment helpers have a separate, explicit role.

`FitArenaModel` consumes floor/ceiling/width samples over the validated movement envelope, including the largest planned phase. Default desired boss heights are4/7/12 game units in narrow/medium/large arenas; trash is3.2. These are calibration targets, not claims about physical meters. Clearance wins over a desired size. Invalid floors, steep steps and unusably tiny results reject that candidate, allowing another model/position before the run is accepted. Combat reach has its own cap.

Server collision metadata cannot certify a user's replacement HD M2 bounds. The `.dm inspect` GM diagnostics expose the plan/version, phases, roots, geometry and owned hazards without revealing that information in normal player menus. The operator should record visual checks and the remaining map/mechanic acceptance results before declaring a release play-tested.

## Verification and provenance

The focused pure suite contains7 `DMEncounterPolicy`,11 `DMMapProfile`,4 `DMEnvironmentDirector`,3 `DMGroundAnchor` and7 `DMPitEnvironment` cases, alongside the expedition/run-policy cases. The complete selected binary currently has77 cases; the core target adds two core-dependent boss-query cases. It exercises1000 seeds, all phase counts/schools, deterministic replay, exact thresholds, burst/heal/death behavior, timing/hazard budgets, full boss rosters, separate wing entrances, cannon inventory idempotence, brazier wave completion, shared panel/sphere progression, future-gate reachability, actor exclusions and large-room geometry. Integration/core/PlayerBots/runtime results are maintained by the full project validation pipeline; these unit results do not replace them.

Native reference data and mechanics derive from AzerothCore AUTHORS' GPL-2.0-or-later sources at [Playerbot core03fe795879c9b076116d7fcbc19499dfc871a48c](https://github.com/mod-playerbots/azerothcore-wotlk/tree/03fe795879c9b076116d7fcbc19499dfc871a48c). New module code remains AGPLv3. Compiled profiles retain concrete source paths/line references or native world-data keys for each arena and gate; no account, character, credential or private realm configuration is published in these artifacts.
