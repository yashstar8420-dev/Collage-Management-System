FACULTY MANAGEMENT MODULE (s24_faculty)
========================================

Developer: Mansi Parmar
Roll No: 16
Language: C
Database: MySQL 8.0
Compiler: GCC (64-bit)
Interface: Command Line Interface (CLI)

FEATURES
--------
1. Faculty appointment, profile updates, and department transfers
2. Weekly teaching hour limit enforcement and course allocations
3. Unavailable date / leave logging and schedule availability checks
4. Assignment reallocation, unallocation, and store integrity recovery
5. Workload, leave, department, and term-to-term comparison reports
6. Flat-file and CSV persistence alongside live MySQL 8.0 synchronization

DATA STRUCTURES
---------------
1. Structured arrays for faculty members, teaching assignments, and leave logs
2. Capacity and term-hour calculation helpers for workload tracking

REPORTS
-------
1. Faculty Workload Summary & Term Comparison
2. Unavailability & Leave Summary (by department and date)
3. Department Distribution, Over-Capacity & Under-Capacity Reports

EXECUTION
---------
1. Install MySQL Server 8.0 and 64-bit GCC.
2. Execute faculty.sql in MySQL to set up the database schema.
3. Keep libmysql.dll in the same folder as faculty_test.exe.
4. Open PowerShell in the project directory.
5. Run the test binary or recompile with GCC:

   .\faculty_test.exe

   or

   gcc -Wall -Wextra -Wno-unused-function `
     faculty_data.c faculty_rules.c `
     faculty_core.c faculty_flow.c `
     faculty_db.c faculty_ui.c `
     faculty_forms.c faculty_reports.c `
     faculty_test.c `
     -I"C:\Program Files\MySQL\MySQL Server 8.0\include" `
     -L"C:\Program Files\MySQL\MySQL Server 8.0\lib" `
     -lmysql -o faculty_test.exe

6. Enter the MySQL root password when prompted (or press Enter to skip live MySQL).

TESTING
-------
112 / 112 test checks passed, including flat-file/CSV and live MySQL integration.

INTEGRATION NOTES
-----------------
faculty_test.c exercises validation, core actions, flow, UI/forms/reports, and MySQL.
college_s24_faculty is the target MySQL database.
libmysql.dll is included alongside faculty_test.exe for Windows execution.
The current implementation uses a console interface, not a graphical interface.
