# Student 40: Complaint Desk

Generated module: no original ZIP was supplied for this ID.

## Backend files
- `ticket.h` — public typed module declarations.
- `ticket_core.c` — canonical integrated implementation.
- `ticket_flow.c` — supplementary operations.
- `ticket_reports.c` — three report functions.
- `ticket.sql` — MySQL table definitions owned by this module.
- `ticket_sqlite.sql` — matching local test schema fragment.
- `ticket_test.c` — module-specific assertions against the persisted fictional demo fixture.

Owned tables: tickets, responses.

Connections: 23 students, 22 accounts, 36 beds and 37 trips.

## Build and test
Always build from the project root using the common Makefile. Initialize using the root setup script because foreign keys span modules. After running the demo once on a fresh database, run `build/college_sqlite module-test 40` (or the MySQL executable with the same command). Tests exercise the module's persisted fixture and all three report queries; do not run them on real data.

No UI or duplicate standalone main is part of the integrated build.
