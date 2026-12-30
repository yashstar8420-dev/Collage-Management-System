# VS Code terminal guide (Windows, all 21 modules)

## 1. Open the extracted project

Extract the ZIP. From VS Code use File → Open Folder and select the project root, not `reference` or an individual module folder. This gives the compiler access to all the linked modules and the shared SQL setup. The bundled `College_Management.code-workspace` points to the same root.

Expected root:

```text
College_Management_Backend/
  .vscode/                  VS Code build/run tasks
  reference/                All 21 canonical module folders, s21 through s41
  include/                  Shared headers / module umbrella
  src/                      Shared C code, DB and terminal menu
  sql/                      Complete shared database setup
  tests/                    Integrated test harness
  scripts/sources.txt       Explicit Windows GCC source manifest
  build.cmd                 Compile everything
  run-local.cmd             Build, initialize, run and view local demo
  run-mysql.cmd             Build and run MySQL lab
  College_Management.code-workspace
```

## 2. GCC setup

The VS Code C/C++ extension is recommended for editing, but does not install a compiler. Install a 64-bit MinGW-w64 GCC toolchain (for example the MSYS2 UCRT64 toolchain) and add its bin directory to Windows PATH. Reopen VS Code, then run:

```powershell
gcc --version
```

If it is not found, the Windows build script also checks the usual MSYS2 and MinGW locations. You can explicitly point to your compiler:

```powershell
$env:CMS_CC = "C:\msys64\ucrt64\bin\gcc.exe"
```

Use your actual installation path. Only one matching toolchain is needed. All modules compile together; do not use the VS Code Run Code button on a single legacy C file.

## 3. Fastest way to run (SQLite local demonstration)

```powershell
.\run-local.cmd
```

This is a real C application and real SQLite DB, not mocked output. It uses Windows' system SQLite library (`winsqlite3.dll`) when available. A separate SQLite installation, MySQL server and GNU Make are not required for this local Windows build. The executable is built locally using GCC; the full demo creates a fresh unique SQLite DB inside the `build` folder. The output identifies that DB. It never deletes existing databases.

If your Windows system DLL is unavailable or missing an API, install/copy a trusted matching-architecture SQLite runtime DLL and set its full path (do not use arbitrary third-party DLLs):

```powershell
$env:CMS_SQLITE_DLL = "C:\your-trusted-sqlite-folder\sqlite3.dll"
.\run-local.cmd
```

The demo prints 247 journey checks, then 105 module checks, then lets you browse the 21 modules. This is a text-only terminal menu, not the excluded graphical user interface. Run with `-NoMenu` if you only want an automated test run.

```powershell
.\run-local.cmd -NoMenu
.\run-local.cmd -Action Menu
.\run-local.cmd -Action Verify
.\run-local.cmd -Action Tests
```

The first command creates a new DB. The other three reuse the latest completed local demo. The script records its file path in `build\last-local-db.txt`. You can also compile and invoke the executable manually:

```powershell
.\build.cmd -Database Local
.\build\college_local.exe modules
$env:CMS_SQLITE_PATH = (Get-Content .\build\last-local-db.txt -TotalCount 1).Trim()
.\build\college_local.exe menu
.\build\college_local.exe report 28 1
.\build\college_local.exe summary DEMO-2030
.\build\college_local.exe module-test 28
```

The last-demo path exists only after a successful run. For a manual new database, use a fresh unused path, then run `init`, `demo`, `verify` and `module-test all` in that order. The menu reads reports and checks the demo fixture; it is not a full terminal editor for every CRUD operation. All business actions remain in the C API and the scripted journey.

## 4. Actual C + MySQL connection

The project specification targets MySQL. The local SQLite option is for easy terminal testing; it does not connect to a MySQL server.

Before running MySQL:

- Start a running local MySQL Server (or approved compatible MariaDB server).
- Ensure you have a matching C client development SDK: include directory containing `mysql.h`, import library (`libmysql.dll.a`, `libmysql.lib`, `libmariadb.dll.a`, or `libmariadb.lib`), and matching runtime DLL.
- GCC and connector must match architecture. Prefer a GCC-compatible import library; some Microsoft-format import libraries may require a matching SDK/toolchain.
- In MySQL Workbench or an authorized SQL client, create a fresh private lab database and restricted user. Do not use an existing college database. Example template:

