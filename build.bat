@echo off
setlocal enabledelayedexpansion

REM ============================================================================
REM build.bat - Assemble Super Mario Engine (src\mario.asm -> MARIO.COM)
REM Does NOT modify any source file. Outputs MARIO.COM to the project root.
REM ============================================================================

set "ROOT=%~dp0"
set "SRC=%ROOT%src"
set "OUT=%ROOT%MARIO.COM"

REM Locate NASM (PATH first, then standard winget install path, then bundled)
set "NASM_EXE="
where nasm >nul 2>&1
if not errorlevel 1 (
    set "NASM_EXE=nasm"
) else if exist "%LOCALAPPDATA%\bin\NASM\nasm.exe" (
    set "NASM_EXE=%LOCALAPPDATA%\bin\NASM\nasm.exe"
) else if exist "C:\Program Files\NASM\nasm.exe" (
    set "NASM_EXE=C:\Program Files\NASM\nasm.exe"
) else if exist "%ROOT%build\nasm.exe" (
    set "NASM_EXE=%ROOT%build\nasm.exe"
)

if "%NASM_EXE%"=="" (
    echo [ERROR] NASM was not found. Install NASM or run src\nasm.exe inside DOSBox.
    exit /b 1
)

echo Using NASM: %NASM_EXE%
echo Assembling "%SRC%\mario.asm" -^> "%OUT%" ...

pushd "%SRC%"
"%NASM_EXE%" -f bin mario.asm -o "%OUT%"
set "RC=%ERRORLEVEL%"
popd

if not "%RC%"=="0" (
    echo [ERROR] Assembly failed with exit code %RC%.
    echo         NOTE: src\mario.asm uses 8.3 short include names
    echo         ^(consta~1.inc, collis~1.inc^). If your drive disables 8.3
    echo         names, assemble inside DOSBox instead:
    echo           mount c "%SRC%"
    echo           c:
    echo           nasm mario.asm -f bin -o MARIO.COM
    exit /b %RC%
)

echo [OK] Build succeeded: "%OUT%"
for %%F in ("%OUT%") do echo      Size: %%~zF bytes
exit /b 0
