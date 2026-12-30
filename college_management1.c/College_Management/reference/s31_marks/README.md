# Student 31: Marks Management

Generated module: no original ZIP was supplied for this ID.

## Backend files
- `marks.h` — public typed module declarations.
- `marks_core.c` — canonical integrated implementation.
- `marks_reports.c` — three report functions.
- `marks.sql` — MySQL table definitions owned by this module.
- `marks_sqlite.sql` — matching local test schema fragment.
- `marks_test.c` — module-specific assertions against the persisted fictional demo fixture.

Owned tables: scores, score_edits.

Connections: 30 published exam candidates and 32 results.

## Build and test
Always build from the project root using the common Makefile. Initialize using the root setup script because foreign keys span modules. After running the demo once on a fresh database, run `build/college_sqlite module-test 31` (or the MySQL executable with the same command). Tests exercise the module's persisted fixture and all three report queries; do not run them on real data.

No UI or duplicate standalone main is part of the integrated build.
