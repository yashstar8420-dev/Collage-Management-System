
CREATE DATABASE IF NOT EXISTS college_lab;

USE college_lab;

CREATE TABLE IF NOT EXISTS routes
(
    id INT PRIMARY KEY AUTO_INCREMENT,
    label VARCHAR(100) NOT NULL,
    direction VARCHAR(20) NOT NULL,
    UNIQUE(label, direction)
);

CREATE TABLE IF NOT EXISTS stops
(
    id INT PRIMARY KEY AUTO_INCREMENT,
    route_id INT NOT NULL,
    position INT NOT NULL,
    name VARCHAR(100) NOT NULL,
    dep_time TIME NOT NULL,
    FOREIGN KEY (route_id) REFERENCES routes(id),
    UNIQUE(route_id, position),
    CHECK(position > 0)
);

CREATE TABLE IF NOT EXISTS trips
(
    id INT PRIMARY KEY AUTO_INCREMENT,
    route_id INT NOT NULL,
    vehicle VARCHAR(50) NOT NULL,
    term VARCHAR(30) NOT NULL,
    capacity INT NOT NULL,
    FOREIGN KEY (route_id) REFERENCES routes(id),
    CHECK(capacity > 0)
);

CREATE TABLE IF NOT EXISTS passes
(
    id INT PRIMARY KEY AUTO_INCREMENT,
    trip_id INT NOT NULL,
    student_id INT NOT NULL,
    stop_id INT NOT NULL,
    seat INT,
    requested_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    status ENUM('CONFIRMED', 'WAITING', 'CANCELLED')
        NOT NULL,

    live_student INT GENERATED ALWAYS AS
    (
        CASE WHEN status != 'CANCELLED'
        THEN student_id ELSE NULL END
    ) STORED,

    FOREIGN KEY (trip_id) REFERENCES trips(id),
    FOREIGN KEY (stop_id) REFERENCES stops(id),

    UNIQUE(trip_id, seat),
    UNIQUE(trip_id, live_student)
);

CREATE TABLE IF NOT EXISTS pass_history
(
    id INT PRIMARY KEY AUTO_INCREMENT,
    pass_id INT NOT NULL,
    old_trip_id INT,
    new_trip_id INT,
    action VARCHAR(30) NOT NULL,
    changed_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (pass_id) REFERENCES passes(id)
);

CREATE TABLE IF NOT EXISTS route_problems
(
    id INT PRIMARY KEY AUTO_INCREMENT,
    trip_id INT NOT NULL,
    student_id INT NOT NULL,
    description VARCHAR(255) NOT NULL,
    reported_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (trip_id) REFERENCES trips(id)
);

SHOW TABLES;
