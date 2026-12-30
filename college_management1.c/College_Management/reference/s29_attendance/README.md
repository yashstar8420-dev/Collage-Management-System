# Student 29: Attendance

Generated module: no original ZIP was supplied for this ID.

## Backend files
- `attendance.h` — public typed module declarations.
- `attendance_core.c` — canonical integrated implementation.
- `attendance_reports.c` — three report functions.
- `attendance.sql` — MySQL table definitions owned by this module.
- `attendance_sqlite.sql` — matching local test schema fragment.
- `attendance_test.c` — module-specific assertions against the persisted fictional demo fixture.

Owned tables: sessions, marks_present, attendance_edits.

Connections: 28 confirmed enrollment and 30 exam eligibility.

## Build and test
Always build from the project root using the common Makefile. Initialize using the root setup script because foreign keys span modules. After running the demo once on a fresh database, run `build/college_sqlite module-test 29` (or the MySQL executable with the same command). Tests exercise the module's persisted fixture and all three report queries; do not run them on real data.

No UI or duplicate standalone main is part of the integrated build.
