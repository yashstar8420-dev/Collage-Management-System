# College Management System — Team B backend (21 module folders)
C11 / MySQL / no graphical UI. A single backend project covering 21 modules, numbered 1–21.

This package integrates the ten supplied module submissions into a consistent lab schema and adds the eleven missing modules. All business operations are exposed in the individual module headers; `include/college.h` includes all 21 public headers. The only executable entry point is a command-line test/administration driver; no UI application or interactive menus are included.

## VS Code on Windows — first run

Open the extracted root folder (or `College_Management.code-workspace`) in VS Code, open Terminal → New Terminal and run:

```powershell
gcc --version
.\run-local.cmd
```

This builds all 21 modules with GCC, uses the available Windows SQLite runtime, creates a fresh demo database and opens a terminal-only menu. No GUI is added. To use a live MySQL server instead, configure its C client SDK and private lab connection as described in `docs/VS_CODE_WINDOWS.md`, then run `.\run-mysql.cmd`.

Press Ctrl+Shift+B to compile or use Terminal → Run Task → College: Run fresh demo and terminal menu. See `START_HERE.md` for complete first-run steps.

## Quick start (MySQL — intended database)
Use an **empty, disposable** `college_lab` database. Do not run this against a real college database or any existing standalone student schema. Install GCC, GNU Make and MySQL Connector/C or MariaDB Connector/C client development headers and libraries.

1. Create a new database and lab-scoped user in MySQL, as a database administrator (choose a unique password; never commit it):
   ```sql
   CREATE DATABASE college_lab CHARACTER SET utf8mb4;
   CREATE USER 'college_app'@'localhost' IDENTIFIED BY 'CHANGE_TO_A_STRONG_LOCAL_PASSWORD';
   GRANT SELECT, INSERT, UPDATE, DELETE, CREATE, REFERENCES
     ON college_lab.* TO 'college_app'@'localhost';
   ```
   If connecting over TCP or from a separate container, configure the account host appropriately. For a normal deployed runtime after schema initialization, remove unnecessary schema privileges.
2. From this project's root, compile:
   ```sh
   make mysql
   ```
   For MariaDB systems with `mariadb_config` rather than `mysql_config`, use `make mysql MYSQL_CONFIG=mariadb_config`. Alternatively supply `MYSQL_CFLAGS` and `MYSQL_LIBS` explicitly.
3. Supply connection settings through environment variables (the password is never stored in the integrated project):
   ```sh
   export CMS_DB_HOST=127.0.0.1
   export CMS_DB_PORT=3306
   export CMS_DB_NAME=college_lab
   export CMS_DB_USER=college_app
   export CMS_DB_PASSWORD='YOUR_LOCAL_PASSWORD'
   ./build/college_mysql init
   ./build/college_mysql demo
   ./build/college_mysql verify
   ./build/college_mysql module-test all
   ```
   The init command creates tables and inserts the demo account and permission grid. The demo requires an empty initialized lab and refuses to run twice. Verify starts a new process and checks persistent data.
4. Examples: `./build/college_mysql summary DEMO-2030`, `./build/college_mysql report 29 1`, `./build/college_mysql report 33 2`.
   Reports are tab-separated rows; the SELECT columns are in `src/reports.c`.

### Windows (PowerShell + MinGW GCC)
Install a matching 64-bit Connector/C SDK and runtime and put its DLL directory on PATH. From Git Bash/MSYS2, use:
```sh
make mysql MYSQL_CFLAGS="-IC:/path/to/connector/include" MYSQL_LIBS="-LC:/path/to/connector/lib -lmysql"
```
Use the actual import-library name (`-lmariadb` for MariaDB) for your installation. In PowerShell:
```powershell
$env:CMS_DB_HOST = "127.0.0.1"
$env:CMS_DB_PORT = "3306"
$env:CMS_DB_NAME = "college_lab"
$env:CMS_DB_USER = "college_app"
$env:CMS_DB_PASSWORD = "YOUR_LOCAL_PASSWORD"
.\build\college_mysql.exe init
.\build\college_mysql.exe demo
.\build\college_mysql.exe verify
```
Do not run the old Windows EXEs or standalone test mains from the uploaded submissions. Prebuilt binaries are not distributed.

### Optional Docker MySQL lab
If Docker Compose is installed, copy `.env.example` to `.env`, replace both password placeholders locally, then run:
```sh
docker compose up -d db
docker compose run --rm --build backend init
docker compose run --rm backend demo
docker compose run --rm backend verify
docker compose run --rm backend module-test all
```
The database volume is persistent. Use a fresh, separate Compose project for repeated demonstrations; never delete a database volume containing needed data.

