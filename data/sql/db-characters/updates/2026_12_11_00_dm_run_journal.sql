-- Additive Dungeon Master run journal and durable, idempotent personal rewards.
-- Existing player statistics, leaderboards and city NPC spawns are retained.
CREATE TABLE IF NOT EXISTS `dm_runs` (
  `run_id` BIGINT UNSIGNED NOT NULL,
  `parent_run_id` BIGINT UNSIGNED NOT NULL DEFAULT 0,
  `floor_epoch` INT UNSIGNED NOT NULL DEFAULT 0,
  `schema_version` INT UNSIGNED NOT NULL DEFAULT 2,
  `generator_version` INT UNSIGNED NOT NULL DEFAULT 2,
  `map_id` INT UNSIGNED NOT NULL,
  `instance_id` INT UNSIGNED NOT NULL,
  `layout_id` INT UNSIGNED NOT NULL DEFAULT 0,
  `mode` TINYINT UNSIGNED NOT NULL,
  `tier` TINYINT UNSIGNED NOT NULL,
  `effective_level` TINYINT UNSIGNED NOT NULL,
  `seed` BIGINT UNSIGNED NOT NULL,
  `started_at` BIGINT UNSIGNED NOT NULL,
  `ended_at` BIGINT UNSIGNED NOT NULL DEFAULT 0,
  `state` VARCHAR(24) NOT NULL DEFAULT 'active',
  `blueprint` MEDIUMTEXT NOT NULL,
  PRIMARY KEY (`run_id`),
  KEY `state` (`state`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
CREATE TABLE IF NOT EXISTS `dm_run_participants` (
  `run_id` BIGINT UNSIGNED NOT NULL,
  `guid` INT UNSIGNED NOT NULL,
  `start_level` TINYINT UNSIGNED NOT NULL,
  `start_ilvl` FLOAT NOT NULL,
  `is_bot` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (`run_id`, `guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
CREATE TABLE IF NOT EXISTS `dm_run_encounters` (
  `run_id` BIGINT UNSIGNED NOT NULL,
  `encounter_id` INT UNSIGNED NOT NULL,
  `actor_id` INT UNSIGNED NOT NULL,
  `entry` INT UNSIGNED NOT NULL,
  `defeated_at` BIGINT UNSIGNED NOT NULL,
  PRIMARY KEY (`run_id`, `encounter_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
CREATE TABLE IF NOT EXISTS `dm_reward_claims` (
  `run_id` BIGINT UNSIGNED NOT NULL,
  `event_id` INT UNSIGNED NOT NULL,
  `guid` INT UNSIGNED NOT NULL,
  `kind` TINYINT UNSIGNED NOT NULL,
  `item` INT UNSIGNED NOT NULL DEFAULT 0,
  `amount` INT UNSIGNED NOT NULL DEFAULT 0,
  `gold` INT UNSIGNED NOT NULL DEFAULT 0,
  `earned_at` BIGINT UNSIGNED NOT NULL,
  `earned_day_utc` INT UNSIGNED NOT NULL,
  `delivered_at` BIGINT UNSIGNED NOT NULL DEFAULT 0,
  `state` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `retry_after` BIGINT UNSIGNED NOT NULL DEFAULT 0,
  `attempts` INT UNSIGNED NOT NULL DEFAULT 0,
  `last_error` VARCHAR(128) NOT NULL DEFAULT '',
  PRIMARY KEY (`run_id`, `event_id`, `guid`, `kind`),
  KEY `pending` (`state`, `earned_at`),
  KEY `daily_emblems` (`guid`, `item`, `kind`, `earned_day_utc`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `dm_run_results` (
  `run_id` BIGINT UNSIGNED NOT NULL,
  `profile_key` TEXT NOT NULL,
  `layout_id` INT UNSIGNED NOT NULL,
  `clear_seconds` INT UNSIGNED NOT NULL,
  `mob_kills` INT UNSIGNED NOT NULL,
  `boss_kills` INT UNSIGNED NOT NULL,
  `deaths` INT UNSIGNED NOT NULL,
  PRIMARY KEY (`run_id`),
  KEY `profile_ranking` (`profile_key`(191), `clear_seconds`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
CREATE TABLE IF NOT EXISTS `dm_run_actor_plans` (
  `run_id` BIGINT UNSIGNED NOT NULL,
  `actor_id` INT UNSIGNED NOT NULL,
  `encounter_id` INT UNSIGNED NOT NULL,
  `entry` INT UNSIGNED NOT NULL,
  `level` TINYINT UNSIGNED NOT NULL,
  `max_health` INT UNSIGNED NOT NULL,
  `plan` MEDIUMTEXT NOT NULL,
  PRIMARY KEY (`run_id`, `actor_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `dm_cooldowns` (
  `guid` INT UNSIGNED NOT NULL,
  `expires_at` BIGINT UNSIGNED NOT NULL,
  PRIMARY KEY (`guid`),
  KEY `expiry` (`expires_at`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Budget row locks serialize concurrent emblem earn keys atomically.
CREATE TABLE IF NOT EXISTS `dm_reward_budgets` (
  `guid` INT UNSIGNED NOT NULL,
  `item` INT UNSIGNED NOT NULL,
  `earned_day_utc` INT UNSIGNED NOT NULL,
  `amount` BIGINT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (`guid`, `item`, `earned_day_utc`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
