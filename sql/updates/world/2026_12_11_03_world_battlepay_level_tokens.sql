-- In-game level tokens, in the same Services group as the existing level 90 token.
CREATE TEMPORARY TABLE `battle_pay_level_tiers` (
    `level` TINYINT UNSIGNED NOT NULL,
    `itemId` INT UNSIGNED NOT NULL,
    `productId` INT UNSIGNED NOT NULL,
    `price` INT UNSIGNED NOT NULL
);

INSERT INTO `battle_pay_level_tiers` (`level`, `itemId`, `productId`, `price`) VALUES
(60, 110020, 387, 60),
(70, 110021, 388, 70),
(80, 110022, 389, 80),
(85, 110023, 390, 85);

-- Match the existing token's binding, use spell and shared cooldown.
INSERT INTO `item_template`
    (`entry`, `subclass`, `name`, `displayid`, `Quality`, `Flags`, `ItemLevel`, `delay`,
     `spellid_1`, `spellcharges_1`, `spellcooldown_1`, `spellcategory_1`, `spellcategorycooldown_1`,
     `spellcharges_2`, `spellcharges_3`, `spellcharges_4`, `spellcharges_5`, `bonding`, `description`, `Material`)
SELECT `itemId`, 1, CONCAT('Level up to ', `level`), 99832, 4, 64, 1, 0,
       12883, -1, 0, 4, 60000, 0, 0, 0, 0, 1,
       CONCAT('Raises your character to level ', `level`, '. Requires a character below that level.'), 4
FROM `battle_pay_level_tiers`;

INSERT INTO `item_script_names` (`Id`, `ScriptName`)
SELECT `itemId`, CONCAT('battle_pay_service_level_', `level`) FROM `battle_pay_level_tiers`;

INSERT INTO `item_template_locale` (`ID`, `locale`, `Name`, `Description`)
SELECT `itemId`, 'zhCN', CONCAT('直升', `level`, '级'), CONCAT('使用后，当前角色立即升至', `level`, '级。仅限低于该等级的角色使用。')
FROM `battle_pay_level_tiers`;

INSERT INTO `battle_pay_product`
    (`id`, `title`, `description`, `icon`, `price`, `discount`, `displayId`, `type`, `choiceType`, `flags`, `flagsInfo`)
SELECT t.`productId`, CONCAT('Shop: ', i.`name`), i.`description`, 614740, t.`price`, 0, 0, 0, 1, 47, 0
FROM `battle_pay_level_tiers` t JOIN `item_template` i ON i.`entry` = t.`itemId`;

INSERT INTO `battle_pay_product_items` (`id`, `itemId`, `count`, `productId`)
SELECT `productId`, `itemId`, 1, `productId` FROM `battle_pay_level_tiers`;

INSERT INTO `battle_pay_entry`
    (`id`, `productId`, `groupId`, `idx`, `title`, `description`, `icon`, `displayId`, `banner`, `flags`)
SELECT t.`productId`, t.`productId`, 11, 0, CONCAT('|cffffd700', i.`name`), i.`description`, 614740, 0, 2, 0
FROM `battle_pay_level_tiers` t JOIN `item_template` i ON i.`entry` = t.`itemId`;

INSERT INTO `locales_battle_pay_product` (`id`, `title_loc4`, `description_loc4`)
SELECT t.`productId`, l.`Name`, l.`Description`
FROM `battle_pay_level_tiers` t JOIN `item_template_locale` l ON l.`ID` = t.`itemId` AND l.`locale` = 'zhCN';

INSERT INTO `locales_battle_pay_entry` (`id`, `title_loc4`, `description_loc4`)
SELECT t.`productId`, CONCAT('|cffffd700', l.`Name`), l.`Description`
FROM `battle_pay_level_tiers` t JOIN `item_template_locale` l ON l.`ID` = t.`itemId` AND l.`locale` = 'zhCN';

DROP TEMPORARY TABLE `battle_pay_level_tiers`;
