# Dungeon Master implementation and acceptance inventory — 2026-12-11

Scope: `mortoize/mod-dungeon-master`, `feature/random-expeditions`, with the necessary Playerbot-core bridges.
No production Monster changes or upstream PR are included. This inventory records all R01–R40 individually.
“Implemented” describes source behavior; it does not replace the canonical runtime/client acceptance matrix.

Pure module policy run: **75/75 passed** (26 expedition +19 run +7 encounter +4 environment +11 map +2 ground-anchor +6 Pit-environment cases), with
`clang++ --coverage -std=c++20 -Wall -Wextra -Werror` and installed GoogleTest. The selected binary includes both
DMGroundAnchor regressions. It excludes two existing core-dependent DMBossSpawnQueryTest cases; the full core
unit_tests inventory therefore contains77 DM cases at this source boundary. Focused runtime translation units
pass syntax checks. Negative controls detect both missing guardian-capacity reservation and acceptance of a
wrong-run temporary actor claim. Parent image13 actual QA confirms Deadmines7 preflight, five-player admission,
faction14/aggressive auto-aggro, a natural first guardian kill with1→3 phase progression and committed reward
claim delivery. Complete-map, raid and fault-injection checks continue in the parent work log.

| ID | Implemented behavior | Source | Evidence / remaining acceptance |
|---|---|---|---|
| R01 | Seeded independent content/model/encounter/reward streams; sorted rosters and pools; persisted blueprint. | DMExpeditionPolicy, DungeonMasterMgr, DMGeneratedActors | Pure seed/phase tests pass; actual out/in preserved the same private instance and blueprint SHA; varied-seed replay checks remain. |
| R02 | Nine mode/tier profiles; separate native map difficulty and participant capacity. | DMExpeditionRuntime, DMExpeditionPolicy | Pure profile tests; all-nine server admission/start matrix pending. |
| R03 | Individual minimum, average level/iLvl and roster count gates; bots counted; invalid profiles closed. | DMExpeditionPolicy, CollectExpeditionMembers | Pure boundaries pass; server item-level and stale action checks pending. |
| R04 | Frozen rule/profile/roster/phase/geometry/catalog snapshots; versioned blueprint and actor plans. | DMTypes, JournalRun, JournalActorPlan | Source reviewed; reload and gear-change server checks pending. |
| R05 | Faction14 aggressive normalization on combat actor paths and resets. | NormalizeGeneratedCombatActor, generated AIs | Image13 five-player GM-off first-guardian auto-aggro passed with faction14/react2/combat1; cross-faction and client visuals remain acceptance checks. |
| R06 | Actual NPC body warns about GM protection; no silent mode toggle. | npc_dungeon_master::Finish | Two-client/UI observation pending. |
| R07 | Semantic role/name/movement/vehicle/helper filter plus usable model bounds; valid ground types retained. | CombatActorRejection, HasUsableGeneratedModel | Pure rejection tests pass; actual template/model samples pending. |
| R08 | Explicit factory/event normalization; deferred exact-run temporary claims and default unknown-summon quarantine; actual difficulty template checked; confirmed-dead respawn stays passive. | SpawnPlannedActor, ScaleSummonedCreature, ExpeditionCreatureScript | Initial native AI is intercepted before CreatureScript/SmartAI; runtime summon/respawn checks pending. |
| R09 | Room-dependent 4/7/12 boss-height targets; model/type/role multipliers and alternate models. | FitGeneratedCreature, GeometrySettings | Pure geometry tests pass; HD-client visual sizing pending. |
| R10 | Floor/ceiling/wall sampling across full movement envelope; bounded reach/leash and alternate points. | FitGeneratedCreature, FitArenaModel | Required boss model/arena/leash/phase preflight runs before teleport, with frozen fit reused on activation; full client traversal pending. |
| R11 | Selective gates/devices/traps/helpers, explicit Gundrak alternative collision states, Naxx native portal use, RFD owned gong waves, Dire Maul ward/key passages and owned Pit icicles; native reward chests blocked. | ExpeditionInstanceScript, EnvironmentDirector | Only audited adapters enabled; Dire Maul West and unproved route/vehicle maps stay closed. Per-layout actual device/trap traversal remains pending. |
| R12 | One authoritative InstanceScript encounter state read by environment director; real death advances once. | SetGeneratedEncounterState, HandleCreatureDeath | Pure graph/event tests pass; duplicate death/reset server checks pending. |
| R13 | Source-native full rosters, including Deadmines7/MC10/Naxx15; no 1/2/3 mode cap. | DMMapProfileData, PopulateDungeon | Source/data tests pass; three complete-map server traversals pending. |
| R14 | Native roster default, validated optional min/max connected prefixes; Naxx keeps canonical15. | SelectEncounterAnchors, StartDungeon | Static graph/count and all required geometry are verified before teleport; bounded seeded alternative templates share the original filtered pool; trash remains staged. |
| R15 | All77 maps researched:37 Adapted,37 SourceProfiled,3 Excluded; per-layout status and reasons. | DMMapProfileEvidence.json, support matrix | Adapted means implemented, not runtime-certified. Research-only complex layouts remain fail-closed. |
| R16 | Explicit event-arena anchors; Scarlet Monastery four layouts and Dire Maul separate wings with East ward/North key contracts. | DMMapProfileData, MapLayout | Pure entrance/layout tests pass; Dire Maul West remains researched-only. |
| R17 | Seeded1–3 total phases, unique decreasing HP thresholds, configured window/gap, monotonic advancement. | GenerateEncounterPlan, PhaseState | Seven encounter policy tests pass; actual three-phase guardian announced61%/19% transitions and reached phase3; forced1/2 cases remain. |
| R18 | Different loadouts/target styles, grace/action spacing and burst-safe transitions without HP lock. | PhasedEncounterAI | Pure timing tests pass; actual first-guardian natural combat and skipped-threshold progression passed; broader cast/evade matrix remains. |
| R19 | 4748 candidates classified;33 initial definitions;17 ported roots; runtime SpellInfo checks. | DMEncounterCandidateStatus.json, AvailableEncounterMechanics | Candidate inventory is never a random-spell whitelist; native packet evidence confirms Pound53509/Cleave15284 in a generated encounter; all-root/school matrix remains. |
| R20 | Owned mechanic adapters guard root/trigger/fixed destination/difficulty dependencies; global SpellInfo unchanged. | DMEncounterAI, mechanic SQL | Native binding audit documented; each approved root still needs isolated combat checks. |
| R21 | Mechanic compatibility, room, participant, level and capability filters; telegraph and hazard budgets. | DMEncounterPolicy, PhasedEncounterAI | Pure compatibility/timing tests pass; solo/party/raid counterplay pending. |
| R22 | Scoped custom encounter flag bypasses native PB map strategies; public hazard bridge only. | Core PublicEncounterHazards + PlayerBots integration | Parent owns bridge tests; real melee/ranged/healer bot reactions pending. |
| R23 | Actual dynamic English NPC text; explanation/locked reason/statistics are body text, actions revalidated. | npc_dungeon_master, core PlayerMenu API | Final packet/cache and two-user client verification pending. |
| R24 | Possible nature/mode/tier/reward requirements and route-size duration estimate; hidden thresholds/spells in GM inspect. | NPC review, DescribePhasedEncounter | Readable combat telegraphs implemented; UI/cast observation pending. |
| R25 | Out to original point, in to identical private instance; combat/death/fall/vehicle/pending checks. | TeleportExpeditionPlayer | Removed members can still exit but cannot return; re-resolve after teleports. Actual out/in preserved36/1 and the same blueprint; configured immediate-return cooldown denied then later permitted reentry. Client eye integration is separate. |
| R26 | Fixed roster, native group remove/disband/leader events, no backfill, sticky kick reentry closure, last-human empty grace. | DungeonMasterMgr::Update, player hooks | Source review complete; disconnect/kick/reconnect server scenarios pending. |
| R27 | Phase scheduler/hazard/helper/summon/aura reset, immediate Pit run-end stop; same actor plan; no unloaded-pointer kill. | ActorLife, CleanupSession, PhasedEncounterAI | Ownership/death pure tests pass; repeat wipe/abort leakage checks pending. |
| R28 | Exact Run/map/instance/actor identity; private reservation before AddToMap; native initial AI intercepted; deferred factory claims default unknown non-DB actors to quarantine. | ActorIdentity, owned registry, factory override | Pure ownership tests pass; two simultaneous DM plus native control instance pending. |
| R29 | Private-scope native rewards default off, including unclaimed native summons/environment; verified planned boss/trash/rare retain one native XP path; skin/pickpocket veto. | dm_unit_script, dm_loot_script, core policy hooks | Parent owns core tests; same-template native-instance economy control pending. |
| R30 | Level/iLvl bands on all fallbacks; class/race/faction/proficiency/skill checks; native group rolls. | SelectRewardItem, FillCreatureLoot | Pure band tests pass; actual item/proficiency and Need/Greed runtime checks pending. |
| R31 | Atomic death/recipient intent, final run/result and unique claims; pointer-free bounded queue; async prepared worker; atomic item/mail delivery. | DMRewardDatabase, DMRewardService | Commit-ACK gates success/floor/stat messages and cleanup. Parent SQL tests passed duplicate/concurrent cap/rollback; hard-crash/mail-veto/offline/bag-full runtime checks pending. |
| R32 | One native XP path and one extra multiplier; bounded global corpse/completion/whole-Rogue gold budgets. | dm_player_script, RunRules, Rogue GoldRemaining | Pure legacy reward/growth tests pass; numeric XP/gold server checks pending. |
| R33 | Global versus personal counts separated; full profile/layout/version ranking key; legacy rows preserved. | JournalRunResult, RoguelikeMgr::SaveStats | Source reviewed; multi-player and profile-isolation DB assertions pending. |
| R34 | Validated active configuration snapshots; invalid rules closed; disable drains ownership; inactive add knobs unexposed. | LoadExpeditionSettings, RunRules, RoguelikeRun snapshots | Reload/disable server matrix pending; inherited aliases are documented separately. |
| R35 | Legacy/Rogue share private reservation, actor/loot/reward safety; unique floor RunIds and parent epoch; own capped60000 aura. | RoguelikeMgr, LegacyFloorScale, owned aura script | Modern and enabled Rogue actions coexist in the NPC; historical classic entry stays internal. Original stats retained; floor/wipe/end/aura server checks remain. |
| R36 | Versioned journal, active-run restart abort, orphan temporary bind recovery, pending reward replay. | InitializeRewardService, RecoverOrphanedExpeditionBinds | Combat continuation intentionally unsupported; real restart recovery pending. |
| R37 | Boss-first activation with reserved guardian slots, bounded near-player population, safe idle unload, bounded hazard/worker batches and empty grace. | ActivatePlannedActors, reward worker, PhasedEncounterAI | No missing-pointer death/5000 elite sweep; large-map/leak/tick measurements pending. |
| R38 | Additive module migrations; no base SQL/NPC coordinate reset; Playerbot-core APIs; own fork, no PR. | Module SQL updates, parent release workflow | Parent owns final clean build, pinned commits, fork pushes and release evidence; Monster untouched this round. |
| R39 | Per-nine-profile80 rules:Party47241/Raid49426; boss/completion amounts, bot/min-level gates, optional UTC cap. | EmblemRule, EarnEncounterRewards, dm_reward_budgets | Pure emblem tests and isolated prepared-SQL duplicate/concurrent-cap/rollback cases pass; currency/vendor/client checks pending. |
| R40 | Global minimum applies each human/bot on NPC/command/direct/legacy/Rogue entry with stricter profile gates. | AdmissionFailure, CreateSession, CollectExpeditionMembers | Pure exact-boundary/no-average-bypass tests pass; server entry-path matrix pending. |

The complete source-backed map matrix and mechanic/native-binding audit are adjacent documents.
No boss-add mechanic is currently approved: helper-dependent summon candidates remain adapter-required;
the current public hazard helper is a passive visual, while environmental event waves are separate actors.
The 37 adapted map profiles are eligible for per-run proof, not claims of complete client traversal.

Unfinished combat is safe-aborted on restart; checkpoint combat resume is a future policy. Required geometry
failures abort rather than silently dropping a boss. The private map is created without player movement;
required arenas, models, leash and phase plans are proved one actor at a time before teleport is permitted.
Successful display/scale/reach/movement metadata is frozen and reused for staged activation.

Apply only additive `data/sql/*/updates` migrations. The character migration creates eight tables and keeps
legacy statistics, characters/accounts and city NPC spawns. Do not replay upstream destructive setup SQL.
Private evidence lives under `.git/testagent/implementation-20261211`; parent evidence lives under core
`.git/testagent/three-modules-20261211`. HD-client presentation, two-client NPC cache, currency/vendor,
real aggro and final visual gameplay acceptance remain the user's manual checks.
