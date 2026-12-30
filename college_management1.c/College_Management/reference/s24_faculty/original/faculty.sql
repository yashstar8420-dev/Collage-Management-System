-- Owned schema and reference queries for college_s24_faculty
CREATE DATABASE IF NOT EXISTS college_s24_faculty;
USE college_s24_faculty;

CREATE TABLE IF NOT EXISTS faculty_members (
    id INT PRIMARY KEY,
    code VARCHAR(32) NOT NULL UNIQUE,
    name VARCHAR(128) NOT NULL,
    department_id INT NOT NULL,
    qualification VARCHAR(128) NOT NULL,
    hour_limit INT NOT NULL DEFAULT 18,
    status VARCHAR(32) NOT NULL DEFAULT 'active'
);

CREATE TABLE IF NOT EXISTS teaching_assignments (
    id INT PRIMARY KEY,
    faculty_id INT NOT NULL,
    course_id INT NOT NULL,
    term VARCHAR(32) NOT NULL,
    hours_week INT NOT NULL,
    CONSTRAINT fk_assign_faculty FOREIGN KEY (faculty_id) REFERENCES faculty_members(id)
);

CREATE TABLE IF NOT EXISTS unavailable_dates (
    id INT PRIMARY KEY,
    faculty_id INT NOT NULL,
    day_on VARCHAR(16) NOT NULL,
    reason VARCHAR(128) NOT NULL,
    CONSTRAINT fk_unavail_faculty FOREIGN KEY (faculty_id) REFERENCES faculty_members(id)
);

-- Common queries
SELECT id, code, name, department_id, qualification, hour_limit, status FROM faculty_members ORDER BY id;
SELECT id, faculty_id, course_id, term, hours_week FROM teaching_assignments ORDER BY id;
SELECT id, faculty_id, day_on, reason FROM unavailable_dates ORDER BY id;
