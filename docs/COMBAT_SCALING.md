# Generated combat and level-relative equipment

This update is implemented in the module source. It is not automatically deployed to an existing server.
A compatible Playerbot core must provide the read-only `LootTemplate::ForEachEntry` API and the default-allow
`OnPlayerCanSocketGems` hook. These APIs do not alter native loot rolls or socketing without a consumer.

## Aggro, movement and resetting

Generated trash, elites, rares, event adds and bosses share a 30-yard acquisition policy. The distance is measured
between actor centers, so model size changes do not silently change the acquisition boundary. The target must belong
to the same active private run, be alive, hostile, attackable, in phase and detectable. Proximity acquisition also
requires line of sight. GM protection and normal stealth/feign-death eligibility remain meaningful.

Once combat starts, leaving the acquisition radius, the original spawn circle or 65 yards does not abandon the fight.
The target remains on the native threat list; the module does not repeatedly replace the tank with the nearest player.
Pursuit continues through the currently reachable part of the private instance. Closed doors, blocked paths, invalid
participants, wipe and ended runs still matter. A boss behind an encounter door cannot chase through the closed door.
Some encounter-room doors close on engagement; a pull from their outside can therefore become genuinely unreachable.

Visual fit, mechanic clearance and pursuit are separate. A spawn's small visual-fit circle is no longer a leash.
The module executes only short, linear, path-checked spline sections. Static/dynamic geometry, floor, body width and
height are checked for the section actually launched. A model may shrink for travel, with its stored visual maximum
updated at the same time. This does not change level, health, damage, threat or phases. Home return uses checked
sections too; the larger appearance is restored only at a verified safe home position.

Fear, confusion, knockback, charge, real casts that prevent movement and fixed cone/self-area warnings pause pursuit.
Their duration does not consume the no-path grace. Other pending mechanics do not stop the boss unnecessarily.
Cone/ground warnings keep their announced destination/facing/radius; an unsafe current location can cause a cast to
be skipped instead of creating an unavoidable full-corridor attack. Native encounter AI is not installed on generated
bosses. Retained environmental helpers keep their scoped native behavior.

A persistent, genuine path failure still produces a clean reset after the configured grace, default 10 seconds.
Reset cancels the phase timeline, pending casts, hazards and owned helpers and updates the encounter state.
The diagnostic preserves the last failure/reset reason while the actor returns home.

## One combat context

Formula version 3 uses the same captured context for Party/Raid 10/Raid 25, ordinary expeditions and legacy/Roguelike:

1. Actual participant levels and equipment, with humans and bots treated equally.
2. Target-level base statistics, independent of the borrowed appearance's original expansion/class.
3. Selected mode, difficulty and actor role.
4. Independent health and damage equipment factors.
5. Roguelike floor/affix progression applied once.
6. Typed direct, periodic, weapon-percent and environmental damage handling.

The native base-stat cache supplies Vanilla/TBC/Wrath columns, blended at expansion transitions. Default canonical
unit class 1 keeps a random appearance from introducing an arbitrary class baseline. Boss level offset defaults 0.
Solo uses its own health/damage curve and a gentler low-level damage curve. Non-solo bosses have a separate
smooth low-level role factor, reaching full strength at 80; it is not applied to solo twice. Raids retain the selected 10/25-person
budget even when an administrator explicitly lowers their admission roster requirement.

Default boss health/damage role multipliers are 24/8, replacing 8/1.5. Full 5-person reference level 80 class 1 therefore has
604800 boss health before equipment/difficulty/floor effects. These are configurable initial balance values, not a
claim of measured clear times or perfect class balance. New hit safety limits are applied at final damage rather than
before critical/armor calculation: defaults 20/30/40% target max-health per event for Normal/Heroic/Mythic. This is not
an actor-wide shared damage window and does not book the same periodic hit twice.

Environmental flat damage uses the level/gear/difficulty/floor context but has its own per-hit and short-window cap.
Percent-health damage is not blindly multiplied by equipment again. Environmental tier factors increase 1/1.35/1.75;
base caps default 3% per hit and 12% per 1000 ms before the bounded context adjustments. Pets/guardians are scoped through
their participating owner, with their own cap. Player-controlled hostile units are not mislabeled as environment.

