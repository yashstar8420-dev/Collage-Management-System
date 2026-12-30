# College Management System — Department Module

This folder contains the Department Module in C with an SQLite database. It follows the three Department pages supplied in the project screenshots: Scope, Build and Tests.

## What it implements

1. Create departments with unique codes, names and office details.
2. Assign an active faculty member from the same department as HOD; keep appointment dates/history.
3. Display linked faculty, students and courses (including their term/status data).
4. Queue course-transfer requests; approve/reject them and preserve course ownership history.
5. Preview closure dependencies and block closure while active faculty, students, courses or pending transfers remain.
6. Reopen archived departments without reusing their original code; keep change history.
7. Produce faculty-count, course-count and pending-transfer reports.
8. Run 25 automated tests, including the three partner cases A, B and C.

## Files

- `unit.h`: public API and shared data types.
- `unit_db.c`: SQLite connection and table/index creation.
- `unit.sql` / `schema.sql`: equivalent SQL schema for database review.
- `unit_forms.c`: terminal data-entry form; a GUI can call `unit_create()` directly.
- `unit_ui.c`: department listing and detail display.
- `unit_core.c`: create, HOD appointment, closure preview, close and reopen.
- `unit_flow.c`: course transfer requests and decisions.
- `unit_data.c`: optional demonstration data.
- `unit_reports.c`: the three required reports.
- `unit_rules.c`: shared validation helper.
- `unit_test.c`: 25 automated tests.
- `main.c`: standalone terminal demo only; do not compile it if the team leader already has the application's main function.
- `Makefile`: build instructions.

## Requirements

GCC or another C11 compiler, SQLite 3 development headers/library.

Ubuntu/Debian:

```sh
sudo apt install build-essential libsqlite3-dev sqlite3
```

## Build and run the standalone demo

```sh
make clean
make
./college_departments
```

Inside the program, type `help`. Useful commands:

```text
seed-demo
list
show 1
create-form
appoint 1 1 2026-01-01
close-preview 1
report-faculty
report-courses
report-transfers
test
quit
```

The simple `create CODE NAME OFFICE` command accepts single-word arguments; `create-form` accepts names and offices containing spaces.

## Integration into the group leader's application

This is the important part if the leader is building the main College Management System GUI/application:

- Give the leader all module `.c` files, `unit.h`, and `unit.sql`.
- The leader should use the shared SQLite database path used by the full application.
- Call `unit_db_init(db)` once after opening the shared database, or merge `unit.sql` into the group's central schema/migrations.
- Include `unit.h` in the leader's Department screen/controller code.
- Call the public functions using the same `sqlite3 *db` connection. For example:

```c
int department_id = 0;
int rc = unit_create(db, "CSE", "Computer Science", "Block A, Room 101", &department_id);
if (rc == UNIT_OK) {
    /* Show success in the leader's application UI. */
}
```

Other public functions include `unit_appoint`, `unit_show`, `unit_list`, `unit_request_transfer`, `unit_decide_transfer`, `unit_preview_close`, `unit_close`, `unit_reopen`, and the three report functions. Check `unit.h` for exact signatures and return codes.

If the leader already has faculty, student and course tables, compare their columns with `unit.sql` before running `unit_db_init()`. This starter schema uses `faculty(id,name,department_id,status)`, `students(id,name,department_id,term,status)`, and `courses(id,code,title,department_id,term,status)`. Adapt the SQL queries to the group's existing schema rather than creating duplicate records/tables.

For integration, compile the module sources with the leader's main file, **excluding this folder's `main.c`**. Example:

```sh
gcc -std=c11 -Wall -Wextra -O2 leader_main.c \
  unit_db.c unit_core.c unit_flow.c unit_ui.c unit_forms.c \
  unit_reports.c unit_data.c unit_rules.c unit_test.c \
  -lsqlite3 -o college_app
```

If the leader does not want the test runner in the final app, omit `unit_test.c` and do not call `unit_run_tests()`.

## Database choice

This implementation uses SQLite 3 (SQL database stored in `college.db`) to keep the module easy to compile and demonstrate. If your group has selected MySQL instead, the database layer and SQL syntax need to be adapted; SQLite code cannot be linked directly to MySQL.

## Important integration note

The screenshots define the Department Module's features, but do not specify the leader's GUI framework, login/roles, or the exact shared schema. Therefore this package provides the complete Department business-logic/database starter and a terminal demonstration, not a finished GUI for the entire College Management System. Coordinate the database schema and function signatures with the leader before merging.
