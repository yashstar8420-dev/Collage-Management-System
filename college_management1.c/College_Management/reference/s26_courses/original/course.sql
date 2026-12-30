CREATE DATABASE IF NOT EXISTS college_management_db;
USE college_management_db;

CREATE TABLE IF NOT EXISTS courses (
    id INT AUTO_INCREMENT PRIMARY KEY,
    code VARCHAR(19) NOT NULL UNIQUE,
    title VARCHAR(99) NOT NULL,
    department_id INT NOT NULL,
    duration_weeks INT NOT NULL,
    status TINYINT NOT NULL DEFAULT 1,
    INDEX idx_course_department (department_id)
);

CREATE TABLE IF NOT EXISTS offerings (
    id INT AUTO_INCREMENT PRIMARY KEY,
    course_id INT NOT NULL,
    term VARCHAR(29) NOT NULL,
    fee DECIMAL(10,2) NOT NULL,
    capacity INT NOT NULL,
    opens_on DATE NOT NULL,
    closes_on DATE NOT NULL,
    status TINYINT NOT NULL DEFAULT 1,
    INDEX idx_offering_course (course_id),
    CONSTRAINT fk_offering_course
        FOREIGN KEY (course_id) REFERENCES courses(id)
);

CREATE TABLE IF NOT EXISTS fee_history (
    id INT AUTO_INCREMENT PRIMARY KEY,
    offering_id INT NOT NULL,
    amount DECIMAL(10,2) NOT NULL,
    since_date DATE NOT NULL,
    INDEX idx_fee_history_offering (offering_id),
    CONSTRAINT fk_fee_history_offering
        FOREIGN KEY (offering_id) REFERENCES offerings(id)
);