Direct/periodic boss abilities inherit the actor's final damage budget exactly once. Native weapon percentages,
control amounts and percentage buffs keep their distinct semantics. Better equipment does not silently shorten every
warning or remove required reaction time. The existing random phase/mechanic plan remains reproducible by seed.

## Equipment assessment

The displayed raw equipped iLvl remains the core Dungeon Finder metric for compatibility. It excludes offhand and
ranged and is therefore not the combat-readiness metric. `GearReadiness=100` means reference equipment for that
member's own level, class, inferred role and weapon arrangement. It never means item level 100.

The cached reference catalog is built once on the world thread from already-loaded native data: spawned normal PvE
creature/object loot, bounded signed-reference traversal, quest starter/reward paths, gold vendors, and trainer or
obtainable-recipe crafting paths. Raid/PvP/heroic-only sources do not become prerequisite reference gear. Candidates
must match actual level/class/race/proficiency and equipment-slot restrictions. Missing/invalid reference data fails
explicitly instead of silently turning equipment scaling off. A config reload after world startup rebuilds both the source catalog and derived references, so zeroed drop rates
and reference amounts cannot leave stale eligible sources. Catalog loading owns IDs/value DTOs rather than retaining
Player/Item/Creature pointers.

The reference favors median useful uncommon equipment with a required level within the preceding ten levels.
Sparse early jewelry/relic slots fall back to a real older or rare source. Weapon layouts share a canonical denominator.
Thus 100 is a leveling-equipment baseline, not a fully enchanted heroic set; endgame blues can score substantially
above 100. Admission thresholds are configurable calibration values, not universal raw-iLvl equivalents.

The assessment considers useful native stats, armor and weapon DPS with class/role weights:

- Mainhand and offhand form a consistent package; 2H does not receive a missing-offhand penalty.
- Dual wield uses both weapons with native offhand damage treatment; shield tanks use shields, bear/DK do not acquire
  nonexistent block/parry requirements.
- Hunter ranged is a primary weapon; other ranged/relic slots have lower reference weight.
- Expected but empty slots score zero; slots not yet reasonably available at that level are not invented as mandatory.
- Heirloom stat/armor/DPS values use actual level-dependent DBC scaling. Missing DBC references fail assessment.
- Concrete random-property/suffix and active gem/meta/enchantment data count; broken gear does not grant useful power.
- Permanent enhancements have a bounded contribution to admission readiness. Combat observes their effective power.
  Temporary buffs/consumables/talents are not counted as equipped item level.
- Negative stat contributions reduce the effective budget. One extreme weapon cannot hide an otherwise empty outfit.

This is a deterministic equipment-budget proxy, not a simulation of every proc, set bonus, talent or player rotation.
The calibration weights and gate thresholds need actual full-loadout/playtesting across classes and levels.

Default gear combat mode is `EffectivePower`, with separate offensive/durability power and health/damage exponents.
`ItemLevel` is an explicit compatibility option with configurable level knots/step/growth and a common combat reference
across difficulties. `Off` disables equipment combat factors, not level/mode/difficulty. Admission gating is separate.
Never paste a readiness number into the raw-iLvl growth formula.

## Entry requirements

| Party difficulty | Default minimum level | Average readiness | Every-member readiness |
| --- | ---: | ---: | ---: |
| Normal |10|0|0|
| Heroic |15|110|95|
| Mythic |20|125|110|

These are configurable starting profiles. A level-10 Mythic can be configured explicitly; its mechanics/reference gear
must remain feasible for that level. Raid default minimum level remains 80, with independent 10/25 profiles. The global
`DungeonMaster.Admission.MinLevel` also applies. Default maximum level spread is 10 for Normal and 5 for Heroic/Mythic.

