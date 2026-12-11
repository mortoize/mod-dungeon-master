# Dungeon Master implementation and acceptance inventory — 2026-12-11

Scope: `mortoize/mod-dungeon-master`, `feature/random-expeditions`, with the necessary Playerbot-core bridges.
No production Monster changes or upstream PR are included. This inventory records all R01–R40 individually.
“Implemented” describes source behavior; it does not replace the canonical runtime/client acceptance matrix.

Pure module policy run: **77/77 passed** (26 expedition +19 run +7 encounter +4 environment +11 map +3 ground-anchor +7 Pit-environment cases), with
`clang++ --coverage -std=c++20 -Wall -Wextra -Werror` and installed GoogleTest. The selected binary includes all three
DMGroundAnchor regressions. It excludes two existing core-dependent DMBossSpawnQueryTest cases; the full core
unit_tests inventory contains 79 DM cases, all passed in the exact image 15 build. That full binary ran 11663 cases
in 122 suites:6184 passed,5479 upstream cases skipped, zero failures. All 141 focused cases passed (79 DM,
35 FastForward,8 Character Services and 19 core bridges). Focused runtime translation units pass syntax checks. Negative controls detect both missing guardian-capacity reservation and acceptance of a
wrong-run temporary actor claim. Parent image 13 actual QA confirms the complete seven-guardian Deadmines party run described below.
The remaining profile combinations, complete traversal, fault-injection matrix and client presentation checks
remain separate acceptance gates. Parent full-suite results are recorded in the shared project work log.

## Confirmed isolated runtime checks

The image 13 fixture used a five-member level 80 party, with GM protection off for the active player.
All seven required guardians passed preflight and admitted the same fixed party into the reserved instance.
Loaded combat actors reported faction 14, aggressive reaction and no normalization anomaly; the first guardian
engaged automatically. Temporary out/in preserved the same private map/instance and blueprint hash. Immediate
reentry obeyed the configured cooldown; a later retry succeeded.

The run finished seven of seven guardians. Four were killed naturally by the bots; three used GM damage/kill
assistance, and GM teleports moved between arenas. This is a targeted server check, not an unassisted balance
or continuous traversal playtest. Native combat packets include Pound 53509 and Cleave 15284. The observed
three-phase guardian progressed from phase 1 to phase 3 and announced its 61%/19% transitions.

The native utility-chest opening and loot path yielded one Defias Gunpowder 5397. Using cannon 16398 consumed
that one item and changed Ironclad Door 16397 from ready 1 to active 0. This verifies the actual item-consumption
and native door-state path, rather than only a policy predicate.

Seven unique boss events each committed one Triumph claim. Final event 0 committed two Triumph, item 37361
and 100000 copper. All corresponding claims were delivered once through mail, yielding exactly nine Triumph
in the recipient's owned item records, including mail attachments. They are mailed entitlements, not a claim
of nine items directly inserted into bags. The run row was completed/ended; the saving message preceded
commit acknowledgement, and only then did the completion message and 30-second exit countdown appear.

Image 14 Party.Heroic and Party.Mythic starts each prepared the complete seven-guardian layout. The scoped
custom-encounter flag changed false→true→false across Party.Heroic entry/exit. This validates bridge scoping,
not a claim that every bot dodged every mechanic.

Image 14 Raid 10 completed Molten Core with ten actual level 80 group members, average equipped item level 246.9,
all ten required guardians and 214 planned trash. The first guardian was naturally killed and progressed through
its three phases; nine further guardians used GM kill assistance. Its 2777840 HP came from a retained **local QA
Raid 10.Normal.HealthMultiplier=20 override**, so this is a stress/profile-configuration check, not default combat
balance. The override was removed and configuration reloaded afterward; production configuration was untouched.
The selected loot band was 200–219. Boss plus completion claims mailed exactly twelve Frost; all thirteen claim
rows were delivered. Permanent native raid bindings stayed zero after boss kills; ten temporary private bindings
existed during the run, then all were removed on cleanup. An unanswered native loot roll delayed exit beyond the
scheduled 30 seconds until its native timeout; the completion message now explicitly explains that possible delay.

