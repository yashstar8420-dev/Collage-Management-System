COURSE CATALOGUE - FINAL BACKEND PACKAGE

1. Copy these files into:
   D:\s26_Course_catalogue

2. Keep your existing database and MySQL user. Do not rerun course.sql
   if the tables already exist, unless you have checked the schema first.
   If you need initial setup, open course.sql in MySQL Workbench and execute it
   against college_management_db.

3. In PowerShell, set the database password for this terminal session:
   $env:COURSE_DB_PASSWORD="YOUR_DATABASE_PASSWORD"

   Do not put your database password into source code.

4. Compile from the project folder:
   & 'C:/msys64/ucrt64/bin/gcc.exe' course_test.c course_data.c course_rules.c course_reports.c course_core.c course_flow.c course_db.c -o course_test.exe -I'C:/msys64/ucrt64/include/mariadb' -L'C:/msys64/ucrt64/lib' -lmariadb

5. Run:
   .\course_test.exe

IMPORTANT NOTES
- The program connects to localhost, port 3307, database college_management_db,
  user course_app.
- The Department module uses SQLite in the header you supplied. This package
  does not directly link that separate SQLite database. The existing flow
  interface receives department_active from its caller.
- Registration-count retrieval, waiting-list notification, and registration-time
  fee snapshots are not integrated because the Registration module header was
  intentionally deferred.
- The in-memory implementation supports up to 100 courses and 100 offerings.
- The test program inserts a new test course and offering each time it runs.
  These are real database records; repeated runs will add more test records.
- For shared projects, confirm department_id=1 is a valid active department
  before running the test.
