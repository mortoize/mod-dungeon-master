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

The resulting candidate pool is38 adapted maps/42 connected layouts, plus36 researched-only maps and3 excluded development maps. Source research still covers all77. Required model/floor/ceiling/movement-envelope proof is performed per run before teleport. Full opened-door, transport, combat and HD-client behavior remain separate server/client acceptance checks.


Rounded source anchors are sampled from at most two metres above the source Z before casting downward. This avoids rejecting a valid entrance solely because its decimal source coordinate rounds a fraction of a millimetre below a collision triangle. The local Deadmines entrance is a concrete case: source Z 61.780000, WMO floor approximately 61.780315. The measured floor must still be finite and within the original entrance/arena tolerance; no source Z fallback is accepted. The same bounded sampling is used for model movement envelopes and alternate spawn positions. Teleport uses the verified entrance floor. Actual admission and collision behavior are checked separately in the isolated server fixture.
