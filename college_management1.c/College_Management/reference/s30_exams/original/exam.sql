CREATE DATABASE IF NOT EXISTS exam_dev_db;

USE exam_dev_db;

CREATE TABLE IF NOT EXISTS exams
(
    id INT PRIMARY KEY AUTO_INCREMENT,
    offering_id INT NOT NULL,
    starts_at DATETIME NOT NULL,
    duration_min INT NOT NULL,
    max_marks INT NOT NULL,
    threshold DECIMAL(7,4) NOT NULL DEFAULT 75.00,

    status ENUM(
        'DRAFT',
        'SCHEDULED',
        'PUBLISHED',
        'RESCHEDULED',
        'CANCELLED'
    ) NOT NULL DEFAULT 'DRAFT',

    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,

    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        ON UPDATE CURRENT_TIMESTAMP,

    CHECK (offering_id > 0),
    CHECK (duration_min BETWEEN 1 AND 1440),
    CHECK (max_marks > 0),
    CHECK (threshold BETWEEN 0 AND 100),

    INDEX idx_exam_offering (offering_id),
    INDEX idx_exam_start (starts_at)
);

CREATE TABLE IF NOT EXISTS exam_rooms
(
    id INT PRIMARY KEY AUTO_INCREMENT,
    exam_id INT NOT NULL,
    room VARCHAR(29) NOT NULL,
    capacity INT NOT NULL,
    faculty_id INT NOT NULL,

    FOREIGN KEY (exam_id)
        REFERENCES exams(id),

    CHECK (capacity > 0),
    CHECK (faculty_id > 0),

    UNIQUE KEY unique_exam_room
        (exam_id, room),

    UNIQUE KEY unique_exam_room_id
        (exam_id, id),

    UNIQUE KEY unique_exam_faculty
        (exam_id, faculty_id),

    INDEX idx_room_name (room),
    INDEX idx_room_faculty (faculty_id)
);

CREATE TABLE IF NOT EXISTS candidates
(
    id INT PRIMARY KEY AUTO_INCREMENT,
    exam_id INT NOT NULL,
    student_id INT NOT NULL,
    room_id INT NULL,
    seat INT NULL,
    roll_no VARCHAR(29) NOT NULL,
    student_name VARCHAR(99) NOT NULL,

    status ENUM(
        'PENDING',
        'ELIGIBLE',
        'NOT_ELIGIBLE',
        'REVIEW',
        'ASSIGNED',
        'UNASSIGNED'
    ) NOT NULL DEFAULT 'PENDING',

    FOREIGN KEY (exam_id)
        REFERENCES exams(id),

    FOREIGN KEY (exam_id, room_id)
        REFERENCES exam_rooms(exam_id, id),

    UNIQUE KEY unique_exam_student
        (exam_id, student_id),

    UNIQUE KEY unique_room_seat
        (exam_id, room_id, seat),

    CHECK (student_id > 0),
    CHECK (seat IS NULL OR seat > 0),

    CHECK (
        (
            status = 'ASSIGNED'
            AND room_id IS NOT NULL
            AND seat IS NOT NULL
        )
        OR
        (
            status <> 'ASSIGNED'
            AND room_id IS NULL
            AND seat IS NULL
        )
    ),

    INDEX idx_candidate_student (student_id),
    INDEX idx_candidate_status (exam_id, status)
);

CREATE TABLE IF NOT EXISTS exam_roster_versions
(
    id INT PRIMARY KEY AUTO_INCREMENT,
    exam_id INT NOT NULL,
    version_no INT NOT NULL,
    published_at DATETIME NOT NULL
        DEFAULT CURRENT_TIMESTAMP,

    starts_at DATETIME NOT NULL,
    duration_min INT NOT NULL,
    max_marks INT NOT NULL,
    candidate_count INT NOT NULL,

    FOREIGN KEY (exam_id)
        REFERENCES exams(id),

    UNIQUE KEY unique_roster_version
        (exam_id, version_no),

    CHECK (version_no > 0),
    CHECK (duration_min BETWEEN 1 AND 1440),
    CHECK (max_marks > 0),
    CHECK (candidate_count >= 0)
);

CREATE TABLE IF NOT EXISTS exam_roster_entries
(
    id INT PRIMARY KEY AUTO_INCREMENT,
    version_id INT NOT NULL,
    candidate_id INT NOT NULL,
    student_id INT NOT NULL,
    roll_no VARCHAR(29) NOT NULL,
    student_name VARCHAR(99) NOT NULL,
    room_name VARCHAR(29) NULL,
    faculty_id INT NULL,
    seat INT NULL,
    status VARCHAR(19) NOT NULL,

    FOREIGN KEY (version_id)
        REFERENCES exam_roster_versions(id),

    UNIQUE KEY unique_roster_student
        (version_id, student_id)
);

CREATE TABLE IF NOT EXISTS exam_dev_attendance
(
    student_id INT NOT NULL,
    offering_id INT NOT NULL,
    present INT NOT NULL,
    total INT NOT NULL,

    PRIMARY KEY (student_id, offering_id),

    CHECK (student_id > 0),
    CHECK (offering_id > 0),
    CHECK (present >= 0),
    CHECK (total >= 0),
    CHECK (present <= total)
);

CREATE TABLE IF NOT EXISTS exam_dev_faculty_unavailable
(
    id INT PRIMARY KEY AUTO_INCREMENT,
    faculty_id INT NOT NULL,
    day_on DATE NOT NULL,
    reason VARCHAR(255),

    UNIQUE KEY unique_faculty_leave
        (faculty_id, day_on),

    CHECK (faculty_id > 0)
);

SHOW TABLES;