Each profile supports `GearGate=LevelRelative`, `ItemLevel` or `Off`. Relative mode combines readiness thresholds with
any explicitly configured raw-iLvl limits. Both team and individual requirements apply; an overgeared main cannot
qualify several severely undergeared bots by average alone. `Off` disables equipment entry checks, not level/roster.
Invalid profiles fail closed. Normal/Heroic/Mythic combat multipliers must increase; raw-iLvl combat references cannot
differ between tiers to cancel that progression.

The English NPC panel shows level, raw iLvl, readiness, missing requirements, bots, roster and reward ceiling. Locked
choices are explanatory text, not actionable menu items. Entry rechecks the real roster/equipment, so a stale panel
cannot bypass the checks. Exact random boss mechanics remain a surprise.

## Pull snapshots and equipment changes

The module captures per-member equipment high-water data and a per-actor pull snapshot. Death, disconnect, kick,
temporary exit or downgearing cannot reduce the active boss budget. Returning does not heal the boss. Rogue floors
preserve the parent run's equipment high-water state, separate from the new floor session.

The default `PreventCombatUpgrades=1` rejects an equipment change that exceeds the captured pull power. Hypothetical
slot replacement/swap is assessed before native inventory mutation. Permanent enchanting and gem socketing are vetoed
before reagents, gems, enchant IDs or stats are changed; temporary class weapon buffs retain native behavior. Complex
multi-slot changes which cannot be assessed atomically are deferred until combat ends. Temporarily exited participants
are covered while their original run still has an active pull. A permanently excluded member outside the private
instance is released from these guards; excluded members still physically inside remain covered.

Disabling this switch allows equipment-upgrade exploits against a frozen pull. Outside combat, stronger equipment is
captured before the next fight. A legitimate level-up receives a new reference epoch after the current pull; a floor
transition alone does not reset high-water. Character levels are never downgraded or permanently modified by this.

## Rewards and records

Adaptive rewards narrow the lower edge of the captured reward band for better prepared teams. They never raise the
selected mode/difficulty ceiling or exceed the recipient's required level/proficiency. Source role usefulness is an
additional filter, not permission to bypass class/level/source rules. Random-suffix gear is only potentially useful
until the suffix is rolled. If nothing fits, the existing gold fallback remains.

`AdaptiveLoot=0` restores the fixed profile band. Legacy/Roguelike no longer has a hidden 1–284 bypass: its captured
mode profile supplies the ceiling too. Higher gear or a later floor does not automatically unlock another mode's loot.
EoT/EoF remain configurable and level-80-only by default (Party Triumph; Raid Frost). Bot recipients, caps and durable,
idempotent reward claims remain explicit. Existing earned claims are not recalculated after a formula upgrade.

`.dm gear <onlineCharacter>` reports that character's raw iLvl, readiness, role and power without changing gear.
`.dm inspect <runId>` shows formula version/epoch, readiness, offensive/durability power, gear factors, final budgets,
acquisition/no-path settings and generated pursuit state. Run/actor journal descriptions include the initial context;
pull logs identify later regear budgets. Ranking keys include formula/power buckets so old/new budgets do not silently
share a category. No account/character/inventory migration is required for this source update.

## Validation and deployment

See [validation evidence](COMBAT_SCALING_VALIDATION.md) for named regression cases, actual run results and limits.

Policy regression cases cover acquisition/retention, path failure pause/reset, body fit, gate boundaries, slot/stat
assessment, high-water and budgets. Compilation also checks the actual runtime adapter APIs. These checks do not prove
full instance traversal, every class rotation or live balance. Client/manual combat checks remain necessary on a
validated local or later explicitly deployed server.

When promoting the image, merge existing module configuration deliberately. Old explicit AggroRadius=15,
BossHealthMult=8/BossDamageMult=1.5, Party minimum 20/30 and saved overrides take precedence over new compiled defaults.
Keep existing prices/NPC/maps/emblem preferences, but review these combat/gating values against the new template.
Legacy `LevelBand`, `PerPlayerHealth`, `PerPlayerDamage` and `SoloMultiplier` keys are retained for configuration
compatibility but do not change formula-version-3 combat. Use the new common scaling settings instead.
The Monster stack, addresses, databases and parked realms are not changed by building or pushing this source.
