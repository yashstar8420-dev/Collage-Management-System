Project Name: College Account Management System
Student / Roll ID: s_22 (replace with your name and roll number)

Files Included:
- account.h: Header file with structs, constants, and function declarations
- account.sql: SQL script to create the database and tables
- account_core.c: Core account logic
- account_data.c: Data handling functions
- account_db.c: MySQL database connection and queries
- account_flow.c: Main program flow and session handling
- account_forms.c: Input forms and validation
- account_reports.c: Reports and summaries
- account_rules.c: Business rules and checks
- account_test.c: Test routines
- account_ui.c: Console menu and user interface

Prerequisites & Setup:
1. Install a C compiler (such as GCC / MinGW) and MySQL Server.
2. Run account.sql in MySQL to set up the database.
3. Check database connection settings in account_db.c before compiling.

How to Compile and Run:
Compile the .c files with your C compiler and link the MySQL client library, then run the resulting executable.