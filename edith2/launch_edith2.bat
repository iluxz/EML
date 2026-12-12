@echo off
REM ═══════════════════════════════════════════════════════════════
REM Edith 2 - Safe Launcher
REM Only injects into D:\edith2\edith.exe, NEVER the original
REM ═══════════════════════════════════════════════════════════════

setlocal

REM Our patched Edith (NEVER the Steam install)
set EDITH_DIR=D:\edith2
set EDITH_EXE=%EDITH_DIR%\edith.exe
set INJECTOR=C:\Program Files (x86)\Steam\steamapps\common\Haydee\Mods\injector.exe
set DLL=%EDITH_DIR%\modloader\edith2_navfix.dll

REM Safety: verify we're launching OUR edith, not the original
if not exist "%EDITH_EXE%" (
    echo ERROR: Patched Edith not found at %EDITH_EXE%
    pause
    exit /b 1
)

if not exist "%DLL%" (
    echo ERROR: NavMesh DLL not found at %DLL%
    pause
    exit /b 1
)

echo ═══════════════════════════════════════════════════════
echo   Edith 2 - Patched Editor
echo   Location: %EDITH_DIR%
echo   Patches: CREATE_ALWAYS + NavMesh post-process
echo ═══════════════════════════════════════════════════════
echo.

REM Kill any existing Edith
taskkill /f /im edith.exe 2>nul
timeout /t 1 /nobreak >nul

REM Launch OUR Edith with correct working directory
echo Launching patched Edith...
start "" /D "%EDITH_DIR%" "%EDITH_EXE%"
timeout /t 3 /nobreak >nul

REM Inject DLL into OUR Edith only
echo Injecting NavMesh DLL...
"%INJECTOR%" "edith.exe" "%DLL%"

echo.
echo Edith 2 ready!
pause
