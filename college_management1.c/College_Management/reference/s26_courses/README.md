# Student 26: Course Catalogue

Original supplied code retained under original/; the root Makefile selectively builds compatible original helpers.

## Backend files
- `course.h` — public typed module declarations.
- `course_core.c` — canonical integrated implementation.
- `course_flow.c` — supplementary operations.
- `course_reports.c` — three report functions.
- `course.sql` — MySQL table definitions owned by this module.
- `course_sqlite.sql` — matching local test schema fragment.
- `course_test.c` — module-specific assertions against the persisted fictional demo fixture.

Owned tables: courses, offerings, fee_history.

Connections: 25 department, 28 seats and 33 fees.

## Build and test
Always build from the project root using the common Makefile. Initialize using the root setup script because foreign keys span modules. After running the demo once on a fresh database, run `build/college_sqlite module-test 26` (or the MySQL executable with the same command). Tests exercise the module's persisted fixture and all three report queries; do not run them on real data.

No UI or duplicate standalone main is part of the integrated build.
