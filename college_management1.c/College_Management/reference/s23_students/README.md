# Student 23: Student Records

Original supplied code retained under original/; the root Makefile selectively builds compatible original helpers.

## Backend files
- `student.h` — public typed module declarations.
- `student_core.c` — canonical integrated implementation.
- `student_flow.c` — supplementary operations.
- `student_reports.c` — three report functions.
- `student.sql` — MySQL table definitions owned by this module.
- `student_sqlite.sql` — matching local test schema fragment.
- `student_test.c` — module-specific assertions against the persisted fictional demo fixture.

Owned tables: students, student_edits.

Connections: 27 accepted application, 28 registrations.

## Build and test
Always build from the project root using the common Makefile. Initialize using the root setup script because foreign keys span modules. After running the demo once on a fresh database, run `build/college_sqlite module-test 23` (or the MySQL executable with the same command). Tests exercise the module's persisted fixture and all three report queries; do not run them on real data.

No UI or duplicate standalone main is part of the integrated build.
