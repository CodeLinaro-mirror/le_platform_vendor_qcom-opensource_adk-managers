INSERT INTO "config_table" VALUES('rules_manager.rules.count','24','10',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.0.namespace','Voiceui','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.0.name','VoiceUI_Status_IDLE','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.0.input_key','key','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.0.input_payload','Null','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.0.output_namespace','led','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.0.output_name','start_pattern','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.0.output_payload','pattern=2','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.1.namespace','connectivity','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.1.name','wifi.enabled','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.1.input_key','status','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.1.input_payload','success','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.1.output_namespace','led','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.1.output_name','start_pattern','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.1.output_payload','pattern=0','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.2.namespace','connectivity','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.2.name','wifi.connected','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.2.input_key','status','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.2.input_payload','success','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.2.output_namespace','led','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.2.output_name','start_pattern','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.2.output_payload','pattern=2','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.3.namespace','Button','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.3.name','pressed','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.3.input_key','button','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.3.input_payload','VOLUP','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.3.output_namespace','audio','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.3.output_name','volume_up','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.3.output_payload','','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.4.namespace','Button','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.4.name','long_pressed','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.4.input_key','button','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.4.input_payload','CAMFOCUS','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.4.output_namespace','audio','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.4.output_name','track_prev','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.4.output_payload','','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.5.namespace','Button','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.5.name','long_pressed','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.5.input_key','button','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.5.input_payload','VOLUP','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.5.output_namespace','audio','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.5.output_name','track_next','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.5.output_payload','','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.6.namespace','Button','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.6.name','pressed','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.6.input_key','button','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.6.input_payload','Combo 6','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.6.output_namespace','audio','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.6.output_name','track_playpause','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.6.output_payload','','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.7.namespace','Button','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.7.name','very_long_pressed','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.7.input_key','button','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.7.input_payload','Combo 6','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.7.output_namespace','connectivity','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.7.output_name','bt.enable','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.7.output_payload','','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.8.namespace','connectivity','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.8.name','bt.enabled','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.8.input_key','status','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.8.input_payload','success','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.8.output_namespace','display','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.8.output_name','status','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.8.output_payload','domain=bluetooth,message=connected','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.9.namespace','connectivity','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.9.name','bt.enabled','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.9.input_key','status','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.9.input_payload','success','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.9.output_namespace','display','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.9.output_name','notification','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.9.output_payload','domain=bluetooth,message=Bluetooth Enabled,display_time=5000,priority=4','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.10.namespace','connectivity','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.10.name','bt.disable','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.10.input_key','status','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.10.input_payload','success','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.10.output_namespace','display','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.10.output_name','status','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.10.output_payload','domain=bluetooth,message=disabled','',1,0,0);


INSERT INTO "config_table" VALUES('rules_manager.rules.11.namespace','connectivity','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.11.name','bt.disable','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.11.input_key','status','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.11.input_payload','success','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.11.output_namespace','display','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.11.output_name','notification','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.11.output_payload','domain=bluetooth,message=Bluetooth Disabled,display_time=5000,priority=4','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.12.namespace','Button','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.12.name','pressed','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.12.input_key','button','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.12.input_payload','CAMFOCUS','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.12.output_namespace','audio','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.12.output_name','volume_down','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.12.output_payload','','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.13.namespace','Button','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.13.name','very_long_pressed','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.13.input_key','button','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.13.input_payload','CAMFOCUS','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.13.output_namespace','audio','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.13.output_name','mute_toggle','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.13.output_payload','','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.14.namespace','Button','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.14.name','very_long_pressed','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.14.input_key','button','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.14.input_payload','VOLUP','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.14.output_namespace','connectivity','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.14.output_name','wifi.onboard','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.14.output_payload','','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.15.namespace','Button','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.15.name','long_pressed','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.15.input_key','button','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.15.input_payload','Combo 6','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.15.output_namespace','Voiceui','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.15.output_name','VoiceUI_TAP_AVS','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.15.output_payload','','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.16.namespace','Voiceui','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.16.name','event','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.16.input_key','message','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.16.input_payload','kitchen lights on','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.16.output_namespace','display','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.16.output_name','notification','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.16.output_payload','domain=voiceui,message=Kitchen Lights On,display_time=7000,priority=4','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.17.namespace','Voiceui','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.17.name','event','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.17.input_key','message','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.17.input_payload','kitchen lights off','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.17.output_namespace','display','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.17.output_name','notification','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.17.output_payload','domain=voiceui,message=Kitchen Lights Off,display_time=7000,priority=4','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.18.namespace','Voiceui','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.18.name','event','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.18.input_key','message','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.18.input_payload','all lights on','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.18.output_namespace','display','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.18.output_name','notification','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.18.output_payload','domain=voiceui,message=All Lights On,display_time=7000,priority=4','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.19.namespace','Voiceui','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.19.name','event','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.19.input_key','message','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.19.input_payload','all lights off','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.19.output_namespace','display','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.19.output_name','notification','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.19.output_payload','domain=voiceui,message=All Lights OFF,display_time=7000,priority=4','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.20.namespace','allplay','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.20.name','play_state_changed','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.20.input_key','state','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.20.input_payload','playing','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.20.output_namespace','display','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.20.output_name','playback','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.20.output_payload','play=true','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.21.namespace','allplay','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.21.name','play_state_changed','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.21.input_key','state','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.21.input_payload','paused','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.21.output_namespace','display','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.21.output_name','playback','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.21.output_payload','play=false','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.22.namespace','Voiceui','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.22.name','VoiceUI_Status_LISTENING','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.22.input_key','key','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.22.input_payload','Null','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.22.output_namespace','led','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.22.output_name','start_pattern','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.22.output_payload','pattern=1','',1,0,0);

INSERT INTO "config_table" VALUES('rules_manager.rules.23.namespace','Voiceui','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.23.name','VoiceUI_Status_SPEAKING','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.23.input_key','key','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.23.input_payload','Null','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.23.output_namespace','led','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.23.output_name','start_pattern','',1,0,0);
INSERT INTO "config_table" VALUES('rules_manager.rules.23.output_payload','pattern=0','',1,0,0);

