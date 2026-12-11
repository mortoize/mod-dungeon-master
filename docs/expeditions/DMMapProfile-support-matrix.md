# DM map support matrix

Adapted means an implemented candidate layout with the required static route contract, not full client/server combat certification. Researched-only maps and wings are never selected automatically. Nine previously eligible maps were closed after offline route/floor QA could not prove their required generated-group or swimming transitions.

| Map | Name | Profile | Eligible layouts / listed layouts | Arenas in listed layouts | Remaining contract |
|---:|---|---|---:|---:|---|
| 33 | Shadowfang Keep | SourceProfiled | 0 / 1 | 8 | Source-profiled; native environment contract requires further adapter validation. |
| 34 | Stormwind Stockade | Adapted | 1 / 1 | 5 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 36 | Deadmines | Adapted | 1 / 1 | 7 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 43 | Wailing Caverns | SourceProfiled | 0 / 1 | 8 | Offline v20 navigation cannot prove the required cavern jump/drop transitions for generated groups; a verified mobility adapter is required. |
| 44 | &lt;unused&gt; Monastery | Excluded | 0 / 0 | 0 | Unused/development DBC map without instance source. |
| 47 | Razorfen Kraul | Adapted | 1 / 1 | 6 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 48 | Blackfathom Deeps | SourceProfiled | 0 / 1 | 7 | Ground and water navigation leave required aquatic stage transitions disconnected; the brazier adapter exists, but full generated-route traversal still needs proof. |
| 70 | Uldaman | Adapted | 1 / 1 | 7 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 90 | Gnomeregan | SourceProfiled | 0 / 1 | 5 | Explosive charges, cave-in event and gnomish control panels require a dedicated event adapter. |
| 109 | Sunken Temple | SourceProfiled | 0 / 1 | 8 | Hakkar summoning/force-field event requires an explicit event adapter. Missing verified event anchors: Avatar of Hakkar. |
| 129 | Razorfen Downs | Adapted | 1 / 1 | 4 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 169 | Emerald Dream | Excluded | 0 / 0 | 0 | Unused/development DBC map without instance source. |
| 189 | Scarlet Monastery | Adapted | 4 / 4 | 7 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 209 | Zul&#x27;Farrak | SourceProfiled | 0 / 1 | 8 | Source-profiled; native environment contract requires further adapter validation. Missing verified event anchors: Nekrum Gutchewer, Shadowpriest Sezz'ziz. |
| 229 | Blackrock Spire | SourceProfiled | 0 / 1 | 14 | Upper/lower spire routes, stadium waves and event arenas require separate layouts. Missing verified event anchors: Gizrul the Slavener, Solakar Flamewreath. |
| 230 | Blackrock Depths | SourceProfiled | 0 / 1 | 19 | Ring of Law/lyceum/forge events require a source-backed event adapter. Missing verified event anchors: Ring of Law. |
| 249 | Onyxia&#x27;s Lair | Adapted | 1 / 1 | 1 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 269 | Opening of the Dark Portal | SourceProfiled | 0 / 1 | 3 | Native timed rift waves require a wave director, not simultaneous ground actors. Missing verified event anchors: Chrono Lord Deja, Temporus, Aeonus. |
| 289 | Scholomance | SourceProfiled | 0 / 1 | 13 | Kirtonos event/perch route is disconnected in offline navigation; a verified grounded event-arena route is required. |
| 309 | Zul&#x27;Gurub | SourceProfiled | 0 / 1 | 10 | Summoning tools and special optional event arenas require dedicated interaction adapters. Missing verified event anchors: High Priestess Arlokk. |
| 329 | Stratholme | SourceProfiled | 0 / 1 | 13 | Live/undead entrance layouts and gauntlet gates require separate source-backed layouts. Missing verified event anchors: Balnazzar, Ramnstein the Gorger. |
| 349 | Maraudon | SourceProfiled | 0 / 1 | 8 | Rotgrip is a submerged swimming encounter: source Z is 6.73m above the verified floor and access requires water navigation. A verified generated swimming/shore arena adapter is required. |
| 389 | Ragefire Chasm | Adapted | 1 / 1 | 4 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 409 | Molten Core | Adapted | 1 / 1 | 10 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 429 | Dire Maul | Adapted | 2 / 3 | 16 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 469 | Blackwing Lair | SourceProfiled | 0 / 1 | 8 | Suppression devices and Nefarian landing arena require a dedicated environment adapter. Missing verified event anchors: Nefarian. |
| 509 | Ruins of Ahn&#x27;Qiraj | Adapted | 1 / 1 | 6 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 531 | Ahn&#x27;Qiraj Temple | SourceProfiled | 0 / 1 | 9 | Ouro ground arena and encounter-specific route transitions require a dedicated adapter. Missing verified event anchors: Ouro. |
| 532 | Karazhan | SourceProfiled | 0 / 1 | 11 | Opera/chess shared actors and terrace access require dedicated interaction adapters. |
| 533 | Naxxramas | Adapted | 1 / 1 | 15 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 534 | The Battle for Mount Hyjal | SourceProfiled | 0 / 1 | 5 | Two-camp waves and faction-base transitions require a dedicated event adapter. |
| 540 | Hellfire Citadel: The Shattered Halls | Adapted | 1 / 1 | 3 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 542 | Hellfire Citadel: The Blood Furnace | Adapted | 1 / 1 | 3 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 543 | Hellfire Citadel: Ramparts | SourceProfiled | 0 / 1 | 3 | The final Vazruden event platform is disconnected in offline navigation; its generated ground arrival/route requires an explicit adapter. |
| 544 | Magtheridon&#x27;s Lair | Adapted | 1 / 1 | 1 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 545 | Coilfang: The Steamvault | Adapted | 1 / 1 | 3 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 546 | Coilfang: The Underbog | SourceProfiled | 0 / 1 | 4 | The Ghazan aquatic arena exit is disconnected in offline navigation; a verified generated swim/drop transition is required. |
| 547 | Coilfang: The Slave Pens | SourceProfiled | 0 / 1 | 3 | Required Slave Pens fall/swim transitions remain disconnected in offline navigation; generated group traversal needs an explicit proof or adapter. |
| 548 | Coilfang: Serpentshrine Cavern | SourceProfiled | 0 / 1 | 6 | Bridge console and submerged Lurker arena require a dedicated water/bridge adapter. Missing verified event anchors: The Lurker Below. |
| 550 | Tempest Keep | Adapted | 1 / 1 | 4 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 552 | Tempest Keep: The Arcatraz | Adapted | 1 / 1 | 4 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 553 | Tempest Keep: The Botanica | Adapted | 1 / 1 | 5 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 554 | Tempest Keep: The Mechanar | Adapted | 1 / 1 | 5 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 555 | Auchindoun: Shadow Labyrinth | Adapted | 1 / 1 | 4 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 556 | Auchindoun: Sethekk Halls | Adapted | 1 / 1 | 3 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 557 | Auchindoun: Mana-Tombs | SourceProfiled | 0 / 1 | 4 | Optional Yor event arena still lacks a source-verified ground anchor. Missing verified event anchors: Yor. |
| 558 | Auchindoun: Auchenai Crypts | Adapted | 1 / 1 | 2 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 560 | The Escape From Durnholde | SourceProfiled | 0 / 1 | 3 | Thrall escort/checkpoints and reset behavior require a dedicated escort adapter. Missing verified event anchors: Epoch Hunter, Captain Skarloc, Lieutenant Drake. |
| 564 | Black Temple | Adapted | 1 / 1 | 9 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 565 | Gruul&#x27;s Lair | Adapted | 1 / 1 | 2 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 568 | Zul&#x27;Aman | SourceProfiled | 0 / 1 | 6 | Gong/start/prisoner timed events require a dedicated event adapter. |
| 574 | Utgarde Keep | Adapted | 1 / 1 | 3 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 575 | Utgarde Pinnacle | Adapted | 1 / 1 | 4 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 576 | The Nexus | Adapted | 1 / 1 | 4 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 578 | The Oculus | SourceProfiled | 0 / 1 | 4 | Drake vehicle/platform travel requires a bot-safe transport adapter. |
| 580 | The Sunwell | SourceProfiled | 0 / 1 | 6 | Source-profiled; native environment contract requires further adapter validation. Missing verified event anchors: Felmyst, M'uru. |
| 585 | Magister&#x27;s Terrace | Adapted | 1 / 1 | 4 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 595 | The Culling of Stratholme | SourceProfiled | 0 / 1 | 4 | Arthas escort/waves/time-event doors require a dedicated event adapter. Missing verified event anchors: Meathook, Salram the Fleshcrafter, Chrono-Lord Epoch, Mal'ganis. |
| 598 | Sunwell Fix (Unused) | Excluded | 0 / 0 | 0 | Unused/development DBC map without instance source. |
| 599 | Halls of Stone | Adapted | 1 / 1 | 4 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 600 | Drak&#x27;Tharon Keep | Adapted | 1 / 1 | 4 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 601 | Azjol-Nerub | SourceProfiled | 0 / 1 | 3 | Hadronox to Anubarak uses a required descent outside the static walking graph; generated bot-safe descent must be adapted and verified. |
| 602 | Halls of Lightning | Adapted | 1 / 1 | 4 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 603 | Ulduar | SourceProfiled | 0 / 1 | 14 | Vehicle entrance, tram, lifts and keeper teleporters require explicit transport/layout adapters. Missing verified event anchors: Yogg-Saron, Algalon the Observer. |
| 604 | Gundrak | Adapted | 1 / 1 | 5 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 608 | Violet Hold | SourceProfiled | 0 / 1 | 3 | Prisoner alternatives/cells/portal waves require a dedicated wave director. |
| 615 | The Obsidian Sanctum | SourceProfiled | 0 / 1 | 4 | Drake and Sartharion arena routes require magma/unsafe terrain outside the bot-safe navigation graph; safe generated routes need an explicit adapter. |
| 616 | The Eye of Eternity | SourceProfiled | 0 / 1 | 1 | No standalone VMAP tree; aerial/vehicle platform requires a dedicated geometry adapter. |
| 619 | Ahn&#x27;kahet: The Old Kingdom | Adapted | 1 / 1 | 5 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 624 | Vault of Archavon | Adapted | 1 / 1 | 4 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 631 | Icecrown Citadel | SourceProfiled | 0 / 1 | 12 | Gunship/transports and phased floor transitions require a full route adapter. Missing verified event anchors: Icecrown Gunship Battle, Sindragosa. Unresolved native gate-to-encounter bindings: GO_CRIMSON_HALL_DOOR, GO_GREEN_DRAGON_BOSS_ENTRANCE. |
| 632 | The Forge of Souls | Adapted | 1 / 1 | 2 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 649 | Trial of the Crusader | SourceProfiled | 0 / 1 | 5 | Sequential shared-arena encounters and collapsing floor require a wave/platform adapter. Missing verified event anchors: Northrend Beasts, Lord Jaraxxus, Faction Champions, Val'kyr Twins, Anub'arak. |
| 650 | Trial of the Champion | SourceProfiled | 0 / 1 | 3 | Joust/start event and sequential shared arena require a vehicle/event adapter. |
| 658 | Pit of Saron | Adapted | 1 / 1 | 3 | Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof. |
| 668 | Halls of Reflection | SourceProfiled | 0 / 1 | 3 | Escape escort, ice walls and timed waves require a dedicated event adapter. |
| 724 | The Ruby Sanctum | SourceProfiled | 0 / 1 | 4 | Halion phase portals and separate combat planes require an instance-plane adapter. |

