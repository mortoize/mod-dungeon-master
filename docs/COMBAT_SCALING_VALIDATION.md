# Combat scaling validation — 2026-12-12

Scope: generated Dungeon Master expeditions and Roguelike only. The compatible core is the Playerbot fork.
The two core extensions are default-allow socket policy dispatch and read-only loot-definition inspection.
Native loot rolling, ordinary instances and other modules do not opt into DM combat policies.

## Behavioral evidence

The GTest names below identify executable cases, not a claim that a real client traversed every map.

| Requirement | Evidence |
| --- | --- |
| Thirty-yard acquisition with exact boundary | `DMPursuitPolicy.AcquiresAtThirtyYardsButNeverBeyondTheConfiguredBoundary` |
| Persistent eligible threat beyond previous leashes/LOS | `DMPursuitPolicy.RetainsEligibleThreatBeyondBothOldRangesWithoutCurrentLineOfSight` |
| No unauthorized, hidden, dead or invulnerable proximity target | `DMPursuitPolicy.SharedEligibilityRejectsUnauthorizedDeadHiddenOrUnattackableTargets` |
| Body clearance and real no-path grace | `DMPursuitPolicy.TravelShrinkFitsTheMostRestrictiveMeasuredCeilingOrDoor`, `NoPathGraceStartsAtZeroAndRepeatedFailuresDoNotExtendTheDeadline` |
| Controlled movement/casting pauses the clock | `DMPursuitPolicy.FearOrCastingPausesTheNoPathClockWithoutDiscardingPreviousBlockedTime` |
| Warnings keep room for counterplay | `DMPursuitPolicy.AreaMechanicsReserveEscapeSpaceAndSkipUnsafeCorridors`, `PendingGroundAndRandomTargetWarningsCanFollowWhileFixedOrActualCastsStop` |
| Independent level, mode, gear and difficulty | `DMScalingPolicy.TargetLevelSelectsExpansionAndBlendsBothBoundaries`, `EveryLevelHasAUsableSmoothReferenceAndStrictDifficultyProgression` |
| Independent offensive/durability budgets | `DMScalingPolicy.OffenseRaisesEnemyHealthAndDurabilityRaisesEnemyDamageIndependently` |
| Low-level solo/group bosses and final-hit safety | `DMScalingPolicy.SoloMeleePressureRisesSmoothlyRatherThanUsingAFullGroupLowLevelDamageBudget`, `GroupBossLowLevelBudgetIsSmoothWhileSoloAndEndgameKeepTheirOwnBaselines`, `ActorHitSafetyIsTieredAndIdempotentWithoutChargingTheSameTickTwice` |
| Spell budget once; wide arithmetic | `DMScalingPolicy.BossUsesWrathBaselineOnceAndDoesNotApplyGearAgainAtSpellLayer`, `DMEncounterPolicy.MechanicDamageClampsInWideArithmeticBeforeNarrowing` |
| Overlapping hazards bounded | `DMScalingPolicy.OverlappingHazardsShareAWindowBudgetAndRecoverAfterExpiry` |
| All-slot level-relative gear | `DMGearPolicyTest.SourceReferenceLoadoutDefinesOneHundredAndIndependentPowerDimensions`, `CanonicalWeaponPackageTreatsTwoHandAndDualWieldEquallyWithoutDoubleCounting` |
| Shields, hunter ranged, broken gear, active enhancements | `DMGearPolicyTest.ShieldTankRequiresShieldWhileBearAndDeathKnightDoNot`, `HunterRequiresRangedAndDoesNotUseMeleeWeaponDpsAsItsPrimaryPower`, `BrokenItemsAndTheirEnchantmentsGiveNoBudget`, `EnhancementsAreCappedForAdmissionButFullActivePowerStillDetectsUpgrades` |
| Starter caster stays eligible for Normal | `DMGearPolicyTest.StarterCastersRemainValidWithoutStatGearOrWandButDoNotGainHeroicReadiness` |
| Loot source group/reference semantics | `DMGearPolicyTest.LootSourceReachabilityHonorsNativeExplicitOrderModeAndMissingDefinitions`, `LootTemplateInspectionTest.VisitsDirectGroupedAndReferenceDefinitionsWithoutRolling` |
| Separate team/individual readiness and level gates | `DMAdmissionPolicyTest.HeroicAverageBoundaryIsIndependentOfIndividualMinimum`, `StrongCarryCannotBypassIndividualReadinessBoundary`, `GoodLowLevelGearDoesNotBypassTheMinimumCharacterLevel` |
| No downgear, floor-reset or HP-heal exploit | `DMScalingPolicy.HighWaterSurvivesDowngradeOfflineAssessmentAndRoleChanges`, `LegitimateLevelUpStartsANewReferenceButAnotherFloorDoesNot`, `RebudgetingCannotHealADamagedActorOrReviveADeadActor` |
| Equipment changes, raw compatibility and default-allow socket hook | `DMGearPolicyTest.RawReplacementUsesNativeFifteenSlotsAndHeirloomScalingWithoutSourceReferences`, `RawAtomicWeaponAndJewelrySwapsNeverDoubleCountTheMovedItem`, `SocketGemPolicyTest.EnabledVetoCancelsSocketOperationAndDisabledHookDoesNotRun` |
| Excluded city members released, temporary returns guarded | `DMAdmissionPolicyTest.EquipmentGuardReleasesExcludedCityMembersButProtectsReturnsAndInsideContributors` |
| Roguelike raid capacity/maps use captured mode | `DMScalingPolicy.GroupModeMapsBothNormalAndHeroicNativeRaidSizesConsistently`, `CapturedRaidModeCannotSelectAPartyMapOrAnUndersizedRaidLayout` |
| Adaptive loot stays under level/mode ceiling | `DMAdmissionPolicyTest.BetterGearNarrowsRewardsWithinTierWithoutRaisingTheCeiling` |

