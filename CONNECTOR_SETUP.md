# Connector setup (MariaDB Connector/C, works with MySQL Server)

MySQL Server + Workbench do NOT give MinGW a usable C library. This package does.

## 1. Check your environment (VS Code terminal)
    gcc --version
    gcc -dumpmachine
    where gcc
Path containing `ucrt64` = use the commands below. `mingw64` = see the note at the end.

## 2. Install (in the "MSYS2 UCRT64" terminal)
    pacman -S mingw-w64-ucrt-x86_64-libmariadbclient mingw-w64-ucrt-x86_64-pkgconf make

- libmariadbclient: lets C talk to MySQL
- pkgconf: tells gcc where the library is
- make: builds using the Makefile

MINGW64 users: replace `ucrt-x86_64` with `x86_64`.

## 3. Verify
    pkg-config --cflags --libs libmariadb

## 4. Create the database
In MySQL Workbench open and run `sql/database.sql`, then `sql/sample_data.sql` (once).
Check the service is running: Win+R > services.msc > MySQL80 (or MySQL84).

## 5. Build and run (MSYS2 UCRT64 terminal, inside the project folder)
    make
    ./finance.exe

Without make:

    gcc -Wall -Wextra -std=c11 *.c -o finance.exe $(pkg-config --cflags --libs libmariadb)

The `$( )` form needs the MSYS2 terminal, not PowerShell. Run from the project folder so CSV files go into reports/.

Login defaults to user `root`. To change: `export PFM_DB_USER=yourname`.

## Errors
| Message | Fix |
|---|---|
| mysql.h: No such file | Step 2 not done, or wrong terminal |
| Plugin caching_sha2_password could not be loaded | `export MARIADB_PLUGIN_DIR=/ucrt64/lib/mariadb/plugin` (if it still fails, send me the full error) |
| Access denied | Wrong user or password |
| Can't connect (10061) | MySQL service is stopped |
| Unknown database | Run database.sql |
| Password prompt hangs in Git Bash style terminal | Use `export PFM_DB_PASS=...` for that session, or run from Windows Terminal |
