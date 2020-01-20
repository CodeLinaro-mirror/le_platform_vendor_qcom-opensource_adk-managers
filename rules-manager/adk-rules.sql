INSERT INTO "config_table" VALUES('rules_manager.rules.count','2','10',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.0.name','ButtonPressed','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.0.input_json_match','{"button":"CAMFOCUS"}','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.0.output_payload_proto','led_start_pattern {pattern:3}','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.1.name','ButtonPressed','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.1.input_json_match','{"button":"VOLUP"}','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.1.output_payload_proto','led_start_pattern {pattern:6}','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.direction_rules.count','2','10',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.direction_rules.0.name','VoiceuiStatusDirectionOfArrival','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.direction_rules.0.output_payload_proto','led_indicate_direction_pattern {pattern:5 direction:0}','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.direction_rules.1.name','VoiceuiStatusSpeechDone','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.direction_rules.1.output_payload_proto','led_indicate_direction_pattern {pattern:4 direction:0}','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.volume_rules.count','1','10',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.volume_rules.0.name','AudioVolumeUpdated','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.volume_rules.0.output_payload_proto','led_indicate_percent_pattern {pattern:6 percent:0}','',1,0,0);