## Executed checks

The final local Linux/amd64 Docker build compiled the full Playerbot core, worldserver, authserver, tools and all
installed modules with Clang in RelWithDebInfo mode. The test target ran the executable under the same exclusive
BuildKit cache lock as compilation.

- Focused filter: `DM*:LootTemplateInspectionTest.*:SocketGemPolicyTest.*` — **168 passed, zero failures/errors/skips**.
- Full native GTest/CTest run: **11753 cases, 6274 passed, 5479 conditionally skipped, zero failures**.
  The skips belong to existing parameterized cases whose data lacks the feature under test (for example a spell
  entry with no cooldown); they are not reported as successful tests.
- Full core C++ codestyle check passed. All nine canonical checks passed on changed module lines and new C++ files;
  the unchanged legacy module code still emits 158 existing diagnostics. Added C++ lines meet the 120-column limit.
- `git diff --check` passed in both repositories. The required SQL codestyle check passed; no SQL is changed here.

## Native local-server smoke

The final compiled test image started against the existing isolated local QA database and extracted client data.
No host ports were exposed. Native random-bot autologin supplied one real level-80 mage session; the scheduler was
then paused through its own configuration while that session remained online. These are native console operations,
not a new protocol/e2e harness or an HD-client playtest.

- Startup built a 17192-item source reference catalog. `reload config` rebuilt it successfully.
- `dm gear Keilteema` returned a valid assessment: raw iLvl 199.13, readiness 259.40, offense 2.1663,
  durability 2.4837, 16 expected/equipped slots. These numbers illustrate different metrics, not a balance target.
- `dm start Keilteema 0 0` created seeded Party Normal run 10417612824812660875 on Gundrak map 604,
  private instance 1, effective level 80, 143 planned mobs and 5 bosses. Two unsafe trash positions were explicitly
  omitted without rewards. `dm inspect 1` reported scaling version 3, epoch 1, HP gear 2.839, damage gear 1.726,
  acquisition 30 yards and 10000 ms no-path grace.
- All 33 loaded alive planned actors were faction 14/react aggressive, with zero faction/reaction anomalies.
- `dm travel Keilteema out` returned the bot to Stormwind; `in` returned it to the same map 604/instance 1,
  preserving the seed, roster, encounter counters and scaling epoch. Native position inspection confirmed both maps.
- `dm end 1` removed the active session and returned the bot. Shutdown reported zero sessions and exited cleanly.
- With only local QA `Rate.Drop.Item.Rare` temporarily 0, config reload changed eligible source IDs 17192→17042;
  restoring its original value restored 17192. The original QA rate was restored before shutdown.
- Both temporary world processes and the QA database were shut down; no QA volume was deleted.

The built image's hashes match all changed C++/test/config/CMake source files exactly. This smoke does not exercise
actual player kiting, sustained boss combat or loot completion; those remain client/manual checks below.

## Review and limits

Assertions were reviewed for boundary discrimination, independent expected numbers, bad input handling and meaningful
before/after distinctions. Gap review found and fixed starter casters without offensive stats, excluded-member guards,
raw-mode equipment swaps and stale source eligibility after config reload. This was static gap review, not a mutation
score or measured coverage claim. Actual runtime adapters are compiled with the full Playerbot core and all modules.

Source-backed readiness is an equipment-budget proxy. Initial thresholds and combat constants need class/level/client
playtesting. Unit tests do not establish full-instance traversal, elevator behavior, every moving-door geometry,
telegraph readability, tank/heal bot decision quality, measured clear times or concurrent-player load capacity.
No external CI result is asserted. No Monster deployment or production database migration is part of this update.