Image 14 Raid 25.Normal completed the complete fifteen-encounter Naxxramas layout with 25 actual online level 80
members and average item level 248. It planned 524 trash and selected loot 213–232. The first guardian was naturally
killed at default configuration (299152 HP), with native Frostbolt 28478 and Ice Nova 47772 casts; the other fourteen
used GM kill assistance. Fifteen boss plus two completion Frost yielded seventeen mailed Frost, across eighteen
successfully delivered claim rows including equipment 45427 and gold. Combined MC+Naxx owned Frost records totaled
exactly 29 (12+17), including mail. All 25 native character-instance bindings remained nonpermanent after the full clear.
Using unlocked portal 181576 invoked native spell 28444 and moved the player to the Sapphiron hub landing in the
same reserved instance 7. This is native portal-use evidence, not only a gate-state predicate.

Image 14 Razorfen Downs used the actual gong 148917: the first activation created ten owned 7349 actors, the second
four 7351 actors, and the final activation released the single planned 434 guardian, with no native Tuten'kash
duplicate. The fourteen wave actors produced zero reward claims and zero boss credit before the guardian; its
subsequent assisted kill committed and delivered one boss claim. Wave kills mixed bots and GM assistance. A repeat
use did not establish the combat-denial branch, because bots could already have killed actors between observations;
that branch remains a separate acceptance check. The fixture's original hourly-instance limit was increased locally
for repeated QA entries; production configuration was untouched.

Image 14 Gundrak used the actual three native altars after their prerequisite guardians. After the five-second
transition, statues 192564/192565/192566/192567 and collision 192633 all reported `ACTIVE_ALTERNATIVE=2`;
trapdoor 193188 remained `READY=1`, matching native source. The collision SmartAI is retained and signalled by
the adapter. This verifies live object states, not HD animation or a complete physical bridge walkthrough.

Image 14 Pit of Saron retained native access restrictions: the own QA characters first had to satisfy the native
quest requirement. After the first two guardians and crossing the real entrance trigger, twenty seconds of
observation recorded 23 native 69424 casts,23 icicle 36847 GUIDs and 17 Ice Shards 69425 casts. Crossing exit 5633,
waiting beyond the 8.5-second helper grace and returning to the entrance produced zero new 69424/69425 casts.
The run remained alive at 2/3 guardians, proving the exit-stop/no-rearm path rather than merely teardown or
out-of-range observation. This records the actual producer/spell lifecycle; hit damage, warning readability and
bot avoidance still need their own checks. The legacy-private compatibility policy is separately covered by
seven pure Pit cases.

Image 14 disabled new admission during an active Pit run at 2/3 guardians. Killing its last guardian still
completed the run with five mailed Triumph (three boss plus two completion) and an unchanged blueprint hash; a later outside start was rejected
until the switch was restored. With a local 30-second empty grace, the only human outside and a bot deliberately
remaining inside, the run expired, returned the bot and removed every temporary binding. A separate native kick,
out and reinvitation into the same original party allowed the removed bot to leave but denied reentry. These
exercise the actual drain, last-human and sticky-kick paths; the grace override was fixture-only.

A Dragonkin-themed Raid 25.Heroic start later correctly rejected Maexxna's rear reset pocket. The generated anchor
was corrected to a source-boundary-based, independently measured open combat point in the same room, without
relaxing any collision/readability limit or dropping an encounter. All eight rejected SQL/DBC body fixtures fit the
new complete measured circle; the dedicated regression and old-anchor negative control pass. The exact image 15 retry forced the single Dragonkin theme with 25 actual Heroic members and succeeded
on its first attempt with all 15 required guardians. This proves preflight/server geometry, not an unassisted
Heroic completion. Maexxna used 15689/display 15363 at the corrected point plus a2.5 m offset: body 13.22 m wide,
4.27 m high and centre movement radius 2.5 m. A33-sample replay reproduced its scale within 0.005%. Larger circles
hit the gentle floor at the 0.5 m body-width ray and required scale below the unchanged 0.15 minimum. The visual
width box is conservative for broad wings; the occupied span is 18.2 m, not a2.5 m room. The 41.91 m is path length.
No further geometry limit or aggro-range change was made. See the [geometry record](DM-ground-route-validation.md) for precise measurements.

