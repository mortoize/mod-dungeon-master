# Ground anchors and offline route proof — 2026-12-11

Local read-only assets use MMAP20, Detour's pinned core implementation and VMAP_4.8. No database or production Monster changes were used. All46 initially adapted maps have navigation parameters and valid tile headers;573 mmtile payload lengths match. VMAP inspection covers2338 distinct referenced model names. Twenty-four maps use one global WMO and correctly have no ADT/vmtile files. Legacy NUL-terminated M2 names in this particular fixture also require867 existing suffix-less compatibility aliases; an asset pass assumes those effective core filenames are present.

The existing navprobe CLI checks only nearest ground polygons. A private offline Detour helper additionally loads every tile of each selected map and checks complete paths with ground, creature-ground and headless bot-safe ground/water filters. The initial50 layouts contain280 entrance/arena endpoints and230 candidate adjacent edges. Endpoint validity alone does not establish connectivity; canonical state-slot order is not always physical traversal order.

| Generated arena | Correction and source | Offline proof |
|---|---|---|
| Al'ar | Native phase2 center(331,0.01,-2.38), `boss_alar.cpp` POINT_MIDDLE; replaces airborne reset spawn | Entrance→arena40polygons,341.805m, complete ground/bot path |
| Gothik | Native live-side combat floor(2705.95,-3412.45,267.688), spell_target_position28026; replaces isolated high reset balcony | Razuvious→arena40polygons390.102m; arena→Horsemen63polygons567.198m |
| Thaddius | Native Stalagg platform(3450.45,-2931.42,312.091), `boss_thaddius.cpp:165`, within the same encounter; generated combat avoids the original mandatory jump island | Gluth→platform33polygons299.348m, complete ground/bot path |
| Taldaram | Native ACTION_REMOVE_PRISON lands at the same XY ground level; local v20 projection is11.5426 | Nadox→arena45polygons319.628m; original two distinct prison spheres are required by the director |
| Jedoga | Native actual ground landing JedogaPosition[1](372.330994,-705.278015,-16.179716); replaces hovering reset spawn | Grounded Taldaram→arena58polygons328.454m |
| Tyrannus | Native ACTION_START_TYRANNUS_FIGHT exitPos(1023.46,159.12,628.2); replaces the remote rider/intro point | Krick→landing108polygons692.449m |

These positions affect generated instances only. Native boss scripts, normal instance anchors and database spawns are unchanged. The Taldaram prison platform(193564) opens only after both193093 and193094 devices; the randomized boss stays gated until both are used. A pure regression covers distinct-use, duplicate use, combat rejection and full reset.

Deadmines:all7 ordinary entry/boss-chain paths pass ground and bot-safe navigation. MoltenCore:all10 paths pass. Naxxramas:all15 actual wing-walk edges, including the native hub landing→Sapphiron approach, pass bot-safe ground/water routing after the corrections. Four use water and must not be reported as missing ground assets. The hub's transfer between the wing floor and Sapphiron's area is a source-backed teleport and is not expected to form a continuous ground path. Canonical15 encounter-state ordering is preserved for the native portal guards.

The following profiles remain researched-only after route QA:Wailing Caverns, Blackfathom Deeps, Scholomance, Hellfire Ramparts, Underbog, Slave Pens, Azjol-Nerub and Obsidian Sanctum. Their required jump/drop/swim/event or unsafe-terrain transitions are not yet proven for the generated bot group. Closing them is conservative; a failed static path is not a claim that the original dungeon is broken. Gundrak's source-backed moving bridge and Mechanar's native elevator are explicit device/transport edges requiring their own runtime verification.

The resulting candidate pool is37 adapted maps/41 connected layouts, plus37 researched-only maps and3 excluded development maps. Source research still covers all77. Required model/floor/ceiling/movement-envelope proof is performed per run before teleport. Full opened-door, transport, combat and HD-client behavior remain separate server/client acceptance checks.


Rounded source anchors are sampled from at most two metres above the source Z before casting downward. This avoids rejecting a valid entrance solely because its decimal source coordinate rounds a fraction of a millimetre below a collision triangle. The local Deadmines entrance is a concrete case: source Z 61.780000, WMO floor approximately 61.780315. The measured floor must still be finite and within the original entrance/arena tolerance; no source Z fallback is accepted. The same bounded sampling is used for model movement envelopes and alternate spawn positions. Teleport uses the verified entrance floor. Actual admission and collision behavior are checked separately in the isolated server fixture.

A further collision-floor audit combines VMAP triangles with the actual v9 terrain interpolation. Laj's source root is 2.94 m above its Botanica floor, so the generated anchor keeps the original XY and uses the verified Tk_Atrium.wmo ground Z -14.13185. Thorngrin to grounded Laj is a complete 37-polygon/308.776 m path; grounded Laj to Warp Splinter is 32 polygons/282.114 m. Eck uses the explicit native EckHomePosition (1642.712,934.646,107.205), after the intro movement and jump which generated AI deliberately does not inherit. Its verified collision floor is 107.205532; Moorabi to this arena is a complete 35-polygon/252.094 m bot-safe ground/water route. The Gal'darah bridge remains an explicit device edge, not a failed generic floor test.

