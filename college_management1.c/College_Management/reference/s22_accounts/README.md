# Student 22: User Management

Original supplied code retained under original/; the root Makefile selectively builds compatible original helpers.

## Backend files
- `account.h` — public typed module declarations.
- `account_core.c` — canonical integrated implementation.
- `account_flow.c` — supplementary operations.
- `account_reports.c` — three report functions.
- `account.sql` — MySQL table definitions owned by this module.
- `account_sqlite.sql` — matching local test schema fragment.
- `account_test.c` — module-specific assertions against the persisted fictional demo fixture.

Owned tables: accounts, campus_rights, access_log.

Connections: 21 sessions, 23 students and 24 faculty.

## Build and test
Always build from the project root using the common Makefile. Initialize using the root setup script because foreign keys span modules. After running the demo once on a fresh database, run `build/college_sqlite module-test 22` (or the MySQL executable with the same command). Tests exercise the module's persisted fixture and all three report queries; do not run them on real data.

No UI or duplicate standalone main is part of the integrated build.