Image 14 also started the enabled roguelike action from the NPC alongside modern expeditions. Five online
level 80 members entered private Utgarde Keep with the configured legacy one-guardian prefix; ending returned
them safely. This verifies start/return, not a completed floor chain. The selected Prince Keleseth 572 has no
unselected prerequisite; bellows remain independently usable, while final Ingvar portcullises stay closed.
A source-only check found no missing required-device/selected-encounter dependency across 177 catalog prefix
graphs. Physical traversal of every shortened layout remains a separate check.

Image 15 also exercised legacy roguelike Pit with a fixture-only three-guardian count and five real members.
After two assisted prerequisite kills, its native tunnel produced eight 69424 and seven 69425 casts in 9.7 seconds.
The legacy count/maps/themes were restored afterward. This validates the common private-run hazard path,
not a completed multi-floor chain.

The first exact-image restart marked a staged active run `aborted-restart`. Before native login, an orphan DM
binding and an ordinary control binding both existed. Login removed only the DM binding and retained the control.
Delivered state stayed unchanged: 50 delivered claims, 54 mails, 270000 copper, 18 Triumph and 31 Frost.

The final production-runtime restart used the real entrypoint as UID/GID 1000. A real legacy Pit run had remained
active after graceful shutdown while waiting for loot rolls; startup marked it `aborted-restart`. Native login
first verified its saved map 658, then the server sent `NEW_WORLD` to map 0 at Stormwind (-8842,626,94.3), followed
by the client's `WORLDPORT_ACK`. A native `.saveall` chat command confirmed that all players were saved, and normal
logout completed with response values [0,1] and `LOGOUT_COMPLETE`. The character row ended at map 0, instance 0,
online 0, with its temporary DM binding removed. The earlier staged run24 end timestamp remained unchanged.
Exact SQL SHA comparison of 52 delivered own claims and their mail records was unchanged before/after this restart.
This proves natural restart safe-abort, native return/save/logout cleanup and no duplicate delivered rewards at
that boundary. It was neither a forced crash nor an injected pending-claim delivery probe. The earlier staged
normal-control binding preservation result remains separate; no second-restart normal-bind claim is inferred.
Evidence: `dm-native-recovery-production-python.json` in the parent work log.

All three production runtime images used the same tested DM `b3b40e1` / FastForward `9d3a443` source snapshot.
Default UID/GID 1000, dynamic-library resolution, embedded exact source manifest and version/help entrypoint checks
passed. The real database-import entrypoint ran twice: seven discovered module updates, exit 0, all databases
up to date. Native auth/world boot reported zero pending updates, and the auth TCP listener opened successfully.
These are local production-image packaging/boot checks. Registry publication and Monster rollout were not run;
they do not establish compatibility of an unverified fresh data package or production mount.

Private evidence: parent `dm-party-completion-claims-build13.txt`, `dm-native-gunpowder-cannon-build13.json`,
`dm-first-natural-kill-spells-build13.json` and `dm-phases-build13.json`. These fixture results do not certify
all schools/roots, all modes, a production realm, HD visuals, full opened-door traversal or hard-crash recovery.

