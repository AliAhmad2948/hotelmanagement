@echo off
setlocal EnableExtensions
cd /d "%~dp0"

REM =====================================================================
REM Harborview Hotel Management System - One-Click Launcher (run.bat)
REM
REM What this script does:
REM   1. Checks XAMPP (Apache) and MariaDB installations.
REM   2. Compiles backend\hotel.cgi via build.bat if missing or outdated.
REM   3. Copies frontend\* to C:\xampp\htdocs\hotel-management\.
REM   4. Copies backend\hotel.cgi and libmariadb.dll to C:\xampp\cgi-bin\.
REM   5. Enables Apache CGI (mod_cgi.so) in httpd.conf if commented out.
REM   6. Starts MariaDB ONLY if port 3306 is not already running
REM      (prefers the server containing hotel_management; never starts two).
REM   7. Starts or restarts XAMPP Apache so CGI changes take effect.
REM   8. Verifies C++ CGI -> MariaDB (hotel_management) connection.
REM   9. Opens http://localhost/hotel-management/ in your browser.
REM =====================================================================

set "PROJECT_DIR=%~dp0"
if "%PROJECT_DIR:~-1%"=="\" set "PROJECT_DIR=%PROJECT_DIR:~0,-1%"

set "XAMPP_DIR=C:\xampp"
set "APACHE_EXE=%XAMPP_DIR%\apache\bin\httpd.exe"
set "HTTPD_CONF=%XAMPP_DIR%\apache\conf\httpd.conf"
set "CGI_DIR=%XAMPP_DIR%\cgi-bin"
set "HTDOCS_APP=%XAMPP_DIR%\htdocs\hotel-management"
set "MARIADB_DIR=C:\Program Files\MariaDB 13.1"
set "MARIADB_DLL=%MARIADB_DIR%\lib\libmariadb.dll"
set "APP_URL=http://localhost/hotel-management/"
set "CGI_TEST_URL=http://127.0.0.1/cgi-bin/hotel.cgi?action=dashboard"
set "PMA_URL=http://localhost/phpmyadmin/"
set "APACHE_NEED_RESTART=0"

echo.
echo ========================================================
echo   Harborview Hotel Management System - Starting...
echo ========================================================
echo.

REM --- Step 1: Check required folders and files ---
if not exist "%APACHE_EXE%" (
    echo [ERROR] XAMPP Apache was not found at: %APACHE_EXE%
    echo Please make sure XAMPP is installed at C:\xampp.
    goto :fail
)
if not exist "%HTTPD_CONF%" (
    echo [ERROR] Apache config file was not found at: %HTTPD_CONF%
    goto :fail
)
if not exist "%CGI_DIR%" (
    mkdir "%CGI_DIR%"
)
if not exist "%PROJECT_DIR%\frontend\index.html" (
    echo [ERROR] frontend\index.html is missing inside %PROJECT_DIR%.
    goto :fail
)
if not exist "%MARIADB_DLL%" (
    if exist "%XAMPP_DIR%\mysql\lib\libmariadb.dll" (
        set "MARIADB_DLL=%XAMPP_DIR%\mysql\lib\libmariadb.dll"
    ) else (
        echo [ERROR] libmariadb.dll was not found.
        echo Expected at: C:\Program Files\MariaDB 13.1\lib\libmariadb.dll
        goto :fail
    )
)

REM --- Step 2: Build backend\hotel.cgi if missing or older than source ---
set "NEED_BUILD=0"
if not exist "%PROJECT_DIR%\backend\hotel.cgi" (
    set "NEED_BUILD=1"
) else (
    powershell -NoProfile -Command ^
        "$cgi = (Get-Item -LiteralPath '%PROJECT_DIR%\backend\hotel.cgi').LastWriteTime;" ^
        "$src = Get-ChildItem -LiteralPath '%PROJECT_DIR%\backend\main.cpp','%PROJECT_DIR%\backend\database.cpp','%PROJECT_DIR%\backend\database.h' | Sort-Object LastWriteTime -Descending | Select-Object -First 1;" ^
        "if ($src.LastWriteTime -gt $cgi) { exit 10 } else { exit 0 }"
    if errorlevel 10 set "NEED_BUILD=1"
)

