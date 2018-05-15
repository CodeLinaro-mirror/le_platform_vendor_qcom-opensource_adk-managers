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
INSERT INTO "config_table" VALUES('ui.led.0.group','0','0',4,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.count','6','6',1,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.0.on_time','1000','100',5,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.1.on_time','50','100',5,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.2.on_time','0','100',5,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.3.on_time','1000','100',5,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.4.on_time','100','100',5,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.5.on_time','100','100',5,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.0.off_time','1000','100',6,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.1.off_time','50','100',6,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.2.off_time','1000','100',6,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.3.off_time','0','100',6,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.4.off_time','100','100',6,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.5.off_time','100','100',6,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.0.delay_time','0','600',7,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.1.delay_time','250','600',7,0,0);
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
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.0.group','0','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.1.group','0','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.2.group','0','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.3.group','0','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.4.group','0','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.led.basic_pattern.5.group','0','0',9,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.count','1','1',1,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.0.filepath','/sys/class/leds/ring_r','/sys/class/leds/ring_r',10,0,0);
INSERT INTO "config_table" VALUES('ui.rgb_led.0.group','0','0',11,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.count','2','2',1,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.0.first_rgb','#f08020','#f08020',12,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.1.first_rgb','#f00004','#f08020',12,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.0.second_rgb','#20f020','#20f020',13,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.1.second_rgb','#f0a5a6','#20f020',13,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.0.first_hold_time','500','500',14,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.1.first_hold_time','0','500',14,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.0.first_transition_time','500','500',15,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.1.first_transition_time','500','500',15,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.0.second_hold_time','500','500',16,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.1.second_hold_time','0','500',16,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.0.second_transition_time','500','500',17,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.1.second_transition_time','500','500',17,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.0.group','0','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.pulse_pattern.1.group','0','0',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.count','1','1',1,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.0.background_rgb','#401008','#401008',21,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.0.head_size','0.1','0.1',22,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.0.body_size','0.3','0.3',23,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.0.initial_angle','0','0',24,0,0);
INSERT INTO "config_table" VALUES('ui.led.trail_pattern.0.group','0','0',25,0,0);
INSERT INTO "config_table" VALUES('ui.led.direction_pattern.count','1','1',1,0,0);
INSERT INTO "config_table" VALUES('ui.led.direction_pattern.0.head_rgb','#f08020','#f08020',18,0,0);
INSERT INTO "config_table" VALUES('ui.led.direction_pattern.0.head_size','0.1','0.1',27,0,0);
INSERT INTO "config_table" VALUES('ui.led.direction_pattern.0.body_size','0.32','0.3',28,0,0);
INSERT INTO "config_table" VALUES('ui.led.direction_pattern.0.group','0','0',29,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.count','6','6',1,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.0.type','basic','basic',30,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.1.type','basic','basic',30,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.2.type','basic','basic',30,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.3.type','basic','basic',30,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.4.type','basic','basic',30,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.5.type','basic','basic',30,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.0.index','0','0',31,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.1.index','1','0',31,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.2.index','2','0',31,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.3.index','3','0',31,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.4.index','4','0',31,0,0);
INSERT INTO "config_table" VALUES('ui.led.pattern.5.index','5','0',31,0,0);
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
