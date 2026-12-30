# Student 36: Hostel Accommodation

Generated module: no original ZIP was supplied for this ID.

## Backend files
- `hostel.h` — public typed module declarations.
- `hostel_core.c` — canonical integrated implementation.
- `hostel_reports.c` — three report functions.
- `hostel.sql` — MySQL table definitions owned by this module.
- `hostel_sqlite.sql` — matching local test schema fragment.
- `hostel_test.c` — module-specific assertions against the persisted fictional demo fixture.

Owned tables: hostel_beds, stays, inspections.

Connections: 23 students and 40 complaints.

## Build and test
Always build from the project root using the common Makefile. Initialize using the root setup script because foreign keys span modules. After running the demo once on a fresh database, run `build/college_sqlite module-test 36` (or the MySQL executable with the same command). Tests exercise the module's persisted fixture and all three report queries; do not run them on real data.

No UI or duplicate standalone main is part of the integrated build.
