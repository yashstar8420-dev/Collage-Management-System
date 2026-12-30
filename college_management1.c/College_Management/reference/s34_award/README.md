# Student 34: Scholarships

Generated module: no original ZIP was supplied for this ID.

## Backend files
- `award.h` — public typed module declarations.
- `award_core.c` — canonical integrated implementation.
- `award_reports.c` — three report functions.
- `award.sql` — MySQL table definitions owned by this module.
- `award_sqlite.sql` — matching local test schema fragment.
- `award_test.c` — module-specific assertions against the persisted fictional demo fixture.

Owned tables: schemes, awards.

Connections: 32 published results, 33 fee credits.

## Build and test
Always build from the project root using the common Makefile. Initialize using the root setup script because foreign keys span modules. After running the demo once on a fresh database, run `build/college_sqlite module-test 34` (or the MySQL executable with the same command). Tests exercise the module's persisted fixture and all three report queries; do not run them on real data.

No UI or duplicate standalone main is part of the integrated build.