Implementation totals:77 profiles; 37 adapted map profiles, 41 eligible connected layouts, 37 researched-only map profiles and3 excluded development maps.

See [ground and route validation](DM-ground-route-validation.md) for asset, endpoint, ordinary walking/swimming and native transition evidence. Deadmines7, MoltenCore10 and Naxxramas15 remain complete profiles. Naxx uses canonical encounter-state slots independently of its four physical wing routes; the Sapphiron hub transfer remains an explicit native teleport.

Required VMap model/collision preflight still runs before every teleport. Static Detour proof does not establish opened dynamic gates, transport movement, mechanic combat, latency, or HD-client visuals. Native bridge/elevator edges are separate runtime acceptance checks, not mislabeled missing-navmesh errors.

## Source-backed environment boundaries

The37 adapted profiles remain candidates for per-run proof, not a declaration that all content was played through.
Gundrak uses native alternative statue/collision states and the collision SmartAI signal; Naxxramas preserves
native unlocked out-of-combat portal use. Razorfen Downs has an owned two-wave gong adapter before its guardian.
Dire Maul East/North have explicit passage/key/guardian contracts; West remains researched-only. Pit of Saron
uses its own scoped tunnel stalker/icicle producer, with native area-trigger activation and immediate teardown.
Unknown native temporary/custom creatures default to quarantine and no native rewards. Reviewed fire-trigger
sources retain their hazard behavior. See [the adapter contract](DMEncounter-and-map-adapters.md) for details.

The published JSON evidence is refreshed from the compiled catalog, retaining historical reset-spawn provenance.
It includes required device prerequisites and the active environment-helper list. The compiled catalog remains
the runtime selection source; JSON alone cannot enable an unsupported map.
