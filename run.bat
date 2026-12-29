@echo off
setlocal

REM ============================================================================
REM run.bat - Launch Super Mario Engine (MARIO.COM) in DOSBox 0.74-3
REM Builds MARIO.COM first if it does not exist yet in the project root.
REM ============================================================================

set "ROOT=%~dp0"
set "COM=%ROOT%MARIO.COM"

if not exist "%COM%" (
    if exist "%ROOT%src\MARIO.COM" (
        set "COM=%ROOT%src\MARIO.COM"
    ) else (
        echo MARIO.COM not found. Running build.bat first...
        call "%ROOT%build.bat"
        if errorlevel 1 exit /b 1
    )
)

REM Locate DOSBox
set "DOSBOX="
where dosbox >nul 2>&1
if not errorlevel 1 (
    set "DOSBOX=dosbox"
) else if exist "C:\Program Files (x86)\DOSBox-0.74-3\DOSBox.exe" (
    set "DOSBOX=C:\Program Files (x86)\DOSBox-0.74-3\DOSBox.exe"
) else if exist "C:\Program Files\DOSBox-0.74-3\DOSBox.exe" (
    set "DOSBOX=C:\Program Files\DOSBox-0.74-3\DOSBox.exe"
)

if "%DOSBOX%"=="" (
    echo [ERROR] DOSBox 0.74-3 not found. Install it with: winget install DOSBox.DOSBox
    exit /b 1
)

for %%I in ("%COM%") do set "RUN_DIR=%%~dpI"
if "%RUN_DIR:~-1%"=="\" set "RUN_DIR=%RUN_DIR:~0,-1%"

echo Launching DOSBox with "%COM%" ...
"%DOSBOX%" -c "mount c \"%RUN_DIR%\"" -c "c:" -c "MARIO.COM"
exit /b 0
