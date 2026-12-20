-- wow-tofuworld-racial-trait-swap: stores the race whose base attributes each character trained in.
-- Schema: acore_characters. Applied by the worldserver's updater as module SQL (state MODULE).
-- One row per character that took another race's base attributes (player_race_stats modifiers); no row means the character's own race. The module deletes the row when the character is deleted or swaps back.
-- Re-runnable: CREATE TABLE IF NOT EXISTS.
-- Check: SHOW TABLES LIKE 'tofu_stat_swap';  -- 1 row

CREATE TABLE IF NOT EXISTS `tofu_stat_swap` (
  `guid` INT UNSIGNED NOT NULL COMMENT 'characters.guid',
  `race` TINYINT UNSIGNED NOT NULL COMMENT 'Race whose base attributes the character uses',
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Tofu base attribute swap choices';
