PRAGMA foreign_keys = ON; -- should run this on every connection

CREATE TABLE IF NOT EXISTS student (
	id         INTEGER PRIMARY KEY,
	name       TEXT    NOT NULL
);

CREATE TABLE IF NOT EXISTS card (
	uid        BLOB    NOT NULL PRIMARY KEY,
	student    INTEGER NOT NULL REFERENCES student (id) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS course (
	code       TEXT    NOT NULL PRIMARY KEY,
	name       TEXT    NOT NULL
);

CREATE TABLE IF NOT EXISTS section (
	course     TEXT    NOT NULL REFERENCES course (code) ON DELETE CASCADE,
	id         INTEGER NOT NULL,
	PRIMARY KEY (course, id)
);

CREATE TABLE IF NOT EXISTS class_schedule (
	course     TEXT    NOT NULL,
	section    INTEGER NOT NULL,
	time_begin INTEGER NOT NULL,
	time_end   INTEGER NOT NULL,
	location   TEXT    NOT NULL,
	url        TEXT,
	PRIMARY KEY (course, section, time_begin),
	FOREIGN KEY (course, section) REFERENCES section (course, id) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS enrollment (
	student    INTEGER NOT NULL REFERENCES student (id) ON DELETE CASCADE,
	course     INTEGER NOT NULL,
	section    INTEGER NOT NULL,
	PRIMARY KEY (student, course),
	FOREIGN KEY (course, section) REFERENCES course (code, id) ON DELETE CASCADE
);
