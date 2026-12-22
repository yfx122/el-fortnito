@echo off
rem Map nigctl.sys with kdmapper. Run from an elevated prompt.
rem kdmapper.exe (and its vulnerable driver) must sit next to this file.
setlocal
set SYS=%~dp0nigctl\x64\Release\nigctl.sys

if not exist "%~dp0kdmapper.exe" (
    echo [-] missing kdmapper.exe next to this script
    exit /b 1
)
if not exist "%SYS%" (
    echo [-] missing %SYS% -- build Release^|x64 first
    exit /b 1
)

"%~dp0kdmapper.exe" "%SYS%"
