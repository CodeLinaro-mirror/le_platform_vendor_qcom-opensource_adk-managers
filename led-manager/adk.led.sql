BEGIN TRANSACTION;
CREATE TABLE "config_table" (
            "key"           TEXT UNIQUE,
            "value"         TEXT,
            "value_default" TEXT,
            "meta_id"       INTEGER,
            "read_only"     INTEGER,
            "internal_only" INTEGER,
            FOREIGN KEY("meta_id") REFERENCES "meta_table"("id")
        );
INSERT INTO "config_table" VALUES('ui.led.count','1','1',1,0,0);
INSERT INTO "config_table" VALUES('ui.led.0.gpio','45','45',2,0,0);
INSERT INTO "config_table" VALUES('ui.led.0.active_high','1','1',3,0,0);
INSERT INTO "config_table" VALUES('ui.led.0.group','1','0',4,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.count','2','6',1,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.0.on_time','1000','100',5,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.1.on_time','200','100',5,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.2.on_time','0','100',5,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.3.on_time','1000','100',5,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.4.on_time','100','100',5,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.5.on_time','100','100',5,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.0.off_time','0','0',6,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.1.off_time','200','100',6,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.2.off_time','1000','100',6,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.3.off_time','0','100',6,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.4.off_time','100','100',6,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.5.off_time','100','100',6,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.0.delay_time','0','600',7,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.1.delay_time','0','600',7,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.2.delay_time','0','600',7,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.3.delay_time','0','600',7,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.4.delay_time','500','600',7,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.5.delay_time','500','600',7,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.0.repeat','0','2',8,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.1.repeat','0','2',8,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.2.repeat','0','2',8,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.3.repeat','0','2',8,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.4.repeat','2','2',8,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.5.repeat','6','2',8,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.0.on_rgb','#ff0000','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.0.off_rgb','#000000','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.1.on_rgb','#0000ff','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.1.off_rgb','#00ffff','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.2.on_rgb','#ffffff','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.2.off_rgb','#000000','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.3.on_rgb','#ffffff','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.3.off_rgb','#000000','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.4.on_rgb','#ffffff','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.4.off_rgb','#000000','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.5.on_rgb','#ffffff','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.5.off_rgb','#000000','0',9,0,0);

INSERT INTO "config_table" VALUES('ui.led.basic_pattern.0.group','0','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.1.group','0','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.2.group','0','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.3.group','0','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.4.group','0','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.5.group','0','0',9,0,0);

INSERT INTO "config_table" VALUES('ui.rgb_led.count','16','16',1,0,0);


