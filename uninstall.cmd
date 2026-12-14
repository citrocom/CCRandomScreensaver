@echo off
rem SPDX-License-Identifier: GPL-3.0-or-later
rem CCRandomScreensaver - Copyright (C) 2026 Markus Debus, CITRO Computer
rem
rem uninstall.cmd - Removes CCRandomScreensaver: deactivates it if it is the
rem active screensaver, deletes the file and the settings of the current user.

setlocal

net session >nul 2>&1
if errorlevel 1 (
    echo Requesting administrator rights...
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)

set "SYSDIR=%SystemRoot%\System32"
if exist "%SystemRoot%\Sysnative\cmd.exe" set "SYSDIR=%SystemRoot%\Sysnative"

rem --- Deactivate if CCRandomScreensaver is the active screensaver ---------
reg query "HKCU\Control Panel\Desktop" /v SCRNSAVE.EXE 2>nul | find /i "CCRandomScreensaver" >nul
if not errorlevel 1 (
    reg delete "HKCU\Control Panel\Desktop" /v SCRNSAVE.EXE /f >nul
    echo Screensaver deactivated.
)

rem --- Delete the program file (System32 and, if present, SysWOW64) -------
if exist "%SYSDIR%\CCRandomScreensaver.scr" del /f /q "%SYSDIR%\CCRandomScreensaver.scr"
if exist "%SystemRoot%\SysWOW64\CCRandomScreensaver.scr" del /f /q "%SystemRoot%\SysWOW64\CCRandomScreensaver.scr"

rem --- Delete the settings ----------------------------------------------
reg delete "HKCU\Software\CITRO Computer\CCRandomScreensaver" /f >nul 2>&1

echo CCRandomScreensaver has been removed.
pause
exit /b 0
