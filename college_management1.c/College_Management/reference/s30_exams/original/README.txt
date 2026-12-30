STUDENT 30 – EXAMINATION PLANNING MODULE
========================================

Developer: Omkar Gadekar
Team: B
Language: C
Database: MySQL
Compiler: GCC (64-bit)
Interface: Command Line Interface (CLI)

FEATURES
--------
1. Examination creation and scheduling
2. Room and invigilator allocation
3. Room, faculty and student conflict detection
4. Attendance-based eligibility calculation
5. Roll-number-based seat allocation
6. Examination roster publication
7. Rescheduling with roster version history

DATA STRUCTURES
---------------
1. Two-dimensional room-by-slot array
2. Circular queue for unassigned candidates

REPORTS
-------
1. Eligibility Report
2. Seat Shortfall Report
3. Invigilator Conflict Report

EXECUTION
---------
1. Install MySQL Server and 64-bit GCC.
2. Execute exam.sql in MySQL Workbench.
3. Configure the local exam_app database account.
4. Open PowerShell in the project directory.
5. Execute:

   powershell -ExecutionPolicy Bypass -File .\build_exam.ps1

6. Enter the database password when prompted.

TESTING
-------
246 test checks passed across development test runs.

INTEGRATION NOTES
-----------------
exam_main.c is for standalone execution only.
exam_show() is the module entry point for integration.
exam_dev_db is the local development database.
Attendance and faculty availability use development tables pending team integration.
The current implementation uses a terminal menu, not a graphical interface.