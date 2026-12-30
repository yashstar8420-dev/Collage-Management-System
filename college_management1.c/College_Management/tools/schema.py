"""Generate equivalent MySQL and SQLite lab schemas, in dependency order."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
schema = [
("write_guard","id INT PRIMARY KEY"),
("departments","id PK, code VARCHAR(32) NOT NULL UNIQUE, name VARCHAR(120) NOT NULL UNIQUE, office VARCHAR(120) NOT NULL, head_id INT, status VARCHAR(20) NOT NULL DEFAULT 'active'"),
("unit_changes","id PK, department_id INT NOT NULL REFERENCES departments(id), detail VARCHAR(255) NOT NULL, changed_at DATETIME DEFAULT CURRENT_TIMESTAMP"),
("faculty","id PK, code VARCHAR(32) NOT NULL UNIQUE, name VARCHAR(120) NOT NULL, department_id INT NOT NULL REFERENCES departments(id), qualification VARCHAR(120) NOT NULL, hour_limit INT NOT NULL CHECK(hour_limit BETWEEN 1 AND 60), status VARCHAR(20) DEFAULT 'active'"),
("courses","id PK, code VARCHAR(32) NOT NULL UNIQUE, title VARCHAR(120) NOT NULL, department_id INT NOT NULL REFERENCES departments(id), duration_weeks INT NOT NULL CHECK(duration_weeks>0), status VARCHAR(20) DEFAULT 'active'"),
("move_requests","id PK, course_id INT NOT NULL REFERENCES courses(id), target_id INT NOT NULL REFERENCES departments(id), status VARCHAR(20) DEFAULT 'pending', requested_at DATETIME DEFAULT CURRENT_TIMESTAMP"),
("teaching","id PK, faculty_id INT NOT NULL REFERENCES faculty(id), course_id INT NOT NULL REFERENCES courses(id), term VARCHAR(32) NOT NULL, hours_week INT NOT NULL CHECK(hours_week>0), UNIQUE(faculty_id,course_id,term)"),
("unavailable","id PK, faculty_id INT NOT NULL REFERENCES faculty(id), day_on DATE NOT NULL, reason VARCHAR(255) NOT NULL, UNIQUE(faculty_id,day_on)"),
("faculty_changes","id PK, faculty_id INT NOT NULL REFERENCES faculty(id), detail VARCHAR(255) NOT NULL, changed_at DATETIME DEFAULT CURRENT_TIMESTAMP"),
("offerings","id PK, course_id INT NOT NULL REFERENCES courses(id), term VARCHAR(32) NOT NULL, fee BIGINT NOT NULL CHECK(fee>=0), capacity INT NOT NULL CHECK(capacity>0), opens_on DATE NOT NULL, closes_on DATE NOT NULL, status VARCHAR(20) DEFAULT 'active', UNIQUE(course_id,term), CHECK(opens_on<=closes_on)"),
("fee_history","id PK, offering_id INT NOT NULL REFERENCES offerings(id), amount BIGINT NOT NULL CHECK(amount>=0), since_date DATE NOT NULL"),
("applications","id PK, ref VARCHAR(32) NOT NULL UNIQUE, name VARCHAR(120) NOT NULL, department_id INT NOT NULL REFERENCES departments(id), intake VARCHAR(32) NOT NULL, docs_ok INT NOT NULL DEFAULT 0, submitted_at DATETIME DEFAULT CURRENT_TIMESTAMP, reviewer_id INT, status VARCHAR(20) DEFAULT 'incomplete'"),
("students","id PK, application_id INT NOT NULL UNIQUE REFERENCES applications(id), roll_no VARCHAR(32) NOT NULL UNIQUE, name VARCHAR(120) NOT NULL, phone VARCHAR(32) NOT NULL DEFAULT '', email VARCHAR(120) NOT NULL DEFAULT '', department_id INT NOT NULL REFERENCES departments(id), entry_year INT NOT NULL, status VARCHAR(20) DEFAULT 'active'"),
("student_edits","id PK, student_id INT NOT NULL REFERENCES students(id), field_name VARCHAR(32) NOT NULL, old_value VARCHAR(255), new_value VARCHAR(255), changed_at DATETIME DEFAULT CURRENT_TIMESTAMP"),
("accounts","id PK, alias VARCHAR(50) NOT NULL UNIQUE, student_id INT REFERENCES students(id), faculty_id INT REFERENCES faculty(id), role VARCHAR(20) NOT NULL, status VARCHAR(20) DEFAULT 'active'"),
("campus_rights","id PK, role VARCHAR(20) NOT NULL, module_no INT NOT NULL CHECK(module_no BETWEEN 21 AND 41), can_read INT NOT NULL, can_edit INT NOT NULL, UNIQUE(role,module_no)"),
("access_log","id PK, account_id INT NOT NULL REFERENCES accounts(id), module_no INT NOT NULL, action VARCHAR(32) NOT NULL, outcome VARCHAR(20) NOT NULL, at_time DATETIME DEFAULT CURRENT_TIMESTAMP"),
("campus_pins","id PK, account_id INT NOT NULL REFERENCES accounts(id), module_no INT NOT NULL, position INT NOT NULL, UNIQUE(account_id,module_no)"),
("screen_log","id PK, account_id INT NOT NULL REFERENCES accounts(id), module_no INT NOT NULL, term VARCHAR(32) NOT NULL, opened_at DATETIME DEFAULT CURRENT_TIMESTAMP, outcome VARCHAR(20) NOT NULL"),
("decisions","id PK, application_id INT NOT NULL REFERENCES applications(id), reviewer_id INT NOT NULL REFERENCES accounts(id), reason VARCHAR(255) NOT NULL, decision VARCHAR(20) NOT NULL, decided_at DATETIME DEFAULT CURRENT_TIMESTAMP, expires_on DATE"),
("registrations","id PK, student_id INT NOT NULL REFERENCES students(id), offering_id INT NOT NULL REFERENCES offerings(id), agreed_fee BIGINT NOT NULL DEFAULT 0, seq_no INT NOT NULL, status VARCHAR(20) NOT NULL, requested_at DATETIME DEFAULT CURRENT_TIMESTAMP, confirmed_at DATETIME, cancelled_at DATETIME, UNIQUE(student_id,offering_id), UNIQUE(offering_id,seq_no)"),
("reg_events","id PK, registration_id INT NOT NULL REFERENCES registrations(id), action VARCHAR(20) NOT NULL, reason VARCHAR(255) NOT NULL, at_time DATETIME DEFAULT CURRENT_TIMESTAMP"),
("sessions","id PK, offering_id INT NOT NULL REFERENCES offerings(id), starts_at DATETIME NOT NULL, status VARCHAR(20) DEFAULT 'open', UNIQUE(offering_id,starts_at)"),
("marks_present","id PK, session_id INT NOT NULL REFERENCES sessions(id), registration_id INT NOT NULL REFERENCES registrations(id), state VARCHAR(20) DEFAULT 'unmarked', UNIQUE(session_id,registration_id)"),
("attendance_edits","id PK, entry_id INT NOT NULL REFERENCES marks_present(id), before_state VARCHAR(20) NOT NULL, after_state VARCHAR(20) NOT NULL, reason VARCHAR(255) NOT NULL, changed_at DATETIME DEFAULT CURRENT_TIMESTAMP"),
("exams","id PK, offering_id INT NOT NULL REFERENCES offerings(id), starts_at DATETIME NOT NULL, ends_at DATETIME NOT NULL, duration_min INT NOT NULL, max_marks INT NOT NULL CHECK(max_marks>0), threshold INT NOT NULL CHECK(threshold BETWEEN 0 AND 100), status VARCHAR(20) DEFAULT 'draft', version_no INT DEFAULT 0"),
("exam_rooms","id PK, exam_id INT NOT NULL REFERENCES exams(id), room VARCHAR(64) NOT NULL, capacity INT NOT NULL CHECK(capacity>0), faculty_id INT NOT NULL REFERENCES faculty(id), UNIQUE(exam_id,room), UNIQUE(exam_id,faculty_id)"),
("candidates","id PK, exam_id INT NOT NULL REFERENCES exams(id), student_id INT NOT NULL REFERENCES students(id), room_id INT REFERENCES exam_rooms(id), seat INT, status VARCHAR(20) NOT NULL, UNIQUE(exam_id,student_id), UNIQUE(room_id,seat)"),
("roster_versions","id PK, exam_id INT NOT NULL REFERENCES exams(id), version_no INT NOT NULL, starts_at DATETIME NOT NULL, ends_at DATETIME NOT NULL, published_at DATETIME DEFAULT CURRENT_TIMESTAMP, UNIQUE(exam_id,version_no)"),
("roster_members","id PK, version_id INT NOT NULL REFERENCES roster_versions(id), student_id INT NOT NULL REFERENCES students(id), room_id INT REFERENCES exam_rooms(id), seat INT, status VARCHAR(20) NOT NULL"),
("scores","id PK, candidate_id INT NOT NULL UNIQUE REFERENCES candidates(id), marks INT, state VARCHAR(20) NOT NULL, version_no INT NOT NULL DEFAULT 1"),
("score_edits","id PK, score_id INT NOT NULL REFERENCES scores(id), prior_mark INT, next_mark INT, reason VARCHAR(255) NOT NULL, status VARCHAR(20) NOT NULL, changed_at DATETIME DEFAULT CURRENT_TIMESTAMP"),
("grade_bands","id PK, term VARCHAR(32) NOT NULL, min_pct INT NOT NULL CHECK(min_pct BETWEEN 0 AND 100), label VARCHAR(16) NOT NULL, UNIQUE(term,min_pct)"),
("results","id PK, student_id INT NOT NULL REFERENCES students(id), term VARCHAR(32) NOT NULL, earned INT NOT NULL, possible INT NOT NULL, grade VARCHAR(16) NOT NULL, rank_no INT NOT NULL, version_no INT NOT NULL, status VARCHAR(20) NOT NULL, published_at DATETIME DEFAULT CURRENT_TIMESTAMP, UNIQUE(student_id,term,version_no)"),
("assessments","id PK, registration_id INT NOT NULL UNIQUE REFERENCES registrations(id), amount BIGINT NOT NULL, status VARCHAR(20) DEFAULT 'open'"),
("instalments","id PK, assessment_id INT NOT NULL REFERENCES assessments(id), due_on DATE NOT NULL, amount BIGINT NOT NULL CHECK(amount>0), UNIQUE(assessment_id,due_on)"),
("fee_entries","id PK, assessment_id INT NOT NULL REFERENCES assessments(id), ref VARCHAR(64) NOT NULL UNIQUE, kind VARCHAR(20) NOT NULL, amount BIGINT NOT NULL, reversed_id INT UNIQUE REFERENCES fee_entries(id), note VARCHAR(255), at_time DATETIME DEFAULT CURRENT_TIMESTAMP"),
("schemes","id PK, term VARCHAR(32) NOT NULL, min_pct INT NOT NULL CHECK(min_pct BETWEEN 0 AND 100), amount BIGINT NOT NULL CHECK(amount>0), budget BIGINT NOT NULL CHECK(budget>=0)"),
("awards","id PK, scheme_id INT NOT NULL REFERENCES schemes(id), student_id INT NOT NULL REFERENCES students(id), applied_at DATETIME DEFAULT CURRENT_TIMESTAMP, status VARCHAR(20) DEFAULT 'pending', credit_ref VARCHAR(64) UNIQUE, UNIQUE(scheme_id,student_id)"),
("books","id PK, title VARCHAR(120) NOT NULL, author VARCHAR(120) NOT NULL, code VARCHAR(32) NOT NULL UNIQUE"),
("copies","id PK, book_id INT NOT NULL REFERENCES books(id), tag VARCHAR(32) NOT NULL UNIQUE, status VARCHAR(20) DEFAULT 'free'"),
("loans","id PK, copy_id INT NOT NULL REFERENCES copies(id), student_id INT NOT NULL REFERENCES students(id), due_on DATE NOT NULL, returned_on DATE, fine BIGINT NOT NULL DEFAULT 0, issued_on DATE NOT NULL"),
("holds","id PK, book_id INT NOT NULL REFERENCES books(id), student_id INT NOT NULL REFERENCES students(id), requested_at DATETIME DEFAULT CURRENT_TIMESTAMP, status VARCHAR(20) DEFAULT 'waiting', UNIQUE(book_id,student_id)"),
("hostel_beds","id PK, hostel VARCHAR(64) NOT NULL, room_no VARCHAR(16) NOT NULL, bed_no VARCHAR(16) NOT NULL, status VARCHAR(20) DEFAULT 'free', UNIQUE(hostel,room_no,bed_no)"),
("stays","id PK, student_id INT NOT NULL REFERENCES students(id), bed_id INT REFERENCES hostel_beds(id), hostel VARCHAR(64) NOT NULL, requested_at DATETIME DEFAULT CURRENT_TIMESTAMP, from_day DATE, to_day DATE, status VARCHAR(20) NOT NULL"),
("inspections","id PK, bed_id INT NOT NULL REFERENCES hostel_beds(id), result VARCHAR(20) NOT NULL, day_on DATE NOT NULL"),
("routes","id PK, label VARCHAR(100) NOT NULL, direction VARCHAR(20) NOT NULL, UNIQUE(label,direction)"),
("stops","id PK, route_id INT NOT NULL REFERENCES routes(id), position INT NOT NULL CHECK(position>0), name VARCHAR(100) NOT NULL, dep_time VARCHAR(8) NOT NULL, UNIQUE(route_id,position)"),
("trips","id PK, route_id INT NOT NULL REFERENCES routes(id), vehicle VARCHAR(64) NOT NULL, term VARCHAR(32) NOT NULL, capacity INT NOT NULL CHECK(capacity>0), UNIQUE(route_id,vehicle,term)"),
("passes","id PK, trip_id INT NOT NULL REFERENCES trips(id), student_id INT NOT NULL REFERENCES students(id), stop_id INT NOT NULL REFERENCES stops(id), seat INT, requested_at DATETIME DEFAULT CURRENT_TIMESTAMP, status VARCHAR(20) NOT NULL, UNIQUE(trip_id,student_id), UNIQUE(trip_id,seat)"),
("pass_history","id PK, pass_id INT NOT NULL REFERENCES passes(id), detail VARCHAR(255) NOT NULL, at_time DATETIME DEFAULT CURRENT_TIMESTAMP"),
("drives","id PK, employer VARCHAR(120) NOT NULL, title VARCHAR(120) NOT NULL, deadline DATE NOT NULL, term VARCHAR(32) NOT NULL, min_pct INT NOT NULL CHECK(min_pct BETWEEN 0 AND 100)"),
("drive_depts","id PK, drive_id INT NOT NULL REFERENCES drives(id), department_id INT NOT NULL REFERENCES departments(id), UNIQUE(drive_id,department_id)"),
("applications_jobs","id PK, drive_id INT NOT NULL REFERENCES drives(id), student_id INT NOT NULL REFERENCES students(id), status VARCHAR(20) DEFAULT 'applied', UNIQUE(drive_id,student_id)"),
("interview_slots","id PK, drive_id INT NOT NULL REFERENCES drives(id), slot DATETIME NOT NULL, capacity INT NOT NULL CHECK(capacity>0), UNIQUE(drive_id,slot)"),
("rounds_log","id PK, application_id INT NOT NULL REFERENCES applications_jobs(id), stage VARCHAR(20) NOT NULL, slot INT REFERENCES interview_slots(id), outcome VARCHAR(20) NOT NULL, capacity INT, at_time DATETIME DEFAULT CURRENT_TIMESTAMP"),
("career_offers","id PK, application_id INT NOT NULL UNIQUE REFERENCES applications_jobs(id), status VARCHAR(20) DEFAULT 'pending'"),
("events","id PK, title VARCHAR(120) NOT NULL, venue VARCHAR(64) NOT NULL, faculty_id INT NOT NULL REFERENCES faculty(id), starts_at DATETIME NOT NULL, ends_at DATETIME NOT NULL, capacity INT NOT NULL CHECK(capacity>0), CHECK(starts_at<ends_at)"),
("participants","id PK, event_id INT NOT NULL REFERENCES events(id), student_id INT NOT NULL REFERENCES students(id), requested_at DATETIME DEFAULT CURRENT_TIMESTAMP, status VARCHAR(20) NOT NULL, checked_at DATETIME, cert_ref VARCHAR(64) UNIQUE, UNIQUE(event_id,student_id)"),
("tickets","id PK, student_id INT NOT NULL REFERENCES students(id), category VARCHAR(20) NOT NULL, source_id INT NOT NULL, description VARCHAR(255) NOT NULL, assigned_to INT REFERENCES accounts(id), created_at DATETIME DEFAULT CURRENT_TIMESTAMP, status VARCHAR(20) DEFAULT 'pending'"),
("responses","id PK, ticket_id INT NOT NULL REFERENCES tickets(id), action VARCHAR(20) NOT NULL, note VARCHAR(255) NOT NULL, at_time DATETIME DEFAULT CURRENT_TIMESTAMP"),
("campus_presets","id PK, account_id INT NOT NULL REFERENCES accounts(id), label VARCHAR(64) NOT NULL, term VARCHAR(32) NOT NULL, department_id INT REFERENCES departments(id), metric VARCHAR(32) NOT NULL, UNIQUE(account_id,label)"),
("campus_runs","id PK, preset_id INT NOT NULL REFERENCES campus_presets(id), run_at DATETIME DEFAULT CURRENT_TIMESTAMP, row_count INT NOT NULL, outcome VARCHAR(20) NOT NULL"),
]
import re
for mysql,name in [(False,'setup_sqlite.sql'),(True,'setup.sql')]:
 lines=['-- Fresh, fictional lab database only; all money columns store integer paise.']
 for table,body in schema:
  body=body.replace('id PK','id INT AUTO_INCREMENT PRIMARY KEY' if mysql else 'id INTEGER PRIMARY KEY AUTOINCREMENT',1)
  if mysql:
   # MySQL ignores inline REFERENCES; turn each into real table-level foreign keys.
   fks=[]
   def fk(m):
    fks.append(f'FOREIGN KEY ({m[1]}) REFERENCES {m[3]}(id)')
    return f'{m[1]} {m[2]}'
   body=re.sub(r'(\w+) (INT(?: NOT NULL| UNIQUE| NOT NULL UNIQUE)?) REFERENCES (\w+)\(id\)',fk,body)
   if fks: body+=', '+', '.join(fks)
  lines.append(f'CREATE TABLE IF NOT EXISTS {table} ({body})'+(' ENGINE=InnoDB' if mysql else '')+';')
 lines.append('INSERT '+('IGNORE' if mysql else 'OR IGNORE')+' INTO write_guard(id) VALUES(1);')
 # demo account and permissions are separate seed
 (root/'sql'/name).write_text('\n'.join(lines)+'\n')

# Write module-local schema fragments from the same canonical dependency-ordered DDL.
import json
manifest = json.loads((root/'tools/module_manifest.json').read_text())
for source, suffix in [('setup.sql',''),('setup_sqlite.sql','_sqlite')]:
    by_name = {re.match(r'CREATE TABLE IF NOT EXISTS (\w+)', l)[1]:l for l in (root/'sql'/source).read_text().splitlines() if l.startswith('CREATE TABLE IF NOT EXISTS')}
    for module, spec in manifest.items():
        local = root/spec['folder']/(spec['prefix']+suffix+'.sql')
        owned = set(spec['tables'])
        local.write_text(f'-- Module {module}: {spec["title"]}. Shared college_lab schema fragment.\n'
                         '-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql\n'
                         '-- to initialize all tables in foreign-key dependency order.\n'
                         +'\n'.join(line for table,line in by_name.items() if table in owned)+'\n')
