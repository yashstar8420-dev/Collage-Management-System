# Student 33: Fee Ledger

Original supplied code retained under original/; the root Makefile selectively builds compatible original helpers.

## Backend files
- `fees.h` — public typed module declarations.
- `fees_core.c` — canonical integrated implementation.
- `fees_flow.c` — supplementary operations.
- `fees_reports.c` — three report functions.
- `fees.sql` — MySQL table definitions owned by this module.
- `fees_sqlite.sql` — matching local test schema fragment.
- `fees_test.c` — module-specific assertions against the persisted fictional demo fixture.

Owned tables: assessments, instalments, fee_entries.

Connections: 28 registrations and 34 scholarship credit.

## Build and test
Always build from the project root using the common Makefile. Initialize using the root setup script because foreign keys span modules. After running the demo once on a fresh database, run `build/college_sqlite module-test 33` (or the MySQL executable with the same command). Tests exercise the module's persisted fixture and all three report queries; do not run them on real data.

No UI or duplicate standalone main is part of the integrated build.