if "%NEED_BUILD%"=="1" (
    echo [1/6] Compiling C++ backend ^(build.bat^)...
    call "%PROJECT_DIR%\build.bat"
    if errorlevel 1 (
        echo [ERROR] Backend compilation failed. Fix the error above and run run.bat again.
        goto :fail
    )
) else (
    echo [1/6] C++ backend ^(backend\hotel.cgi^) is up to date.
)

REM --- Step 3: Deploy frontend and C++ CGI backend to XAMPP ---
echo [2/6] Deploying frontend and CGI backend to XAMPP...
if not exist "%HTDOCS_APP%" mkdir "%HTDOCS_APP%"
copy /y "%PROJECT_DIR%\frontend\*" "%HTDOCS_APP%\" >nul
if errorlevel 1 (
    echo [ERROR] Failed to copy frontend files to %HTDOCS_APP%.
    goto :fail
)

copy /y "%PROJECT_DIR%\backend\hotel.cgi" "%CGI_DIR%\hotel.cgi" >nul
if errorlevel 1 (
    echo [ERROR] Failed to copy hotel.cgi to %CGI_DIR%.
    echo If Apache is executing hotel.cgi, wait a moment and try again.
    goto :fail
)

if not exist "%CGI_DIR%\libmariadb.dll" (
    copy /y "%MARIADB_DLL%" "%CGI_DIR%\libmariadb.dll" >nul
    if errorlevel 1 (
        echo [ERROR] Failed to copy libmariadb.dll to %CGI_DIR%.
        goto :fail
    )
)

REM --- Step 4: Ensure Apache CGI module (mod_cgi.so) is enabled ---
echo [3/6] Checking Apache CGI configuration...
powershell -NoProfile -Command ^
    "$confPath = '%HTTPD_CONF%';" ^
    "$text = [System.IO.File]::ReadAllText($confPath);" ^
    "$changed = $false;" ^
    "if ($text -match '(?m)^#\s*LoadModule\s+cgi_module\s+modules/mod_cgi\.so') {" ^
    "    if (-not (Test-Path ($confPath + '.bak'))) { Copy-Item $confPath ($confPath + '.bak') -Force }" ^
    "    $text = $text -replace '(?m)^#\s*(LoadModule\s+cgi_module\s+modules/mod_cgi\.so)', '$1';" ^
    "    $changed = $true;" ^
    "}" ^
    "if ($changed) {" ^
    "    [System.IO.File]::WriteAllText($confPath, $text);" ^
    "    exit 10;" ^
    "}" ^
    "exit 0"

if errorlevel 10 (
    echo       Enabled LoadModule cgi_module in httpd.conf ^(backup saved as httpd.conf.bak^).
    set "APACHE_NEED_RESTART=1"
) else (
    echo       Apache CGI module is already enabled.
)

REM Quick syntax check on httpd.conf before launching/restarting Apache
"%APACHE_EXE%" -t >nul 2>&1
if errorlevel 1 (
    echo [ERROR] Apache configuration check failed ^(httpd.exe -t^).
    "%APACHE_EXE%" -t
    goto :fail
)

REM --- Step 5: Ensure ONE MariaDB/MySQL server is running on port 3306 ---
echo [4/6] Checking MariaDB database server on port 3306...
powershell -NoProfile -Command ^
    "try { $c = New-Object System.Net.Sockets.TcpClient('127.0.0.1', 3306); $c.Close(); exit 0 } catch { exit 1 }"
