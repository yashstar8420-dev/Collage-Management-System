USE college_lab;
CREATE TABLE IF NOT EXISTS bus_demo_students (id INT PRIMARY KEY, active BOOLEAN NOT NULL DEFAULT TRUE);
INSERT IGNORE INTO bus_demo_students(id,active) VALUES (101,1),(102,1),(103,1),(104,0);
