# Student 35: Library Circulation

Generated module: no original ZIP was supplied for this ID.

## Backend files
- `library.h` — public typed module declarations.
- `library_core.c` — canonical integrated implementation.
- `library_reports.c` — three report functions.
- `library.sql` — MySQL table definitions owned by this module.
- `library_sqlite.sql` — matching local test schema fragment.
- `library_test.c` — module-specific assertions against the persisted fictional demo fixture.

Owned tables: books, copies, loans, holds.

Connections: 23 membership and separate fine statement.

## Build and test
Always build from the project root using the common Makefile. Initialize using the root setup script because foreign keys span modules. After running the demo once on a fresh database, run `build/college_sqlite module-test 35` (or the MySQL executable with the same command). Tests exercise the module's persisted fixture and all three report queries; do not run them on real data.

No UI or duplicate standalone main is part of the integrated build.
