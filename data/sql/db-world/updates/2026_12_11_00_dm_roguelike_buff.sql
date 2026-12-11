-- Module-owned all-stats progression aura. Native Greater Blessing of Kings (25898) is unchanged.
-- Server-only spell60000 was unused in the WotLK DBC and fixture world data.
-- Effect metadata follows25898's all-stats effect, without its reagent, class, party or GCD requirements.
DELETE FROM `spell_dbc` WHERE `ID` = 60000;
INSERT INTO `spell_dbc` (`ID`, `Attributes`, `CastingTimeIndex`, `DurationIndex`, `RangeIndex`, `CumulativeAura`, `EquippedItemClass`, `Effect_1`, `EffectDieSides_1`, `EffectBasePoints_1`, `ImplicitTargetA_1`, `EffectAura_1`, `EffectMiscValue_1`, `SpellVisualID_1`, `SpellIconID`, `Name_Lang_enUS`, `EffectChainAmplitude_1`, `SchoolMask`) VALUES
(60000, 327680, 1, 21, 1, 255, -1, 6, 1, 9, 1, 137, -1, 9187, 1800, 'Dungeon Master: Expedition Resolve', 1, 2);
DELETE FROM `spell_script_names` WHERE `spell_id` = 60000 AND `ScriptName` = 'spell_dm_roguelike_resolve';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(60000, 'spell_dm_roguelike_resolve');
