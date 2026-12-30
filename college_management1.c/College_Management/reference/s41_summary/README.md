# Student 41: College Reports

Generated module: no original ZIP was supplied for this ID.

## Backend files
- `summary.h` — public typed module declarations.
- `summary_core.c` — canonical integrated implementation.
- `summary_reports.c` — three report functions.
- `summary.sql` — MySQL table definitions owned by this module.
- `summary_sqlite.sql` — matching local test schema fragment.
- `summary_test.c` — module-specific assertions against the persisted fictional demo fixture.

Owned tables: campus_presets, campus_runs.

Connections: 21–40 read-only aggregate reports.

## Build and test
Always build from the project root using the common Makefile. Initialize using the root setup script because foreign keys span modules. After running the demo once on a fresh database, run `build/college_sqlite module-test 21` (or the MySQL executable with the same command). Tests exercise the module's persisted fixture and all three report queries; do not run them on real data.

No UI or duplicate standalone main is part of the integrated build.
