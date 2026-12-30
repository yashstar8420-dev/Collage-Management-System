CAMPUS TRANSPORT - modern GUI
Copy these four files into D:\s37_bus. Existing Stage 5 files are required.
Run stage5_setup.sql in Workbench if not already done (if view already exists, do not recreate it unnecessarily). No new SQL changes.
In VS Code CMD: cd /d D:\s37_bus
build_modern.bat
Set BUS_DB_USER and BUS_DB_PASSWORD in the same CMD using your working credentials.
run_modern.bat
Dashboard counts live routes, trips, confirmed passes and waiting requests; table shows seat usage. Click Dashboard to refresh. Sidebar contains all 19 Stage 5 actions. Seat colors: green available, red occupied, blue selected. Load trip before selecting. Reports use native list view with horizontal scrolling. Maximize if needed. Existing executables are unchanged. Stage 5 backend and demo integration limitations remain. Windows build and live database testing required.
