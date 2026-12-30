# Student 37: Transport Passes

Original supplied code retained under original/; the root Makefile selectively builds compatible original helpers.

## Backend files
- `bus.h` — public typed module declarations.
- `bus_core.c` — canonical integrated implementation.
- `bus_reports.c` — three report functions.
- `bus.sql` — MySQL table definitions owned by this module.
- `bus_sqlite.sql` — matching local test schema fragment.
- `bus_test.c` — module-specific assertions against the persisted fictional demo fixture.

Owned tables: routes, stops, trips, passes, pass_history.

Connections: 23 students and 40 complaints.

## Build and test
Always build from the project root using the common Makefile. Initialize using the root setup script because foreign keys span modules. After running the demo once on a fresh database, run `build/college_sqlite module-test 37` (or the MySQL executable with the same command). Tests exercise the module's persisted fixture and all three report queries; do not run them on real data.

No UI or duplicate standalone main is part of the integrated build.
