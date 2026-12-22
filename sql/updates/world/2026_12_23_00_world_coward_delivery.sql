-- Coward Delivery (11711): align existing installs with AC's officer and prisoner.
UPDATE smart_scripts SET target_type = 21, target_param1 = 40
WHERE entryorguid = 25759 AND source_type = 0 AND id = 1 AND action_type = 1 AND target_type = 23;
UPDATE smart_scripts SET target_type = 18, target_param1 = 40,
    comment = 'Valiance Keep Officer - Credit nearby players'
WHERE entryorguid = 25759 AND source_type = 0 AND id = 2 AND action_type = 15 AND action_param1 = 11711 AND target_type = 23;
DELETE FROM smart_scripts WHERE entryorguid = 25761 AND source_type = 0 AND id = 0
  AND event_type = 54 AND action_type = 11 AND action_param1 = 45957;

-- 45957 is an owner-only area aura. Static prisoners have no owner.
INSERT INTO creature_template_addon (entry, auras) VALUES (25761, '45957')
ON DUPLICATE KEY UPDATE auras = IF(COALESCE(auras, '') REGEXP '(^| )45957( |$)', auras,
    TRIM(CONCAT_WS(' ', auras, '45957')));
