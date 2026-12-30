# Student 27: Admissions

Original supplied code retained under original/; the root Makefile selectively builds compatible original helpers.

## Backend files
- `admit.h` — public typed module declarations.
- `admit_core.c` — canonical integrated implementation.
- `admit_reports.c` — three report functions.
- `admit.sql` — MySQL table definitions owned by this module.
- `admit_sqlite.sql` — matching local test schema fragment.
- `admit_test.c` — module-specific assertions against the persisted fictional demo fixture.

Owned tables: applications, decisions.

Connections: 25 department, 22 reviewer, 23 student conversion.

## Build and test
Always build from the project root using the common Makefile. Initialize using the root setup script because foreign keys span modules. After running the demo once on a fresh database, run `build/college_sqlite module-test 27` (or the MySQL executable with the same command). Tests exercise the module's persisted fixture and all three report queries; do not run them on real data.

No UI or duplicate standalone main is part of the integrated build.
