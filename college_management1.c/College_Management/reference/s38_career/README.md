# Student 38: Placement Drives

Original supplied code retained under original/; the root Makefile selectively builds compatible original helpers.

## Backend files
- `career.h` — public typed module declarations.
- `career_core.c` — canonical integrated implementation.
- `career_reports.c` — three report functions.
- `career.sql` — MySQL table definitions owned by this module.
- `career_sqlite.sql` — matching local test schema fragment.
- `career_test.c` — module-specific assertions against the persisted fictional demo fixture.

Owned tables: drives, drive_depts, applications_jobs, interview_slots, rounds_log, career_offers.

Connections: 23 students, 25 departments, 32 results.

## Build and test
Always build from the project root using the common Makefile. Initialize using the root setup script because foreign keys span modules. After running the demo once on a fresh database, run `build/college_sqlite module-test 38` (or the MySQL executable with the same command). Tests exercise the module's persisted fixture and all three report queries; do not run them on real data.

No UI or duplicate standalone main is part of the integrated build.
