# Student 39: Campus Events

Generated module: no original ZIP was supplied for this ID.

## Backend files
- `event.h` — public typed module declarations.
- `event_core.c` — canonical integrated implementation.
- `event_flow.c` — supplementary operations.
- `event_reports.c` — three report functions.
- `event.sql` — MySQL table definitions owned by this module.
- `event_sqlite.sql` — matching local test schema fragment.
- `event_test.c` — module-specific assertions against the persisted fictional demo fixture.

Owned tables: events, participants.

Connections: 23 students and 24 faculty.

## Build and test
Always build from the project root using the common Makefile. Initialize using the root setup script because foreign keys span modules. After running the demo once on a fresh database, run `build/college_sqlite module-test 39` (or the MySQL executable with the same command). Tests exercise the module's persisted fixture and all three report queries; do not run them on real data.

No UI or duplicate standalone main is part of the integrated build.
