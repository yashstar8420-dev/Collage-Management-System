# Student 24: Faculty Records

Original supplied code retained under original/; the root Makefile selectively builds compatible original helpers.

## Backend files
- `faculty.h` — public typed module declarations.
- `faculty_core.c` — canonical integrated implementation.
- `faculty_flow.c` — supplementary operations.
- `faculty_reports.c` — three report functions.
- `faculty.sql` — MySQL table definitions owned by this module.
- `faculty_sqlite.sql` — matching local test schema fragment.
- `faculty_test.c` — module-specific assertions against the persisted fictional demo fixture.

Owned tables: faculty, teaching, unavailable, faculty_changes.

Connections: 25 department, 26 course, 30 exam, 39 event.

## Build and test
Always build from the project root using the common Makefile. Initialize using the root setup script because foreign keys span modules. After running the demo once on a fresh database, run `build/college_sqlite module-test 24` (or the MySQL executable with the same command). Tests exercise the module's persisted fixture and all three report queries; do not run them on real data.

No UI or duplicate standalone main is part of the integrated build.