```sql
CREATE DATABASE college_lab CHARACTER SET utf8mb4;
CREATE USER 'college_app'@'localhost' IDENTIFIED BY 'YOUR_UNIQUE_LOCAL_PASSWORD';
GRANT SELECT, INSERT, UPDATE, DELETE, CREATE, REFERENCES
  ON college_lab.* TO 'college_app'@'localhost';
```

Choose a unique local password and configure the MySQL account host to match your TCP connection. If the database or user already exists, use a separate empty lab (for example `college_lab_team_b`) instead of dropping it. The script does **not** install MySQL, create a privileged account, or delete existing data. A lab user must have schema-creation rights during setup.

Set the correct SDK location in the VS Code PowerShell terminal. Example (replace path with actual installation):

```powershell
$env:CMS_MYSQL_ROOT = "C:\Program Files\MySQL\MySQL Server 8.0"
$env:CMS_DB_HOST = "127.0.0.1"
$env:CMS_DB_PORT = "3306"
$env:CMS_DB_NAME = "college_lab"
$env:CMS_DB_USER = "college_app"
.\run-mysql.cmd
```

The launcher builds the MySQL-specific C executable, asks for the password without echoing it, then requests confirmation to populate the lab. Type DEMO only when connecting to a fresh, empty demo database. The server must already exist and the user must have the intended permissions. The password is not written to a file.

If automatic SDK discovery does not find your connector, set paths explicitly:

```powershell
$env:CMS_MYSQL_INCLUDE = "C:\your-connector\include"
$env:CMS_MYSQL_LIB = "C:\your-connector\lib\libmysql.dll.a"
$env:CMS_MYSQL_DLL_DIR = "C:\your-connector\bin"
.\build.cmd -Database MySQL
.\run-mysql.cmd
```

For MariaDB use the corresponding header directory and import-library path. The build copies the matching installed client DLL beside the executable when found. If the connector requires other DLLs, add its trusted runtime directory to PATH before starting VS Code.

Commands for the populated MySQL lab:

```powershell
.\run-mysql.cmd -Action Menu
.\run-mysql.cmd -Action Verify
.\run-mysql.cmd -Action Tests
```

## 5. Run via VS Code tasks

- **Ctrl+Shift+B** → College: Build (local SQLite)
- **Terminal → Run Task → College: Run fresh demo and terminal menu**
- **Terminal → Run Task → College: Reopen local terminal menu**
- **Terminal → Run Task → College: Run automated checks (fresh local database)**
- **Terminal → Run Task → College: Build (MySQL)**
- **Terminal → Run Task → College: Run MySQL demo (existing empty lab)**

The tasks use PowerShell with per-process script-policy bypass. They do not change the Windows global execution policy. The `.cmd` launcher does the same for convenience. Users whose school has an enforced script policy should ask their administrator rather than attempting to override it.

## 6. Troubleshooting

| Symptom | Fix |
|---|---|
| `gcc` is not recognized | Install MinGW-w64; use PATH or set CMS_CC to gcc.exe; restart VS Code. |
| Multiple definition of main or linker errors from legacy files | Build only with the included task or manifest; original ZIP files are retained for reference, not compiled wholesale. |
| `Cannot load system winsqlite3.dll` | Use a trusted matching SQLite runtime via CMS_SQLITE_DLL, or configure MySQL. |
| MySQL `mysql.h` not found | Install the C connector SDK and set CMS_MYSQL_INCLUDE to the exact header directory. |
| Cannot find import library / linker error | Match 64-bit GCC with its Connector/C import library, use CMS_MYSQL_LIB. |
| MySQL runtime DLL missing | Configure CMS_MYSQL_DLL_DIR and put the connector's runtime directory on PATH. |
| Access denied or connection refused | Start MySQL, use correct host/port/user/password and lab database privileges. |
| SQL file missing | Reopen the root folder; run commands in the directory containing sql/. |
| Demo requires fresh initialized lab | Do not drop existing data; use a new private lab database. |
| MySQL or SQLite demo checks fail | Read the first FAIL line, preserve the DB, and share the precise terminal output for troubleshooting. |

## 7. Verification and scope

The portable dynamic SQLite build compiled with GCC with warning flags, executed all 247 integration checks and 105 module-local checks, and the report menu was exercised through scripted terminal input. Live Windows PowerShell/MinGW-w64 and MySQL execution are not available in the build environment; both need confirmation on your machine. Existing requirements limitations are documented in scope-and-limitations.md, including the instructor's original student-authored line requirements. The terminal menu is for report browsing; the integration demo exercises business changes, and each module exposes its own C business API.
