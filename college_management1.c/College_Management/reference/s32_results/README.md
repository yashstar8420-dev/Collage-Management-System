# Student 32: Results and Rankings

Generated module: no original ZIP was supplied for this ID.

## Backend files
- `result.h` — public typed module declarations.
- `result_core.c` — canonical integrated implementation.
- `result_reports.c` — three report functions.
- `result.sql` — MySQL table definitions owned by this module.
- `result_sqlite.sql` — matching local test schema fragment.
- `result_test.c` — module-specific assertions against the persisted fictional demo fixture.

Owned tables: grade_bands, results.

Connections: 30 exam maxima, 31 marks, 34 award and 38 career.

## Build and test
Always build from the project root using the common Makefile. Initialize using the root setup script because foreign keys span modules. After running the demo once on a fresh database, run `build/college_sqlite module-test 32` (or the MySQL executable with the same command). Tests exercise the module's persisted fixture and all three report queries; do not run them on real data.

No UI or duplicate standalone main is part of the integrated build.
