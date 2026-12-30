# Student 25: Departments

Original supplied code retained under original/; the root Makefile selectively builds compatible original helpers.

## Backend files
- `unit.h` — public typed module declarations.
- `unit_core.c` — canonical integrated implementation.
- `unit_reports.c` — three report functions.
- `unit.sql` — MySQL table definitions owned by this module.
- `unit_sqlite.sql` — matching local test schema fragment.
- `unit_test.c` — module-specific assertions against the persisted fictional demo fixture.

Owned tables: departments, unit_changes, move_requests.

Connections: 24 head assignment and 26 course ownership.

## Build and test
Always build from the project root using the common Makefile. Initialize using the root setup script because foreign keys span modules. After running the demo once on a fresh database, run `build/college_sqlite module-test 25` (or the MySQL executable with the same command). Tests exercise the module's persisted fixture and all three report queries; do not run them on real data.

No UI or duplicate standalone main is part of the integrated build.
