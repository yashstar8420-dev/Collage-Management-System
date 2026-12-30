# Open and run in VS Code (Windows)

1. Extract the ZIP using **Extract All**. Do not open source files directly inside the compressed ZIP.
2. Start Visual Studio Code. Choose **File → Open Folder** and select the extracted `College_Management_Backend` folder containing this file and the `reference`, `src`, `sql` and `.vscode` folders. Alternatively open `College_Management.code-workspace`.
3. Install the VS Code **C/C++** extension if you want IntelliSense. Install a separate 64-bit GCC (MinGW-w64) compiler and put its bin directory on PATH; the extension alone is not a C compiler.
4. Select **Terminal → New Terminal**. On Windows, use the PowerShell terminal.
5. Check GCC:

   ```powershell
   gcc --version
   ```

6. Run the project:

   ```powershell
   .\run-local.cmd
   ```

   The launcher compiles all 21 module folders to `build\college_local.exe`, creates a fresh fictional SQLite database, initializes all 63 tables, runs the end-to-end demo and 21 module test suites, and opens the **terminal menu**. It does not require a running MySQL server. If the runtime SQLite DLL is unavailable, follow the troubleshooting guide.

7. At the menu, enter a module number (1–21), then select report 1, 2 or 3. Enter 0 to go back, S for a summary, T for module tests, or Q to exit.
8. Reopen the same completed demo database later:

   ```powershell
   .\run-local.cmd -Action Menu
   ```

## VS Code task alternative

Press **Ctrl+Shift+B** to build all modules. To build and run, open **Terminal → Run Task**, and choose **College: Run fresh demo and terminal menu**.

For the actual **MySQL** backend rather than the SQLite test database, see [docs/VS_CODE_WINDOWS.md](docs/VS_CODE_WINDOWS.md). Keep all 21 module folders in this single workspace and never compile only the currently open C file. No graphical UI is needed.

Validation: the C code, run flow, all 247 integration checks, all 105 module-specific checks and the text-only report menu were exercised on Linux with a dynamically loaded local SQLite library. The Windows launcher and live MySQL connection must be verified on the target laptop. No Windows executable is bundled; GCC builds it locally.
