INSERT INTO course
       (code, name)
VALUES ('CHN101', 'Survival Chinese 1'                           ),
       ('CPE302', 'Digital Signal Processing'                    ),
       ('CPE307', 'Software Engineering'                         ),
       ('CPE414', 'Real Time Embedded Systems'                   ),
       ('CPE415', 'Web Programming and Development'              ),
       ('CPE424', 'Advanced Computer Networks and Communications'),
       ('CPE491', 'Pre-Cooperative Education'                    ),
       ('ENG495', 'Introduction to Entrepreneurship'             );

INSERT INTO section
       (course, id)
VALUES ('CHN101', 1),
       ('CPE302', 1),
       ('CPE307', 1),
       ('CPE414', 1),
       ('CPE415', 1),
       ('CPE424', 1),
       ('CPE491', 1),
       ('ENG495', 1);

-- 0 is 00:00 TUESDAY
INSERT INTO class_schedule
       (time_begin, time_end, course, section, location, url)
VALUES (376200, 387000, 'ENG495', 1, 'D601', 'https://classroom.google.com/c/ODkwOTYzODIyMDIz'),
       (392400, 403200, 'CPE302', 1, 'C501', 'https://classroom.google.com/c/ODkxNTM4MTk3MDI0'),
       (468000, 475200, 'CPE415', 1, 'C506', 'https://classroom.google.com/c/ODkxNTg2NDM2Nzc5'),
       (478800, 489600, 'CPE414', 1, 'C203', 'https://classroom.google.com/c/ODk4MjU4MDgwNTQ1'),
       (574200, 576000, 'CPE491', 1, 'C203', 'https://classroom.google.com/c/ODkxNTY1MjM3MTQ2'),
       (030600, 041400, 'CPE415', 1, 'C303', 'https://classroom.google.com/c/OTAxMDE5NzExMzUx'),
       (046800, 057600, 'CHN101', 1, 'A413', 'https://classroom.google.com/c/OTAxMjU0OTI3Nzc4'),
       (117000, 127800, 'CPE307', 1, 'C505', 'https://classroom.google.com/c/ODkxNTgzMTcyMTAw'),
       (133200, 144000, 'CPE424', 1, 'C207', 'https://classroom.google.com/c/ODkxNTY3NzExNDAx');
