USE college_lab;
CREATE VIEW bus_student_status AS SELECT id,active FROM bus_demo_students;
CREATE TABLE IF NOT EXISTS bus_stage5_complaints (
 id INT AUTO_INCREMENT PRIMARY KEY,
 trip_id INT NOT NULL,
 description VARCHAR(255) NOT NULL,
 status ENUM('OPEN','RESOLVED') NOT NULL DEFAULT 'OPEN',
 created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
 resolved_at TIMESTAMP NULL,
 FOREIGN KEY (trip_id) REFERENCES trips(id)
) ENGINE=InnoDB;
SELECT * FROM bus_student_status;
