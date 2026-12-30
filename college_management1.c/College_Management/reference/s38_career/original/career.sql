
-- ============================================================
-- PLACEMENT DRIVES MODULE
-- Database: s38_career_db
-- ============================================================

CREATE DATABASE IF NOT EXISTS s38_career_db;

USE s38_career_db;

-- ------------------------------------------------------------
-- 1. STUDENT ELIGIBILITY DATA
-- This table stores student information supplied by the
-- other team modules.
-- ------------------------------------------------------------

CREATE TABLE IF NOT EXISTS career_students (
    student_id INT PRIMARY KEY,
    department_id INT NOT NULL,
    current_status VARCHAR(30) NOT NULL,
    published_results BOOLEAN NOT NULL DEFAULT FALSE,
    percentage DECIMAL(5,2),
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        ON UPDATE CURRENT_TIMESTAMP,

    CHECK (percentage IS NULL OR
           (percentage >= 0 AND percentage <= 100))
);

-- ------------------------------------------------------------
-- 2. PLACEMENT DRIVES
-- ------------------------------------------------------------

CREATE TABLE IF NOT EXISTS drives (
    drive_id INT AUTO_INCREMENT PRIMARY KEY,
    employer VARCHAR(100) NOT NULL,
    title VARCHAR(150) NOT NULL,
    deadline DATE NOT NULL,
    min_pct DECIMAL(5,2) NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,

    CHECK (min_pct >= 0 AND min_pct <= 100)
);

-- ------------------------------------------------------------
-- 3. DEPARTMENTS ALLOWED FOR EACH DRIVE
-- ------------------------------------------------------------

CREATE TABLE IF NOT EXISTS drive_depts (
    drive_id INT NOT NULL,
    department_id INT NOT NULL,

    PRIMARY KEY (drive_id, department_id),

    FOREIGN KEY (drive_id)
        REFERENCES drives(drive_id)
        ON DELETE CASCADE
);

-- ------------------------------------------------------------
-- 4. APPLICATIONS
-- ------------------------------------------------------------

CREATE TABLE IF NOT EXISTS applications_jobs (
    application_id INT AUTO_INCREMENT PRIMARY KEY,
    drive_id INT NOT NULL,
    student_id INT NOT NULL,
    status VARCHAR(20) NOT NULL DEFAULT 'APPLIED',
    applied_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,

    UNIQUE (drive_id, student_id),

    FOREIGN KEY (drive_id)
        REFERENCES drives(drive_id),

    FOREIGN KEY (student_id)
        REFERENCES career_students(student_id),

    CHECK (status IN (
        'APPLIED',
        'SHORTLISTED',
        'INTERVIEWED',
        'SELECTED',
        'REJECTED',
        'WITHDRAWN',
        'PENDING'
    ))
);

-- ------------------------------------------------------------
-- 5. INTERVIEW SLOTS
-- ------------------------------------------------------------

CREATE TABLE IF NOT EXISTS interview_slots (
    slot_id INT AUTO_INCREMENT PRIMARY KEY,
    drive_id INT NOT NULL,
    date_time DATETIME NOT NULL,
    capacity INT NOT NULL,
    booked_count INT NOT NULL DEFAULT 0,
    is_active BOOLEAN NOT NULL DEFAULT TRUE,

    FOREIGN KEY (drive_id)
        REFERENCES drives(drive_id),

    CHECK (capacity > 0),
    CHECK (booked_count >= 0),
    CHECK (booked_count <= capacity)
);

-- ------------------------------------------------------------
-- 6. SELECTION STAGES AND INTERVIEW OUTCOMES
-- ------------------------------------------------------------

CREATE TABLE IF NOT EXISTS rounds_log (
    log_id INT AUTO_INCREMENT PRIMARY KEY,
    application_id INT NOT NULL,
    stage VARCHAR(30) NOT NULL,
    slot_id INT NULL,
    outcome VARCHAR(30) NOT NULL,
    capacity INT NULL,
    logged_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,

    FOREIGN KEY (application_id)
        REFERENCES applications_jobs(application_id),

    FOREIGN KEY (slot_id)
        REFERENCES interview_slots(slot_id)
);

-- ------------------------------------------------------------
-- 7. OFFERS
-- Offers are separate from application selection.
-- A student may receive offers from different drives.
-- ------------------------------------------------------------

CREATE TABLE IF NOT EXISTS offers (
    offer_id INT AUTO_INCREMENT PRIMARY KEY,
    application_id INT NOT NULL,
    offer_status VARCHAR(20) NOT NULL DEFAULT 'PENDING',
    offered_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,

    UNIQUE (application_id),

    FOREIGN KEY (application_id)
        REFERENCES applications_jobs(application_id),

    CHECK (offer_status IN (
        'PENDING',
        'ACCEPTED',
        'DECLINED'
    ))
);

-- ------------------------------------------------------------
-- 8. USEFUL INDEXES
-- ------------------------------------------------------------

CREATE INDEX idx_applications_student
    ON applications_jobs(student_id);

CREATE INDEX idx_applications_status
    ON applications_jobs(status);

CREATE INDEX idx_rounds_application
    ON rounds_log(application_id);

CREATE INDEX idx_offers_status
    ON offers(offer_status);

-- ============================================================
-- END OF PLACEMENT DRIVES DATABASE
-- ============================================================
USE s38_career_db;

CREATE TABLE IF NOT EXISTS career_bookings
(
    application_id INT PRIMARY KEY,
    slot_id INT NOT NULL,

    FOREIGN KEY (application_id)
        REFERENCES applications_jobs(application_id),

    FOREIGN KEY (slot_id)
        REFERENCES interview_slots(slot_id),

    INDEX idx_booking_slot (slot_id)
) ENGINE = InnoDB;