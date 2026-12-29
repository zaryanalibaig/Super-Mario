@echo off
setlocal

REM ============================================================================
REM debug.bat - Open MARIO.COM inside DOSBox with AFD Debugger (src\AFD.EXE)
REM ============================================================================

set "ROOT=%~dp0"
set "SRC=%ROOT%src"

if not exist "%SRC%\AFD.EXE" (
    echo [ERROR] AFD.EXE not found in "%SRC%".
    exit /b 1
)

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

echo Launching AFD debugger in DOSBox...
"%DOSBOX%" -c "mount c \"%SRC%\"" -c "c:" -c "AFD MARIO.COM"
exit /b 0
