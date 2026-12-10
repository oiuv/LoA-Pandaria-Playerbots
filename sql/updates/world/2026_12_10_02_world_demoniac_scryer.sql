-- The Demoniac Scryer (10838): the defense script enables gossip when attunement finishes.
UPDATE `creature_template`
SET `AIName` = '', `ScriptName` = 'npc_demoniac_scryer', `npcflag` = `npcflag` & ~1
WHERE `entry` = 22258;

DELETE FROM `smart_scripts` WHERE `entryorguid` = 22258 AND `source_type` = 0;

-- Channel into the buttress's own summoner, including when several players defend devices nearby.
UPDATE `smart_scripts`
SET `event_type` = 54, `link` = 0, `target_type` = 7,
    `comment` = 'Magic Sucker Device Buttress - On summoned - Channel into summoning device'
WHERE `entryorguid` = 22267 AND `source_type` = 0 AND `id` = 0 AND `action_type` = 11 AND `action_param1` = 38721;
DELETE FROM `smart_scripts`
WHERE `entryorguid` = 22267 AND `source_type` = 0 AND `id` = 1 AND `event_type` = 61 AND `action_param1` = 38672;

-- This snapshot duplicates one complete ritual (one device, fourteen wardlings, a warden and four buttresses).
-- Leave unrelated spawns, including any elsewhere with the same entries, alone.
DELETE c, a FROM `creature` c
LEFT JOIN `creature_addon` a ON a.`guid` = c.`guid`
WHERE c.`guid` BETWEEN 318428 AND 318448 AND c.`map` = 530 AND c.`areaId` = 3955
  AND c.`id` IN (22258, 22259, 22260, 22267, 22273);

-- The event now owns the timer. Keep the device's appearance aura and any unrelated auras.
UPDATE `creature_template_addon`
SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 38672 ', ' '))
WHERE `entry` = 22258 AND FIND_IN_SET('38672', REPLACE(`auras`, ' ', ','));
