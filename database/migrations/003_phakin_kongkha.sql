INSERT INTO student
       (id, name)
VALUES (2411311141, 'Phakin');

INSERT INTO card
       (uid, student)
VALUES (X'00000000', 2411311141);

INSERT INTO enrollment
       (student, course, section)
VALUES (2411311141, 'ENG495', 1),
       (2411311141, 'CPE302', 1),
       (2411311141, 'CPE415', 1),
       (2411311141, 'CPE414', 1),
       (2411311141, 'CPE491', 1),
       (2411311141, 'CHN101', 1),
       (2411311141, 'CPE307', 1),
       (2411311141, 'CPE424', 1);
