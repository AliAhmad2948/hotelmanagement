# Harborview Hotel Management System

A simple, beginner-friendly **Hotel Management System** built with:

- **Backend:** C++ (`backend/database.h`, `backend/database.cpp`, `backend/main.cpp`) compiled to Apache CGI (`backend/hotel.cgi`)
- **Database:** MySQL / MariaDB (`hotel_management` on port `3306`) — inspectable via **phpMyAdmin**
- **Frontend:** Plain HTML, CSS, and JavaScript (`frontend/index.html`, `frontend/style.css`, `frontend/script.js`)

---

## Quick Start (One Command)

1. Open the `hotel-management` folder in **VS Code**.
2. Open the VS Code terminal (``Ctrl + ` ``).
3. Run:

```bat
.\run.bat
```

Your browser will automatically open **http://localhost/hotel-management/**!

### What `run.bat` Automates For You
1. Checks that XAMPP Apache (`C:\xampp`) and `libmariadb.dll` exist.
2. Recompiles `backend\hotel.cgi` using `build.bat` automatically **only if** it is missing or older than your C++ source files.
3. Copies `frontend\*` to `C:\xampp\htdocs\hotel-management\`.
4. Copies `backend\hotel.cgi` and `libmariadb.dll` to `C:\xampp\cgi-bin\`.
5. Automatically enables `LoadModule cgi_module modules/mod_cgi.so` in `C:\xampp\apache\conf\httpd.conf` if it is commented out (saving a backup as `httpd.conf.bak` first), and checks Apache syntax with `httpd.exe -t`.
6. Checks port **3306** — if a database server is already running, it reuses it (never starts a second database server). If port 3306 is stopped, it starts whichever local MariaDB server holds `hotel_management` (XAMPP MariaDB or the Windows `MariaDB` service).
7. Starts XAMPP Apache (or restarts it if CGI was just enabled).
8. Calls `http://127.0.0.1/cgi-bin/hotel.cgi?action=dashboard` to confirm the C++ backend connects to `hotel_management` and returns valid JSON.
9. Opens **http://localhost/hotel-management/** in your default browser.

---

## Useful URLs
- **Hotel Website:** http://localhost/hotel-management/
- **phpMyAdmin (Database Inspector):** http://localhost/phpmyadmin/
- **Direct C++ CGI Test:** http://localhost/cgi-bin/hotel.cgi?action=dashboard

---

## Manual Build Only (Optional)
If you edit C++ files and only want to test compilation:

```bat
.\build.bat
```

*(Note: `run.bat` automatically runs `build.bat` whenever any file in `backend\` is newer than `backend\hotel.cgi`.)*

---

## Database Setup (Only Needed on a Fresh Machine)
Your existing `hotel_management` database is **never deleted or recreated** by `run.bat`. If you ever move this project to a new PC:
1. Open `http://localhost/phpmyadmin`.
2. Import `database/schema.sql`.
3. Import `database/sample_data.sql`.

---

## Project Folder Structure

```text
hotel-management/
├── frontend/
│   ├── index.html                  # 5 modules: Dashboard, Rooms, Customers, Bookings, Billing
│   ├── style.css                   # Clean cream, dark navy & gold styling
│   └── script.js                   # Basic JavaScript calling /cgi-bin/hotel.cgi
├── backend/
│   ├── database.h                  # Room, Customer, Booking, Payment, DashboardCounts, Database classes
│   ├── database.cpp                # Simple MySQL/MariaDB queries
│   ├── main.cpp                    # Apache CGI request/response handler
│   └── hotel.cgi                   # Compiled C++ CGI executable
├── database/
│   ├── schema.sql                  # Creates hotel_management DB and 4 tables
│   └── sample_data.sql             # Sample rooms, customers, bookings, and payments
├── docs/
│   ├── project_documentation.html  # Editable source for the project report PDF
│   └── PROJECT_DOCUMENTATION.pdf   # Full university project documentation & viva Q&As
├── build.bat                       # Compiles C++ backend into backend\hotel.cgi
├── run.bat                         # One-click build, deploy, start, verify & open launcher
└── README.md                       # This file
```

---

## Important Note About MariaDB 13.1 vs XAMPP MariaDB
This PC currently has **two** MariaDB installations configured for port `3306`:
- **XAMPP MariaDB (`C:\xampp\mysql\`, MariaDB 10.11.20)** — currently holds the `hotel_management` database (`C:\xampp\mysql\data\hotel_management`).
- **Windows Service `MariaDB` (`C:\Program Files\MariaDB 13.1`)** — provides the C headers/libraries (`mysql.h`, `libmariadb.lib`, `libmariadb.dll`) used by `build.bat`, and does not currently have a copy of `hotel_management` in its own data folder.

Because both use port `3306`, only **one** can run at a time. `run.bat` respects whichever database server is already running on port `3306` and never starts a second one.

---

## Troubleshooting
- **Database connection failed:** Check that `DB_USER`, `DB_PASS`, and `DB_PORT` in `backend/database.h` match your active MariaDB server on port `3306`, and confirm `hotel_management` appears in phpMyAdmin.
- **Apache failed to start:** Check `C:\xampp\apache\logs\error.log` or make sure nothing else is blocking port `80`.
- **CGI error (HTTP 500):** Check `C:\xampp\apache\logs\error.log` and confirm both `hotel.cgi` and `libmariadb.dll` are inside `C:\xampp\cgi-bin\`.
- **Permission error starting `MariaDB` service:** Run the VS Code terminal as Administrator, or start MariaDB from XAMPP Control Panel / Windows Services.