| ID | Implemented behavior | Source | Evidence / remaining acceptance |
|---|---|---|---|
| R01 | Seeded independent content/model/encounter/reward streams; sorted rosters and pools; persisted blueprint. | DMExpeditionPolicy, DungeonMasterMgr, DMGeneratedActors | Pure seed/phase tests pass; actual out/in preserved the same private instance and blueprint SHA; varied-seed replay checks remain. |
| R02 | Nine mode/tier profiles; separate native map difficulty and participant capacity. | DMExpeditionRuntime, DMExpeditionPolicy | Actual Party.Normal completion, Heroic/Mythic starts, Raid 10 stress-profile and Raid 25.Normal default completion passed; remaining Heroic/Mythic raid combinations continue. |
| R03 | Individual minimum, average level/iLvl and roster count gates; bots counted; invalid profiles closed. | DMExpeditionPolicy, CollectExpeditionMembers | Pure boundaries pass; server item-level and stale action checks pending. |
| R04 | Frozen rule/profile/roster/phase/geometry/catalog snapshots; versioned blueprint and actor plans. | DMTypes, JournalRun, JournalActorPlan | Source reviewed; reload and gear-change server checks pending. |
| R05 | Faction 14 aggressive normalization on combat actor paths and resets. | NormalizeGeneratedCombatActor, generated AIs | Image 13 five-player GM-off first-guardian auto-aggro passed with faction 14/react 2/combat 1; cross-faction and client visuals remain acceptance checks. |
| R06 | Actual NPC body warns about GM protection; no silent mode toggle. | npc_dungeon_master::Finish | Two-client/UI observation pending. |
| R07 | Semantic role/name/movement/vehicle/helper filter plus usable model bounds; valid ground types retained. | CombatActorRejection, HasUsableGeneratedModel | Pure rejection tests pass; actual template/model samples pending. |
| R08 | Explicit factory/event normalization; deferred exact-run temporary claims and default unknown-summon quarantine; actual difficulty template checked; confirmed-dead respawn stays passive. | SpawnPlannedActor, ScaleSummonedCreature, ExpeditionCreatureScript | Initial native AI is intercepted before CreatureScript/SmartAI; runtime summon/respawn checks pending. |
| R09 | Room-dependent 4/7/12 boss-height targets; model/type/role multipliers and alternate models. | FitGeneratedCreature, GeometrySettings | Pure geometry tests pass; HD-client visual sizing pending. |
| R10 | Floor/ceiling/wall sampling across full movement envelope; bounded reach/leash and alternate points. | FitGeneratedCreature, FitArenaModel | Required boss model/arena/leash/phase preflight runs before teleport, with frozen fit reused on activation; full client traversal pending. |
| R11 | Selective gates/devices/traps/helpers, explicit Gundrak alternative collision states, Naxx native portal use, RFD owned gong waves, Dire Maul ward/key passages and owned Pit icicles; native reward chests blocked. | ExpeditionInstanceScript, EnvironmentDirector | Actual cannon/door, Naxx native portal, RFD 10+4 waves, Gundrak alternative object states and Pit icicle start/exit-stop passed. Full physical/HD traversals remain; West stays closed. |
| R12 | One authoritative InstanceScript encounter state read by environment director; real death advances once. | SetGeneratedEncounterState, HandleCreatureDeath | Pure graph/event tests pass; duplicate death/reset server checks pending. |
| R13 | Source-native full rosters, including Deadmines 7/MC 10/Naxx 15; no 1/2/3 mode cap. | DMMapProfileData, PopulateDungeon | Targeted complete rosters passed: Deadmines 7(4 natural/3 assisted), MC 10(1 natural/9 assisted, QA 20× HP) and Naxx 15(1 natural/14 assisted, default). GM arena travel; unassisted continuous routes remain. |
| R14 | Native roster default, validated optional min/max connected prefixes; Naxx keeps canonical 15. | SelectEncounterAnchors, StartDungeon | Static graph/count and all required geometry are verified before teleport; bounded seeded alternative templates share the original filtered pool; trash remains staged. |
| R15 | All 77 maps researched:37 Adapted,37 SourceProfiled,3 Excluded; per-layout status and reasons. | DMMapProfileEvidence.json, support matrix | Adapted means implemented, not runtime-certified. Research-only complex layouts remain fail-closed. |
| R16 | Explicit event-arena anchors; Scarlet Monastery four layouts and Dire Maul separate wings with East ward/North key contracts. | DMMapProfileData, MapLayout | Pure entrance/layout tests pass; Dire Maul West remains researched-only. |
| R17 | Seeded 1–3 total phases, unique decreasing HP thresholds, configured window/gap, monotonic advancement. | GenerateEncounterPlan, PhaseState | Seven encounter policy tests pass; actual three-phase guardian announced 61%/19% transitions and reached phase 3; forced 1/2 cases remain. |
| R18 | Different loadouts/target styles, grace/action spacing and burst-safe transitions without HP lock. | PhasedEncounterAI | Pure timing tests pass; actual first-guardian natural combat and skipped-threshold progression passed; broader cast/evade matrix remains. |
| R19 | 4748 candidates classified;33 initial definitions;17 ported roots; runtime SpellInfo checks. | DMEncounterCandidateStatus.json, AvailableEncounterMechanics | Candidate inventory is never a random-spell whitelist; native packets confirm Pound 53509/Cleave 15284/Frostbolt 28478/IceNova 47772; the complete 17-root matrix remains. |
| R20 | Owned mechanic adapters guard root/trigger/fixed destination/difficulty dependencies; global SpellInfo unchanged. | DMEncounterAI, mechanic SQL | Native binding audit documented; each approved root still needs isolated combat checks. |
| R21 | Mechanic compatibility, room, participant, level and capability filters; telegraph and hazard budgets. | DMEncounterPolicy, PhasedEncounterAI | Pure compatibility/timing tests pass; solo/party/raid counterplay pending. |
| R22 | Scoped custom encounter flag bypasses native PB map strategies; public hazard bridge only. | Core PublicEncounterHazards + PlayerBots integration | Actual custom flag false→true→false passed across private entry/exit. Parent owns bridge tests; real warning dodge/role reaction checks remain. |
| R23 | Actual dynamic English NPC text; explanation/locked reason/statistics are body text, actions revalidated. | npc_dungeon_master, core PlayerMenu API | Final packet/cache and two-user client verification pending. |
| R24 | Possible nature/mode/tier/reward requirements and route-size duration estimate; hidden thresholds/spells in GM inspect. | NPC review, DescribePhasedEncounter | Native `SMSG_SPELL_GO` casts observed in isolated encounters; HD telegraph visuals and NPC UI presentation remain manual checks. |
| R25 | Out to original point, in to identical private instance; combat/death/fall/vehicle/pending checks. | TeleportExpeditionPlayer | Removed members can still exit but cannot return; re-resolve after teleports. Actual out/in preserved 36/1 and the same blueprint; configured immediate-return cooldown denied then later permitted reentry. Client eye integration is separate. |
| R26 | Fixed roster, native group remove/disband/leader events, no backfill, sticky kick reentry closure, last-human empty grace. | DungeonMasterMgr::Update, player hooks | Actual 30 s last-human TTL ignored a remaining bot, returned it and cleaned binds; native kick/out/reinvite into the same party denied return. Broader disconnect/reconnect scenarios remain. |
| R27 | Phase scheduler/hazard/helper/summon/aura reset, immediate Pit run-end stop; same actor plan; no unloaded-pointer kill. | ActorLife, CleanupSession, PhasedEncounterAI | Ownership/death pure tests pass; repeat wipe/abort leakage checks pending. |
| R28 | Exact Run/map/instance/actor identity; private reservation before AddToMap; native initial AI intercepted; deferred factory claims default unknown non-DB actors to quarantine. | ActorIdentity, owned registry, factory override | Pure ownership tests pass; two simultaneous DM plus native control instance pending. |
| R29 | Private-scope native rewards default off, including unclaimed native summons/environment; verified planned boss/trash/rare retain one native XP path; skin/pickpocket veto. | dm_unit_script, dm_loot_script, core policy hooks | Actual Raid 10/25 clears retained zero permanent native binds; temporary Raid 10 binds cleaned to zero. Parent owns core tests; full native economy controls remain. |
| R30 | Level/iLvl bands on all fallbacks; class/race/faction/proficiency/skill checks; native group rolls. | SelectRewardItem, FillCreatureLoot | Pure band tests pass; actual item/proficiency and Need/Greed runtime checks pending. |
| R31 | Atomic death/recipient intent, final run/result and unique claims; pointer-free bounded queue; async prepared worker; atomic item/mail delivery. | DMRewardDatabase, DMRewardService | Commit-ACK gates success/floor/stat messages and cleanup. Actual 7 boss+completion claims delivered once and final success followed ACK. SQL duplicate/concurrent cap/rollback passed; fault-injection/offline/bag-full remain. |
| R32 | One native XP path and one extra multiplier; bounded global corpse/completion/whole-Rogue gold budgets. | dm_player_script, RunRules, Rogue GoldRemaining | Pure legacy reward/growth tests pass; numeric XP/gold server checks pending. |
| R33 | Global versus personal counts separated; full profile/layout/version ranking key; legacy rows preserved. | JournalRunResult, RoguelikeMgr::SaveStats | Source reviewed; multi-player and profile-isolation DB assertions pending. |
| R34 | Validated active configuration snapshots; invalid rules closed; disable drains ownership; inactive add knobs unexposed. | LoadExpeditionSettings, RunRules, RoguelikeRun snapshots | Actual disable-new-admission during active Pit preserved blueprint/rewards and drained completion; later admission denied until restored. Full reload/legacy matrix remains. |
| R35 | Legacy/Rogue share private reservation, actor/loot/reward safety; unique floor RunIds and parent epoch; own capped 60000 aura. | RoguelikeMgr, LegacyFloorScale, owned aura script | Actual NPC Rogue UK start/return and legacy-private Pit hazard passed. Historical classic entry stays internal; stats retained. Completed floor-chain/wipe/aura checks remain. |
| R36 | Versioned journal, active-run restart abort, orphan temporary bind recovery, pending reward replay. | InitializeRewardService, RecoverOrphanedExpeditionBinds | Real legacy-run restart safe-abort, native Stormwind return/save/logout and temporary-bind cleanup passed; 52 delivered claims/mail SQL SHA unchanged. Forced-crash/pending-delivery probes remain untested. |
| R37 | Boss-first activation with reserved guardian slots, bounded near-player population, safe idle unload, bounded hazard/worker batches and empty grace. | ActivatePlannedActors, reward worker, PhasedEncounterAI | No missing-pointer death/5000 elite sweep; large-map/leak/tick measurements pending. |
| R38 | Additive module migrations; no base SQL/NPC coordinate reset; Playerbot-core APIs; own fork, no PR. | Module SQL updates, parent release workflow | Same-source three production runtimes passed UID/GID, libraries, manifest and real entrypoint checks; importer twice/auth/world boot passed. Fork push is parent-owned; registry/Monster rollout not run. |
| R39 | Per-nine-profile 80 rules:Party 47241/Raid 49426; boss/completion amounts, bot/min-level gates, optional UTC cap. | EmblemRule, EarnEncounterRewards, dm_reward_budgets | Actual Party mailed 9 Triumph, Raid 10 mailed 12 Frost and Raid 25 mailed 17 Frost, with all claims delivered once. Prepared cap/rollback pass; currency/vendor/client checks remain. |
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

## Deployment data prerequisite

The runtime image alone does not establish collision-data compatibility. These checks used one complete local
MMAP v20 / VMAP_4.8 data mount, including its effective legacy M2 filenames. The original 46-map audit referenced
867 suffix-less M2 paths already present there; the entire mount contains 2613 such files. Their presence in a
pristine upstream v20 archive or the Monster mount was not verified in this task.

The core retains all stored model-name bytes. A trailing NUL followed by the loader's appended `.vmo` is truncated
by `fopen(c_str())`, effectively opening `Name.m2`; a clean non-NUL name opens `Name.m2.vmo`. No canonical-name
fallback was added. A matched extractor/data package can supply these expected paths; a version label alone is
insufficient. Mount the validated complete compatible data package, preserving its effective legacy paths, or
regenerate/canonicalize and revalidate filenames, headers, models, floors and runtime loading before enabling DM.
Do not infer fresh-data or Monster geometry readiness from this local QA result. Native loaders remain unchanged.
