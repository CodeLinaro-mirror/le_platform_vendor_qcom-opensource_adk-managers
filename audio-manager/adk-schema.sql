/*
 * Copyright (c) 2018, The Linux Foundation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *     * Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above
 *       copyright notice, this list of conditions and the following
 *       disclaimer in the documentation and/or other materials provided
 *       with the distribution.
 *     * Neither the name of The Linux Foundation nor the names of its
 *       contributors may be used to endorse or promote products derived
 *       from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 * BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 * OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
 * IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

pragma foreign_keys = ON;

DROP TABLE IF EXISTS `config_table`;
CREATE TABLE IF NOT EXISTS `config_table` (
	`key`	TEXT UNIQUE,
	`value`	TEXT,
	`value_default`	TEXT,
	`meta_id`	INTEGER,
	`read_only`	INTEGER,
	`internal_only`	INTEGER,
	FOREIGN KEY(`meta_id`) REFERENCES `meta_table`(`id`)
);

DROP TABLE IF EXISTS `meta_table`;
CREATE TABLE IF NOT EXISTS `meta_table` (
	`id`	INTEGER,
	`description`	TEXT,
	`value_type`	TEXT,
	`value_constraints`	TEXT,
	PRIMARY KEY(`id`)
);

DROP TABLE IF EXISTS `database_meta_table`;
CREATE TABLE IF NOT EXISTS `database_meta_table` (
	`key`	TEXT,
	`value`	TEXT
);

INSERT INTO meta_table(value_type,value_constraints,description) VALUES ("UKNOWN",NULL,"Default constraints for UKNOWN types");
INSERT INTO `database_meta_table` VALUES ('database_version','1.0');

INSERT INTO meta_table(value_type, value_constraints, description) VALUES ("double",'{"range":[{"min":0.0,"max":1.0}]}',"Volume");
INSERT INTO config_table VALUES ("audio.manager.volume", 0.5, 0.5, 2, 0, 0);

INSERT INTO meta_table(value_type, value_constraints, description) VALUES ("bool", NULL, "Mute");
INSERT INTO config_table VALUES ("audio.manager.mute", 0, 0, 3, 0, 0);

INSERT INTO meta_table(value_type,value_constraints,description) VALUES ("str",NULL,"Default location for prompt");
INSERT INTO config_table VALUES ("audio.manager.prompt_location", "/usr/share/sounds/vipertooth/", "/usr/share/sounds/vipertooth/", 4, 0, 0);

INSERT INTO meta_table(value_type,value_constraints,description) VALUES ("int", NULL, "Number of file formats supported");
INSERT INTO config_table VALUES ("audio.manager.file.format.count",3,3,5,0,0);

INSERT INTO meta_table(value_type,value_constraints,description) VALUES ("str",'{"list":["wav","ogg","mp3"]}',"Supported file formats");
INSERT INTO config_table VALUES ("audio.manager.file.format.0.extn","wav","wav",6,0,0);
INSERT INTO config_table VALUES ("audio.manager.file.format.1.extn","ogg","ogg",6,0,0);
INSERT INTO config_table VALUES ("audio.manager.file.format.2.extn","mp3","mp3",6,0,0);

INSERT INTO meta_table(value_type, value_constraints, description) VALUES ("int",'{"range":[{"min":0,"max":120}]}',"MicMute GPIO");
INSERT INTO config_table VALUES ("audio.manager.mic_mute_gpio", 79, 79, 7, 0, 0);

INSERT INTO meta_table(value_type, value_constraints, description) VALUES ("bool", NULL, "MicMute");
INSERT INTO config_table VALUES ("audio.manager.mic_mute", 0, 0, 8, 0, 0);
