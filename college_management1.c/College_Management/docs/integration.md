# Integration map and owner contracts

Public status-bearing functions are declared in their respective module headers under reference/, and collected by the umbrella include/college.h. A single Db pointer is shared across calls. IDs are stable integer table PKs, not array positions. Output pointers are caller-owned; Rows values allocated by db_run/report functions must be released with rows_free(). DB_ERROR carries a diagnostic string in Db.error. A WAITING result is a successfully committed waiting request; REVIEW means no automatic decision. Read/report operations return OK with an empty result set when nothing matches.

| ID | Module | Supplied source | Core owned tables | Connected to |
|---|---|---|---|---|
|21|Campus|Generated|campus_pins, screen_log|22 permissions, 41 reports|
|22|Accounts|Student22_Submission|accounts, campus_rights, access_log|23 students, 24 faculty, all routes|
|23|Student records|Student23_student_records|students, student_edits|27 applications, 28 registration|
|24|Faculty records|Student16_Faculty_Planning (mapped to Team B 24 by scope)|faculty, teaching, unavailable, faculty_changes|25 departments, 26 courses, 30 exams, 39 events|
|25|Departments|department_module_complete|departments, unit_changes, move_requests|24 faculty, 26 course ownership|
|26|Course catalogue|course_catalogue_project _26|courses, offerings, fee_history|25 departments, 28 seats, 33 agreed fees|
|27|Admissions|s27_admit|applications, decisions|25 departments, 22 reviewers, 23 enrollment|
|28|Registration|Generated|registrations, reg_events|23 student, 26 offering, 29 attendance, 33 fees|
|29|Attendance|Generated|sessions, marks_present, attendance_edits|28 roster, 30 eligibility, 41 reporting|
|30|Exam planning|Student30_Examination_Planning|exams, exam_rooms, candidates, roster_versions, roster_members|24 faculty, 29 attendance, 31 candidate scores|
|31|Marks|Generated|scores, score_edits|30 published roster, 32 verified grades|
|32|Results|Generated|grade_bands, results|31 marks, 30 maxima, 34 scholarships, 38 placements|
|33|Fees|s33_fees|assessments, instalments, fee_entries|28 agreed amount, 34 credits, 41 reconciliation|
|34|Scholarships|Generated|schemes, awards|32 results, 33 credit/reversal|
|35|Library|Generated|books, copies, loans, holds|23 member; standalone fine statement for 33|
|36|Hostel|Generated|hostel_beds, stays, inspections|23 student, 40 complaints|
|37|Transport|Student_37_Transport_Passes|routes, stops, trips, passes, pass_history|23 student, 40 complaints|
|38|Placement|s38_career|drives, drive_depts, applications_jobs, interview_slots, rounds_log, career_offers|23 student, 32 results, 41 counts|
|39|Events|Generated|events, participants|23 student, 24 faculty; independent attendance|
|40|Complaints|Generated|tickets, responses|23 reporter, 36 bed, 37 trip, 22 assignee|
|41|Reports|Generated|campus_presets, campus_runs|21–40 read-only aggregates|

Additional internal table: write_guard (transaction serialization).

## Demonstrated journey

```text
22 account -> 21 session
25 department -> 24 faculty -> 26 course/offering
27 accepted application -> 23 student
23 student + 26 offering -> 28 registration / FIFO waitlist
28 confirmed registration -> 29 closed session attendance -> 30 eligibility & roster
30 candidate -> 31 verified mark -> 32 published result -> 38 eligible placement application
28 registration fee snapshot -> 33 assessment
32 published score -> 34 approved award -> 33 ledger credit and receipt
23 member -> 35 library / 36 hostel / 37 bus / 39 events
36 bed or 37 trip -> 40 complaint
All relevant persistent facts -> 41 aggregate and restart verification
```

## Module folder organization

All 21 module folders are canonical build inputs, each owning a header, core source, report source, SQL fragments and a test file. Original uploaded files are retained under each supplied module’s `original/` subfolder. Their standalone test mains and database adapters are excluded from the unified manifest. All module tests use the same integrated fixture and shared database connection.

## Original source reuse
Student 23 edit stack and sorted student list helpers, Student 24 validation/data helpers, Student 26 registration date and capacity rules, Student 30 datetime/eligibility validation, and Student 38 career transition rule are compiled from the supplied non-UI code. Standalone user-account, admissions, departments, ledger and transport implementations are retained as reference and their business rules were ported into new service functions. The database adapters were rewritten because their schemas, SQL dialects, credentials, IDs, statuses, transactions and standalone connection ownership differ. Student 16's faculty material is treated as the Team B Student 24 module; this is a scope-based inference, not a confirmed assignment change. Legacy database samples/executables, copied nested ZIPs, UI/menu/forms and duplicate build drivers were excluded.

## Application integration boundary
A future UI handler should establish a session, call account_permit for the intended module, action and student target, then invoke a service using a shared connection. Never accept a caller's identity from an unverified request. The public typed service functions themselves are internal, trusted lab operations; they are not a complete externally authenticated API.

Example:
```c
Db db;
Campus session = {0};
int registration_id;
if (db_open(&db, NULL)) {
    if (campus_login(&db, &session, "demo_admin", "DEMO-2030") == OK &&
        campus_route(&db, &session, 28, 1, student_id) == OK) {
        Status st = reg_reserve(&db, student_id, offering_id,
                                "2030-01-15", &registration_id);
        /* OK = confirmed, WAITING = queued, other statuses are failures. */
    }
    db_close(&db);
}
```
