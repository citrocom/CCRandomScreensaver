@echo off
rem SPDX-License-Identifier: GPL-3.0-or-later
rem CCRandomScreensaver - Copyright (C) 2026 Markus Debus, CITRO Computer
rem
rem build.cmd - Builds the x64 and x86 release versions with Visual Studio
rem (CMake is found automatically) and collects the release files in dist\.

setlocal
cd /d "%~dp0"

echo === x64 ===
cmake -S . -B build\x64 -A x64 || goto :error
cmake --build build\x64 --config Release || goto :error

echo === x86 ===
cmake -S . -B build\x86 -A Win32 || goto :error
cmake --build build\x86 --config Release || goto :error

if not exist dist mkdir dist
copy /y build\x64\Release\CCRandomScreensaver.scr dist\CCRandomScreensaver-x64.scr >nul || goto :error
copy /y build\x86\Release\CCRandomScreensaver.scr dist\CCRandomScreensaver-x86.scr >nul || goto :error
for %%F in (install.cmd uninstall.cmd README.md LICENSE NOTICE CHANGELOG.md) do copy /y %%F dist\ >nul

echo.
echo Done. Release files are in "%~dp0dist".
exit /b 0

:error
echo.
echo Build FAILED.
exit /b 1