INSERT INTO "config_table" VALUES('ui.rgb_led.0.filepath','/sys/class/leds/ledsec1','/sys/class/leds/ledsec',10,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.1.filepath','/sys/class/leds/ledsec2','/sys/class/leds/ledsec',10,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.2.filepath','/sys/class/leds/ledsec3','/sys/class/leds/ledsec',10,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.3.filepath','/sys/class/leds/ledsec4','/sys/class/leds/ledsec',10,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.4.filepath','/sys/class/leds/ledsec5','/sys/class/leds/ledsec',10,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.5.filepath','/sys/class/leds/ledsec6','/sys/class/leds/ledsec',10,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.6.filepath','/sys/class/leds/ledsec7','/sys/class/leds/ledsec',10,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.7.filepath','/sys/class/leds/ledsec8','/sys/class/leds/ledsec',10,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.8.filepath','/sys/class/leds/ledsec9','/sys/class/leds/ledsec',10,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.9.filepath','/sys/class/leds/ledsec10','/sys/class/leds/ledsec',10,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.10.filepath','/sys/class/leds/ledsec11','/sys/class/leds/ledsec',10,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.11.filepath','/sys/class/leds/ledsec12','/sys/class/leds/ledsec',10,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.12.filepath','/sys/class/leds/ledsec13','/sys/class/leds/ledsec',10,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.13.filepath','/sys/class/leds/ledsec14','/sys/class/leds/ledsec',10,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.14.filepath','/sys/class/leds/ledsec15','/sys/class/leds/ledsec',10,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.15.filepath','/sys/class/leds/ledsec16','/sys/class/leds/ledsec',10,0,0);


INSERT INTO "config_table" VALUES('ui.rgb_led.0.group','0','0',11,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.1.group','0','0',11,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.2.group','0','0',11,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.3.group','0','0',11,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.4.group','0','0',11,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.5.group','0','0',11,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.6.group','0','0',11,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.7.group','0','0',11,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.8.group','0','0',11,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.9.group','0','0',11,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.10.group','0','0',11,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.11.group','0','0',11,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.12.group','0','0',11,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.13.group','0','0',11,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.14.group','0','0',11,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.15.group','0','0',11,0,0);


INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.count','5','5',1,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.0.first_rgb','#0000ff','#f08020',12,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.1.first_rgb','#800080','#f08020',12,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.0.second_rgb','#00ffff','#20f020',13,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.1.second_rgb','#b000c0','#20f020',13,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.0.first_hold_time','200','500',14,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.1.first_hold_time','50','500',14,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.0.first_transition_time','50','500',15,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.1.first_transition_time','200','500',15,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.0.second_hold_time','200','500',16,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.1.second_hold_time','300','500',16,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.0.second_transition_time','50','500',17,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.1.second_transition_time','0','500',17,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.0.repeat','0','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.1.repeat','1','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.0.final_rgb','#000000','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.1.final_rgb','#000000','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.0.group','0','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.1.group','0','0',18,0,0);

INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.2.first_rgb','#fffa00','#f08020',12,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.2.second_rgb','#b0b010','#20f020',13,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.2.first_hold_time','50','500',14,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.2.first_transition_time','800','500',15,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.2.second_hold_time','50','500',16,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.2.second_transition_time','800','500',17,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.2.repeat','0','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.2.final_rgb','#000000','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.2.group','0','0',18,0,0);

INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.3.first_rgb','#00ff00','#f08020',12,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.3.second_rgb','#008000','#20f020',13,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.3.first_hold_time','50','500',14,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.3.first_transition_time','800','500',15,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.3.second_hold_time','50','500',16,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.3.second_transition_time','800','500',17,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.3.repeat','0','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.3.final_rgb','#ffffff','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.3.group','0','0',18,0,0);

INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.4.first_rgb','#b000c0','#f08020',12,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.4.second_rgb','#100018','#20f020',13,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.4.first_hold_time','50','100',14,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.4.first_transition_time','400','500',15,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.4.second_hold_time','50','100',16,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.4.second_transition_time','400','500',17,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.4.repeat','0','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.4.final_rgb','#b000c0','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.4.group','0','0',18,0,0);


INSERT INTO "config_table" VALUES('ui.led.trail_pattern.count','4','2',1,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.0.head_rgb','#00ffff','#ffff00',21,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.0.body_rgb','#008080','#0000ff',21,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.0.background_rgb','#0000ff','#000000',21,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.0.head_size','0.1','0.1',22,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.0.body_size','0.3','0.3',23,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.0.initial_angle','0','0',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.0.rps','-0.5','1',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.0.body_grows','1','1',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.0.repeat','0','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.0.final_rgb','#000000','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.0.group','0','0',25,0,0);

INSERT INTO "config_table" VALUES('ui.led.trail_pattern.1.head_rgb','#ba1000','#0000ff',21,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.1.body_rgb','#800700','#008080',21,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.1.background_rgb','#080100','#101010',21,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.1.head_size','0.1','0.1',22,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.1.body_size','0.3','0.3',23,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.1.initial_angle','0','0',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.1.rps','-0.5','1',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.1.body_grows','1','1',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.1.repeat','0','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.1.final_rgb','#000000','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.1.group','0','0',25,0,0);

INSERT INTO "config_table" VALUES('ui.led.trail_pattern.2.head_rgb','#0000ff','#0000ff',21,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.2.body_rgb','#000080','#008080',21,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.2.background_rgb','#000040','#101010',21,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.2.head_size','0.1','0.1',22,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.2.body_size','0.3','0.3',23,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.2.initial_angle','0','0',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.2.rps','-0.5','1',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.2.body_grows','1','1',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.2.repeat','2','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.2.final_rgb','#b000c0','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.2.group','0','0',25,0,0);

INSERT INTO "config_table" VALUES('ui.led.trail_pattern.3.head_rgb','#00ff00','#0000ff',21,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.3.body_rgb','#008000','#008080',21,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.3.background_rgb','#004000','#101010',21,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.3.head_size','0.1','0.1',22,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.3.body_size','0.3','0.3',23,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.3.initial_angle','0','0',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.3.rps','-0.5','1',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.3.body_grows','1','1',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.3.repeat','0','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.3.final_rgb','#00c0f0','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.3.group','0','0',25,0,0);

INSERT INTO "config_table" VALUES('ui.led.direction_pattern.count','1','1',1,0,0);
INSERT INTO "config_table" VALUES('ui.led.direction_pattern.0.head_rgb','#00ffff','#808080',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.direction_pattern.0.body_rgb','#000080','#f08020',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.direction_pattern.0.background_rgb','#000000','#00ff00',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.direction_pattern.0.head_size','0.06','0.1',27,0,0);
INSERT INTO "config_table" VALUES('ui.led.direction_pattern.0.body_size','0.5','0.3',28,0,0);
INSERT INTO "config_table" VALUES('ui.led.direction_pattern.0.rps','-1.0','1',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.direction_pattern.0.body_grows','0','1',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.direction_pattern.0.group','0','0',29,0,0);

INSERT INTO "config_table" VALUES('ui.led.percent_pattern.0.head_rgb','#f0f0f0','#0000ff',21,0,0);
INSERT INTO "config_table" VALUES('ui.led.percent_pattern.0.body_rgb','#040404','#008080',21,0,0);
INSERT INTO "config_table" VALUES('ui.led.percent_pattern.0.initial_angle','0','0',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.percent_pattern.0.timeout','5000','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.percent_pattern.0.direction','1','1',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.percent_pattern.0.final_rgb','#000000','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.percent_pattern.0.group','0','0',25,0,0);

INSERT INTO "config_table" VALUES('ui.led.reverse_direction_pattern.count','1','1',1,0,0);
INSERT INTO "config_table" VALUES('ui.led.reverse_direction_pattern.0.head_rgb','#00ffff','#808080',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.reverse_direction_pattern.0.body_rgb','#000080','#f08020',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.reverse_direction_pattern.0.background_rgb','#000000','#00ff00',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.reverse_direction_pattern.0.head_size','0.1','0.1',27,0,0);
INSERT INTO "config_table" VALUES('ui.led.reverse_direction_pattern.0.body_size','0.5','0.3',28,0,0);
INSERT INTO "config_table" VALUES('ui.led.reverse_direction_pattern.0.rps','1.0','1',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.reverse_direction_pattern.0.group','0','0',29,0,0);

INSERT INTO "config_table" VALUES('ui.led.wave_pattern.count','1','1',1,0,0);
INSERT INTO "config_table" VALUES('ui.led.wave_pattern.0.first_rgb','#000040','#808080',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.wave_pattern.0.second_rgb','#0080ff','#f08020',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.wave_pattern.0.final_rgb','#0000ff','#00ff00',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.wave_pattern.0.peak_spacing','0.2','0.1',27,0,0);
INSERT INTO "config_table" VALUES('ui.led.wave_pattern.0.rps','4.0','1',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.wave_pattern.0.initial_angle','0','1',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.wave_pattern.0.timeout','000','1',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.wave_pattern.0.group','0','0',29,0,0);

INSERT INTO "config_table" VALUES('ui.led.quad_pattern.count','1','1',1,0,0);
INSERT INTO "config_table" VALUES('ui.led.quad_pattern.0.first_rgb','#000000','#000080',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.quad_pattern.0.second_rgb','#0000ff','#0080ff',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.quad_pattern.0.background_rgb','#0080a0','#00ff00',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.quad_pattern.0.head_size','0.2','0.1',27,0,0);
INSERT INTO "config_table" VALUES('ui.led.quad_pattern.0.rps','0.8','1',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.quad_pattern.0.second_offset','30','1',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.quad_pattern.0.repeat','0','1',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.quad_pattern.0.group','0','0',29,0,0);


INSERT INTO "config_table" VALUES('ui.led.pattern.count','15','1',1,0,0);

INSERT INTO "config_table" VALUES('ui.led.pattern.0.type','trail','trail',30,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.0.index','0','0',31,0,0);

INSERT INTO "config_table" VALUES('ui.led.pattern.1.type','direction','direction',30,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.1.index','0','0',31,0,0);

INSERT INTO "config_table" VALUES('ui.led.pattern.2.type','pulse','pulse',30,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.2.index','0','0',31,0,0);

INSERT INTO "config_table" VALUES('ui.led.pattern.3.type','trail','trail',30,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.3.index','1','0',31,0,0);

INSERT INTO "config_table" VALUES('ui.led.pattern.4.type','pulse','pulse',30,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.4.index','1','0',31,0,0);

INSERT INTO "config_table" VALUES('ui.led.pattern.5.type','trail','trail',30,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.5.index','2','0',31,0,0);

INSERT INTO "config_table" VALUES('ui.led.pattern.6.type','pulse','pulse',30,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.6.index','2','0',31,0,0);

INSERT INTO "config_table" VALUES('ui.led.pattern.7.type','pulse','pulse',30,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.7.index','3','0',31,0,0);

INSERT INTO "config_table" VALUES('ui.led.pattern.8.type','trail','trail',30,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.8.index','3','0',31,0,0);

INSERT INTO "config_table" VALUES('ui.led.pattern.9.type','basic','basic',30,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.9.index','0','0',31,0,0);

INSERT INTO "config_table" VALUES('ui.led.pattern.10.type','pulse','pulse',30,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.10.index','4','0',31,0,0);

INSERT INTO "config_table" VALUES('ui.led.pattern.11.type','percent','percent',30,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.11.index','0','0',31,0,0);

INSERT INTO "config_table" VALUES('ui.led.pattern.12.type','reverse','reverse',30,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.12.index','0','0',31,0,0);

INSERT INTO "config_table" VALUES('ui.led.pattern.13.type','wave','wave',30,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.13.index','0','0',31,0,0);

INSERT INTO "config_table" VALUES('ui.led.pattern.14.type','quad','quad',30,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.14.index','0','0',31,0,0);

CREATE TABLE "database_meta_table" (
            "key"           TEXT,
            "value"         TEXT
        );
INSERT INTO "database_meta_table" VALUES('database_version','1.0');
CREATE TABLE "meta_table" (
            "id"            INTEGER,
            "description"   TEXT,
            "value_type"    TEXT,
            "value_constraints" TEXT,
            PRIMARY KEY("id")
        );
INSERT INTO "meta_table" VALUES(1,'Default constraints for UKNOWN types','UKNOWN',NULL);
INSERT INTO "meta_table" VALUES(2,'ui.led.gpio','enum','{"enum":{"0":1,"1":2,"2":3,"3":4,"4":5,"5":6,"6":7,"7":8,"8":9,"9":10,"10":11,"11":12,"12":13,"13":14,"14":15,"15":16,"16":17,"17":18,"18":19,"19":20,"20":21,"21":22,"22":23,"23":24,"24":25,"25":26,"26":27,"27":28,"28":29,"29":30,"30":31,"31":32,"32":33,"33":34,"34":35,"35":36,"36":37,"37":38,"38":39,"39":40,"40":41,"41":42,"42":43,"43":44,"44":45,"45":46,"46":47,"47":48,"48":49,"49":50,"50":51,"51":52,"52":53,"53":54,"54":55,"55":56,"56":57,"57":58,"58":59,"59":60,"60":61,"61":62,"62":63,"63":64,"64":65,"65":66,"66":67,"67":68,"68":69,"69":70,"70":71,"71":72,"72":73,"73":74,"74":75,"75":76,"76":77,"77":78,"78":79,"79":80,"80":81,"81":82,"82":83,"83":84,"84":85,"85":86,"86":87,"87":88,"88":89,"89":90,"90":91,"91":92,"92":93,"93":94,"94":95}}');
INSERT INTO "meta_table" VALUES(3,'ui.led.active_high','enum','{"enum":{"1":1,"0":2}}');
INSERT INTO "meta_table" VALUES(4,'ui.led.group','int',NULL);
INSERT INTO "meta_table" VALUES(5,'ui.led.basic_pattern.on_time','int','{"range":[{"min":0,"max":10000}]}');
INSERT INTO "meta_table" VALUES(6,'ui.led.basic_pattern.off_time','int','{"range":[{"min":0,"max":10000}]}');
INSERT INTO "meta_table" VALUES(7,'ui.led.basic_pattern.delay_time','int','{"range":[{"min":0,"max":10000}]}');
INSERT INTO "meta_table" VALUES(8,'ui.led.basic_pattern.repeat','int','{"range":[{"min":0,"max":10000}]}');
INSERT INTO "meta_table" VALUES(9,'ui.led.basic_pattern.group','int',NULL);
INSERT INTO "meta_table" VALUES(10,'ui.rgb_led.filepath','str',NULL);
INSERT INTO "meta_table" VALUES(11,'ui.rgb_led.group','int',NULL);
INSERT INTO "meta_table" VALUES(12,'The colour of the first phase','str',NULL);
INSERT INTO "meta_table" VALUES(13,'The colour of the second phase','str',NULL);
INSERT INTO "meta_table" VALUES(14,'ui.led.pulse_pattern.first_hold_time','int','{"range":[{"min":0,"max":10000}]}');
INSERT INTO "meta_table" VALUES(15,'ui.led.pulse_pattern.first_transition_time','int','{"range":[{"min":0,"max":10000}]}');
INSERT INTO "meta_table" VALUES(16,'ui.led.pulse_pattern.second_hold_time','int','{"range":[{"min":0,"max":10000}]}');
INSERT INTO "meta_table" VALUES(17,'ui.led.pulse_pattern.second_transition_time','int','{"range":[{"min":0,"max":10000}]}');
INSERT INTO "meta_table" VALUES(18,'ui.led.pulse_pattern.group','int',NULL);
INSERT INTO "meta_table" VALUES(21,'The colour of the remaining LEDs in the ring','str',NULL);
INSERT INTO "meta_table" VALUES(22,'ui.led.trail_pattern.head_size','float','{"range":[{"min":0.0,"max":1.0}]}');
INSERT INTO "meta_table" VALUES(23,'ui.led.trail_pattern.body_size','float','{"range":[{"min":0.0,"max":1.0}]}');
INSERT INTO "meta_table" VALUES(24,'ui.led.trail_pattern.initial_angle','int','{"range":[{"min":0,"max":359}]}');
INSERT INTO "meta_table" VALUES(25,'ui.led.trail_pattern.group','int',NULL);
INSERT INTO "meta_table" VALUES(27,'ui.led.direction_pattern.head_size','float','{"range":[{"min":0.0,"max":1.0}]}');
INSERT INTO "meta_table" VALUES(28,'ui.led.direction_pattern.body_size','float','{"range":[{"min":0.0,"max":1.0}]}');
INSERT INTO "meta_table" VALUES(29,'ui.led.direction_pattern.group','int',NULL);
INSERT INTO "meta_table" VALUES(30,'Type of LED pattern','enum','{"enum":{"basic":1,"pulse":2,"trail":3,"direction":4}}');
INSERT INTO "meta_table" VALUES(31,'ui.led.pattern.index','int','{"range":[{"min":0]}');
COMMIT;
