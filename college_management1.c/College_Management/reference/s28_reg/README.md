# Student 28: Course Registration

Generated module: no original ZIP was supplied for this ID.

## Backend files
- `reg.h` — public typed module declarations.
- `reg_core.c` — canonical integrated implementation.
- `reg_flow.c` — supplementary operations.
- `reg_reports.c` — three report functions.
- `reg.sql` — MySQL table definitions owned by this module.
- `reg_sqlite.sql` — matching local test schema fragment.
- `reg_test.c` — module-specific assertions against the persisted fictional demo fixture.

Owned tables: registrations, reg_events.

Connections: 23 student, 26 offering, 29 attendance, 33 fee assessment.

## Build and test
Always build from the project root using the common Makefile. Initialize using the root setup script because foreign keys span modules. After running the demo once on a fresh database, run `build/college_sqlite module-test 28` (or the MySQL executable with the same command). Tests exercise the module's persisted fixture and all three report queries; do not run them on real data.

No UI or duplicate standalone main is part of the integrated build.
