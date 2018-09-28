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



INSERT INTO `meta_table` VALUES (1,'Default constraints for UKNOWN types','UKNOWN',NULL);

INSERT INTO `database_meta_table` VALUES ('database_version','1.0');
