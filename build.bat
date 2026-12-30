
@echo off
setlocal
cd /d "%~dp0"

REM =====================================================================
REM Harborview Hotel Management System - Build Script (C++ CGI -> hotel.cgi)
REM
REM Requires:
REM   1. Visual Studio 2022 Build Tools (cl.exe) OR MinGW g++
REM   2. MySQL / MariaDB Connector/C
REM
REM =====================================================================

set "MYSQL_INC="
set "MYSQL_LIB="
set "LIB_NAME="

REM MariaDB 13.1 installation
if exist "C:\Program Files\MariaDB 13.1\include\mysql\mysql.h" (
    set "MYSQL_INC=C:\Program Files\MariaDB 13.1\include\mysql"
    set "MYSQL_LIB=C:\Program Files\MariaDB 13.1\lib"
    set "LIB_NAME=libmariadb.lib"
) else if exist "C:\Program Files\MariaDB\MariaDB Connector C 64-bit\include\mariadb\mysql.h" (
    set "MYSQL_INC=C:\Program Files\MariaDB\MariaDB Connector C 64-bit\include\mariadb"
    set "MYSQL_LIB=C:\Program Files\MariaDB\MariaDB Connector C 64-bit\lib"
    set "LIB_NAME=libmariadb.lib"
) else if exist "C:\Program Files\MySQL\MySQL Server 8.0\include\mysql.h" (
    set "MYSQL_INC=C:\Program Files\MySQL\MySQL Server 8.0\include"
    set "MYSQL_LIB=C:\Program Files\MySQL\MySQL Server 8.0\lib"
    set "LIB_NAME=libmysql.lib"
) else if exist "C:\Program Files\MySQL\MySQL Connector C 6.1\include\mysql.h" (
    set "MYSQL_INC=C:\Program Files\MySQL\MySQL Connector C 6.1\include"
    set "MYSQL_LIB=C:\Program Files\MySQL\MySQL Connector C 6.1\lib"
    set "LIB_NAME=libmysql.lib"
) else if exist "C:\xampp\mysql\include\mysql.h" (
    set "MYSQL_INC=C:\xampp\mysql\include"
    set "MYSQL_LIB=C:\xampp\mysql\lib"
    set "LIB_NAME=libmariadb.lib"
)

if not defined MYSQL_INC (
    echo [ERROR] MySQL / MariaDB Connector/C was not found.
    echo Please check your MariaDB installation.
    exit /b 1
)

set "VCVARS="
if exist "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" (
    set "VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" (
    set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
)

if defined VCVARS (
    echo [BUILD] Compiling C++ CGI backend with MSVC...
    call "%VCVARS%" >nul

    cl /nologo /std:c++17 /EHsc /I"%MYSQL_INC%" backend\main.cpp backend\database.cpp /Fe:backend\hotel.cgi /link /LIBPATH:"%MYSQL_LIB%" %LIB_NAME%

    if errorlevel 1 (
        echo [BUILD] Compilation failed.
        exit /b 1
    )

    del /q main.obj database.obj 2>nul

    echo [BUILD] Success! Created backend\hotel.cgi
    echo [NEXT] Copy backend\hotel.cgi and the MariaDB DLL to C:\xampp\cgi-bin\
    exit /b 0
)

where g++ >nul 2>nul
if not errorlevel 1 (
    echo [BUILD] Compiling C++ CGI backend with g++...

    g++ -std=c++17 -I"%MYSQL_INC%" backend\main.cpp backend\database.cpp -L"%MYSQL_LIB%" -lmariadb -o backend\hotel.cgi

    if errorlevel 1 (
        echo [BUILD] Compilation failed.
        exit /b 1
    )

    echo [BUILD] Success! Created backend\hotel.cgi
    exit /b 0
)

echo [ERROR] No C++ compiler found. Install Visual Studio 2022 Build Tools or MinGW g++.
exit /b 1
