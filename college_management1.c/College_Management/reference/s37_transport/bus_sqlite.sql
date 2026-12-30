-- Module 37: Transport Passes. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS routes (id INTEGER PRIMARY KEY AUTOINCREMENT, label VARCHAR(100) NOT NULL, direction VARCHAR(20) NOT NULL, UNIQUE(label,direction));
CREATE TABLE IF NOT EXISTS stops (id INTEGER PRIMARY KEY AUTOINCREMENT, route_id INT NOT NULL REFERENCES routes(id), position INT NOT NULL CHECK(position>0), name VARCHAR(100) NOT NULL, dep_time VARCHAR(8) NOT NULL, UNIQUE(route_id,position));
CREATE TABLE IF NOT EXISTS trips (id INTEGER PRIMARY KEY AUTOINCREMENT, route_id INT NOT NULL REFERENCES routes(id), vehicle VARCHAR(64) NOT NULL, term VARCHAR(32) NOT NULL, capacity INT NOT NULL CHECK(capacity>0), UNIQUE(route_id,vehicle,term));
CREATE TABLE IF NOT EXISTS passes (id INTEGER PRIMARY KEY AUTOINCREMENT, trip_id INT NOT NULL REFERENCES trips(id), student_id INT NOT NULL REFERENCES students(id), stop_id INT NOT NULL REFERENCES stops(id), seat INT, requested_at DATETIME DEFAULT CURRENT_TIMESTAMP, status VARCHAR(20) NOT NULL, UNIQUE(trip_id,student_id), UNIQUE(trip_id,seat));
CREATE TABLE IF NOT EXISTS pass_history (id INTEGER PRIMARY KEY AUTOINCREMENT, pass_id INT NOT NULL REFERENCES passes(id), detail VARCHAR(255) NOT NULL, at_time DATETIME DEFAULT CURRENT_TIMESTAMP);
