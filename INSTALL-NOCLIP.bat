@echo off
title NOCLIP installer
rem Usage: INSTALL-NOCLIP.bat        (8 voices)
rem        INSTALL-NOCLIP.bat 12     (12 voices: see BUILDING.md)
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0build-noclip.ps1" %1
pause
