-- Fix only Dungeon Master's generated, already-telegraphed destinations.
-- The SpellScript checks its caster AI and leaves every native boss unchanged.
DELETE FROM `spell_script_names` WHERE `spell_id` = 47773 AND `ScriptName` = 'spell_dm_fixed_destination';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
VALUES (47773, 'spell_dm_fixed_destination');
DELETE FROM `spell_script_names` WHERE `spell_id` = 71001 AND `ScriptName` = 'spell_dm_fixed_destination';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
VALUES (71001, 'spell_dm_fixed_destination');

-- Suppress late missiles from an invalidated DM phase/reset. Native casters opt out.
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_dm_cast_lifecycle' AND `spell_id` IN (47773, 56908, 28794, 61924, 28478, 47772, 62597, 49034, 68982, 57942, 71001, 16856, 15578, 72149, 53509, 15284, 8599);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT `roots`.`id`, 'spell_dm_cast_lifecycle'
FROM (
    SELECT 47773 AS `id` UNION ALL SELECT 56908 UNION ALL SELECT 28794
    UNION ALL SELECT 61924 UNION ALL SELECT 28478 UNION ALL SELECT 47772
    UNION ALL SELECT 62597 UNION ALL SELECT 49034 UNION ALL SELECT 68982
    UNION ALL SELECT 57942 UNION ALL SELECT 71001 UNION ALL SELECT 16856
    UNION ALL SELECT 15578 UNION ALL SELECT 72149 UNION ALL SELECT 53509
    UNION ALL SELECT 15284 UNION ALL SELECT 8599
) AS `roots`
WHERE NOT EXISTS (
    SELECT 1 FROM `spell_script_names`
    WHERE `spell_id` = `roots`.`id` AND `ScriptName` = 'spell_dm_cast_lifecycle'
);
