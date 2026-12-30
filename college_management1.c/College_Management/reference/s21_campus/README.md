# Student 21: Application and Integration

Generated module: no original ZIP was supplied for this ID.

## Backend files
- `campus.h` — public typed module declarations.
- `campus_core.c` — canonical integrated implementation.
- `campus_flow.c` — supplementary operations.
- `campus_reports.c` — three report functions.
- `campus.sql` — MySQL table definitions owned by this module.
- `campus_sqlite.sql` — matching local test schema fragment.
- `campus_test.c` — module-specific assertions against the persisted fictional demo fixture.

Owned tables: campus_pins, screen_log.

Connections: 21 navigation and module registry; 22 permission checks and 41 reports.

## Build and test
Always build from the project root using the common Makefile. Initialize using the root setup script because foreign keys span modules. After running the demo once on a fresh database, run `build/college_sqlite module-test 1` (or the MySQL executable with the same command). Tests exercise the module's persisted fixture and all three report queries; do not run them on real data.

No UI or duplicate standalone main is part of the integrated build.
