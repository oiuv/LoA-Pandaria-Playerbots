-- The reading option is available after the device enables its gossip flag.
UPDATE gossip_menu_option
SET OptionNpcflag = 1
WHERE MenuID = 8510 AND OptionID = 0 AND OptionType = 1 AND OptionNpcflag = 0;