if not errorlevel 1 (
    echo       Database server is already running on port 3306 ^(not starting a second server^).
) else (
    REM Prefer whichever server actually contains the hotel_management database
    if exist "%XAMPP_DIR%\mysql\data\hotel_management" if exist "%XAMPP_DIR%\mysql\bin\mysqld.exe" (
        echo       Starting XAMPP MariaDB ^(contains hotel_management^)...
        start "XAMPP MariaDB" /min "%XAMPP_DIR%\mysql\bin\mysqld.exe" --defaults-file="%XAMPP_DIR%\mysql\bin\my.ini" --standalone
    ) else (
        echo       Starting Windows MariaDB service...
        sc start MariaDB >nul 2>&1
        if errorlevel 1 (
            echo [ERROR] Could not start the MariaDB service.
            echo Try running VS Code / run.bat as Administrator, or start MariaDB in XAMPP Control Panel.
            goto :fail
        )
    )

    powershell -NoProfile -Command ^
        "for ($i = 0; $i -lt 15; $i++) {" ^
        "  Start-Sleep -Seconds 1;" ^
        "  try { $c = New-Object System.Net.Sockets.TcpClient('127.0.0.1', 3306); $c.Close(); exit 0 } catch {}" ^
        "}; exit 1"
    if errorlevel 1 (
        echo [ERROR] Database server did not start on port 3306 within 15 seconds.
        echo Check MariaDB logs or XAMPP Control Panel for details.
        goto :fail
    )
    echo       MariaDB is now running on port 3306.
)

REM --- Step 6: Start or restart XAMPP Apache ---
echo [5/6] Checking Apache web server on port 80...
set "APACHE_RUNNING=0"
powershell -NoProfile -Command ^
    "try { $c = New-Object System.Net.Sockets.TcpClient('127.0.0.1', 80); $c.Close(); exit 0 } catch { exit 1 }"
if not errorlevel 1 set "APACHE_RUNNING=1"

if "%APACHE_RUNNING%"=="1" if "%APACHE_NEED_RESTART%"=="1" (
    echo       Restarting Apache to activate CGI module...
    taskkill /IM httpd.exe /F >nul 2>&1
    powershell -NoProfile -Command "Start-Sleep -Seconds 2"
    set "APACHE_RUNNING=0"
)

if "%APACHE_RUNNING%"=="0" (
    echo       Starting XAMPP Apache...
    start "XAMPP Apache" /min /D "%XAMPP_DIR%\apache" "%APACHE_EXE%"
    powershell -NoProfile -Command ^
        "for ($i = 0; $i -lt 15; $i++) {" ^
        "  Start-Sleep -Seconds 1;" ^
        "  try { $c = New-Object System.Net.Sockets.TcpClient('127.0.0.1', 80); $c.Close(); exit 0 } catch {}" ^
        "}; exit 1"
    if errorlevel 1 (
        echo [ERROR] Apache failed to start on port 80.
        echo Check C:\xampp\apache\logs\error.log or XAMPP Control Panel.
        goto :fail
    )
    echo       Apache is running on port 80.
) else (
    echo       Apache is already running on port 80.
)

REM --- Step 7: Verify C++ CGI executes and connects to hotel_management ---
echo [6/6] Testing C++ CGI backend and hotel_management database...
powershell -NoProfile -Command ^
    "try {" ^
    "  $resp = Invoke-WebRequest -Uri '%CGI_TEST_URL%' -UseBasicParsing -TimeoutSec 8;" ^
    "  $body = $resp.Content;" ^
    "  if ($body -match 'totalRooms') {" ^
    "    Write-Host ('      SUCCESS: ' + $body.Trim());" ^
    "    exit 0;" ^
    "  }" ^
    "  Write-Host '[ERROR] CGI responded, but did not return expected dashboard JSON:';" ^
    "  Write-Host $body.Substring(0, [Math]::Min(300, $body.Length));" ^
    "  exit 1;" ^
    "} catch {" ^
    "  Write-Host ('[ERROR] Could not reach CGI backend: ' + $_.Exception.Message);" ^
    "  exit 1;" ^
    "}"
if errorlevel 1 (
    echo.
    echo [HINT] Check:
    echo   - Database 'hotel_management' exists on port 3306 ^(check phpMyAdmin^).
    echo   - DB_USER / DB_PASS in backend\database.h match your MariaDB root login.
    echo   - Apache CGI error details in C:\xampp\apache\logs\error.log.
    goto :fail
)

echo.
echo ========================================================
echo   Harborview Hotel Management System is READY!
echo   Website:    %APP_URL%
echo   phpMyAdmin: %PMA_URL%
echo ========================================================
echo.
start "" "%APP_URL%"
exit /b 0

:fail
echo.
echo Startup stopped. Please fix the error shown above and run .\run.bat again.
echo.
exit /b 1