## Quick start (tested SQLite adapter, no server required)
SQLite is provided only as a portable local test option; MySQL remains the target.
```sh
make sqlite
make test
```
If the system has only the SQLite runtime library (as in the generation environment), use:
```sh
make test SQLITE_LIBS="-l:libsqlite3.so.0"
```
The automated test uses a temporary DB and removes it afterward. To keep a fictional demonstration DB:
```sh
export CMS_SQLITE_PATH=demo.db
./build/college_sqlite init
./build/college_sqlite demo
./build/college_sqlite verify
./build/college_sqlite module-test all
```

## Project layout
- `reference/s21_campus/` through `reference/s41_summary/`: **all 21 canonical, integrated modules**, numbered to match the original assignment. Each folder has its own public C header, core implementation, reports, module test, MySQL table-definition fragment, SQLite fragment and README. Supplementary flow and adapter files are located with their owners.
- `include/college.h`: umbrella typed API; `include/college_types.h` and `include/db.h`: shared data types, DB interface and status codes.
- `src/db.c`: one connection, parameterized SQL, row conversion and shared transaction management.
- `src/`: shared main, connection, common helpers, report dispatcher, terminal menu and dynamic SQLite loader. Supplementary flow implementations live in their appropriate module folders.
- `sql/setup.sql`: 63 MySQL tables, in dependency order. `sql/setup_sqlite.sql`: equivalent test schema. `sql/seed.sql`: bootstrap demo account and role rights for a fresh MySQL lab if using SQL manually.
- `tests/journey.c`: executable integration and boundary scenarios. The 21 module-local test files are dispatched by `tests/module_runner.c` after the fixture is persisted. `tests/run.sh`: reproducible temporary SQLite test. `docs/test-evidence.txt`: actual run log.
- `reference/sXX_module/original/`: preserved non-UI source snapshots for the 10 uploaded modules only. The other 11 are generated integrated modules. Selected compatible original C helpers are compiled via the manifest. Do not execute the original legacy SQL or compile all original translation units indiscriminately.
- `Makefile`: explicit list of production translation units plus the headless integration driver. No duplicate main functions or GUI source.
- `docs/integration.md`: module ownership, handoff flow and API conventions. `docs/scope-and-limitations.md`: coverage and work remaining before individual coursework sign-off.

## Folder organization

All 21 folders are under `reference/`, as requested. Despite the directory name, these are active modules used by the shared build. See `docs/module-layout.txt` for the exact inventory. The per-module SQL fragments are ownership views generated from the canonical schema; initialize from `sql/setup.sql` or `sql/setup_sqlite.sql`, not from alphabetical module order, because the foreign keys connect across modules.

Run a single module check after the demo with `./build/college_sqlite module-test 28` or all modules with `./build/college_sqlite module-test all`. Replace the executable with the MySQL version after configuring its connection.

## Architecture
All modules use the same database IDs. MySQL prepared statements bind arguments instead of concatenating user-controlled strings. The writer transaction uses a singleton guard row with `SELECT ... FOR UPDATE` to serialize related updates at lab scale. SQLite uses `BEGIN IMMEDIATE`. Transactions commit only for OK/WAITING/REVIEW; errors roll back. Money values use signed 64-bit integer paise (100 paise = 1 rupee). This deliberately differs from the PDF's suggested DECIMAL money columns but avoids floating-point rounding; format as rupees at the presentation boundary.

`Campus` has a demo account/session and bounded navigation stack. `account_permit` checks permissions and target student ID; services are trusted in-process operations. Future UI/API adapters must enforce authentication and invoke permission checks before calling services. CLI is a local lab/testing tool, not an authenticated network server. Never expose its SQL/report access publicly.

## Validation status
- VS Code terminal workflow: Windows launch scripts and tasks included; portable dynamic SQLite loader and terminal menu tested on Linux. Windows-specific PowerShell and MinGW execution not tested here.
- SQLite: compiled with GCC C11, no compiler warnings; **247 integration checks plus 105 additional module-specific checks passed** (five checks per module, including its three report queries). All 21 module suites passed. The 247-check journey exercises mutation, conflict and rollback paths.
- Restart: persisted confirmed registration = 1; attendance = 3/4 (75%); assessed = ₹1,000; credit = ₹200; collected = ₹800; outstanding = ₹0.
- MySQL: adapter and schema are included, but this workspace had no MySQL server or MySQL development headers. Its compilation and live integration remain to be run on the target PC.
- No GUI supplied, per the request. The project is a functional integrated backend baseline, not a claim that all PDF coursework deliverables, per-author data structure requirements or line-count quotas have been completed.
