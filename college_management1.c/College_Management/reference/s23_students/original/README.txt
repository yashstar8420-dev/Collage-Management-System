
STUDENT 23 - STUDENT RECORDS MODULE
===================================

Developer: Aishwarya
Team: B
Language: C
Database: MySQL (college_lab)
Compiler: GCC (64-bit)
Interface: Command Line Interface (CLI)

FEATURES
--------
1. Idempotent admission application to student conversion
2. Duplicate-safe student search and directory filtering
3. Phone, email, name, and status transition validation rules
4. Archival blocking when active course enrolments exist (Module 28)
5. Profile editing with undoable staging and edit history logging
6. Cross-module student summary (enrolments from Module 28, fees from Module 33)

DATA STRUCTURES
---------------
1. Sorted linked list (StudentNode) for ordered search results
2. Stack (EditStack) for staging and undoing unsaved profile edits

REPORTS
-------
1. Cohort Size Report
2. Paused Students Report
3. Missing Contacts Report

EXECUTION
---------
1. Install MySQL Server and 64-bit GCC
2. Run student.sql in the college_lab database to create required tables
3. Compile all .c files with -I pointing to MySQL include folder and -lmysql
4. For standalone testing, include student_test.c and run .\student_test.exe
5. For team integration, exclude student_test.c to avoid duplicate main()
