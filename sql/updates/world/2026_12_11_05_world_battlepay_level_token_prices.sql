-- Set the in-game level 85 and 90 tokens to their final prices in shop points.
UPDATE `battle_pay_product` AS p
JOIN `battle_pay_product_items` AS i ON i.`productId` = p.`id`
SET p.`price` = CASE p.`id` WHEN 390 THEN 90 WHEN 375 THEN 100 END,
    p.`discount` = 0
WHERE (p.`id` = 390 AND i.`itemId` = 110023)
   OR (p.`id` = 375 AND i.`itemId` = 110015);