Maraudon is now researched-only. Rotgrip's original swimming position is 6.73 m above the verified submerged floor. Approaches to that floor connect only with water navigation, so changing only its Z would silently create a different underwater encounter. The full eight-boss route remains closed until a generated swimming or source-backed shore arena adapter proves the required behavior. No boss is silently omitted.

After these corrections and the Maraudon closure, all 218 eligible entrance/arena centre points across 37 maps and 41 layouts pass the combined static VMAP/terrain bounded-floor audit. This checks the actual intended floor rather than substituting a navigation polygon's inflated surface. Full movement-envelope, native device/transport and combat/client checks remain separate acceptance gates.


The runtime Sneed arena exposed a distinct model-envelope issue after entrance admission was fixed: entry646/display2026 cannot fit the entire initially estimated chase circle. The search now remeasures progressively smaller complete circles, and prefers same-room positions with at least a 2.5 m movement circle before accepting tighter rooms. Candidate positions are bounded to 5 m, checked against walls/closed doors and a sampled connecting nearby floor; no other-floor relocation is accepted. A rejecting floor or clearance witness stops that candidate early, while every accepted circle verifies all33 sample points. Model variants are visited without replacement. Width is sampled at the intended body's low, middle and upper heights, rather than at the large-room height for every small-room boss.

For the concrete display2026 fixture, the original 3.798 m Sneed circle fails; the independently verified 2.848 m circle passes all33 static samples at the same anchor, leaving a 2.840 m tall guardian with at least 4.077 m measured horizontal clearance width. The selected movement radius is frozen in the actor blueprint and used by both the AI chase boundary and spell feasibility policy. Aggro detection and the existing 65 m target combat boundary remain unchanged. Home distance uses the centre's exact horizontal distance, so combat reach cannot enlarge the verified movement circle. Dynamic objects and actual ranged engagement remain runtime acceptance checks.


Template fallback is also bounded and deterministic. A shape that remains unsafe after the same-room/model/envelope search is replaced by another candidate from the exact same filtered theme/mode catalog. Each encounter has its own seeded, sorted, repetition-free order and at most eight candidate probes. The final template's unit_class is looked up again and the same shared level/health/damage/armor budget builder is applied. Every rejected probe loses visibility, attackability, rewards, combat, AI/hazards and owned/tracked registry state before disposal. If the bounded eligible pool contains no safe candidate, the required encounter and run remain closed; no boss is omitted and no collision requirement is bypassed.

The local Smite plank is a concrete fallback case: the broad entry642/display1269 Shredder does not fit, while entry639/display2029 has a fully measured readable shape at the same encounter. Regression tests exercise this geometry decision with independent source-class budget fixtures, plus the completely unsuitable pool and eight-probe hard limit. The run blueprint and actor rows are first journaled after all required preflights succeed, so an earlier rejected entry cannot win an INSERT IGNORE race. Only final template/model/position/stats are retained; wipe, temporary out/in and staged respawn use those frozen values.


Boss appearance sources are now independent of the destination whitelist. The complete researched non-development dungeon/raid roster supplies eligible templates, including event-spawned and SmartAI bosses; destination support still controls where a party may travel. DBC map type separates dungeon and raid sources, and the same model/role safety filters apply. Raid trash sources cover the researched raid maps rather than only three hardcoded raids. A Deadmines-only test destination therefore retains the full eligible appearance catalog.

Rendered-body geometry explicitly combines DBC collision height/half-width with visual bounds. A template's enlarged gameplay bounding radius is not a rendered-body width: the local Mr. Smite template used 4.86 while its actual model bound is about 3.308 m. The selected actor's bounding radius is normalized from its final body and restored proportionally after scale changes and frozen respawns. Collision and readable-height checks remain unchanged. Shared legacy/roguelike session creation also requires the durable reward service before reserving or starting a run.


A later Raid25.Heroic start exposed Maexxna's rear reset pocket as an unsuitable generated arena. The runtime
width2.7345m matches the offline2.7381m witness; all eight Dragonkin templates were correctly rejected there.
This was a room-position problem, so the geometry minimums, readable-height rule, eight-template bound and
complete fifteen-encounter roster remain unchanged.

The generated Maexxna arena now uses the native `instance_naxxramas.cpp` CircleBoundary center plus(20,10):
(3522.2587,-3882.1697), with the independently verified VMAP/terrain floor294.541046. It is22.36m from the native
room center and remains inside the same source room. The old reset→new center path is a complete four-polygon,
41.91m ground path; the native IsInRoom center→new center is four polygons/36.73m. The preceding Faerlina route
still uses the existing bot-safe ground/water approach (103 polygons/821.06m), rather than inventing a blocked
straight ground edge. The original DB/native reset position is retained in the JSON provenance and is unchanged
for ordinary Naxxramas.

The new static arena radius is12.493m. Full33-point independently measured circles have no invalid floors and
at most0.577m floor variation. Compact Dragonkin bodies already fit a6.871m movement circle; all eight actual
SQL/DBC rejected body fixtures fit an independently measured1.718m circle with at least16.4755m width and30m
upward clearance, retaining readable final heights. The existing per-run dynamic collision preflight remains
mandatory and freezes its final model/position/shape; this static proof does not certify HD models or combat
balance. No general search radius or collision tolerance was relaxed.
