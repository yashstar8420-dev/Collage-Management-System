# Student 30: Examination Planning

Original supplied code retained under original/; the root Makefile selectively builds compatible original helpers.

## Backend files
- `exam.h` — public typed module declarations.
- `exam_core.c` — canonical integrated implementation.
- `exam_reports.c` — three report functions.
- `exam.sql` — MySQL table definitions owned by this module.
- `exam_sqlite.sql` — matching local test schema fragment.
- `exam_test.c` — module-specific assertions against the persisted fictional demo fixture.

Owned tables: exams, exam_rooms, candidates, roster_versions, roster_members.

Connections: 24 faculty, 29 attendance, 31 marks.

## Build and test
Always build from the project root using the common Makefile. Initialize using the root setup script because foreign keys span modules. After running the demo once on a fresh database, run `build/college_sqlite module-test 30` (or the MySQL executable with the same command). Tests exercise the module's persisted fixture and all three report queries; do not run them on real data.

No UI or duplicate standalone main is part of the integrated build.
