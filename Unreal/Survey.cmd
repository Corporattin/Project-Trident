@echo off
setlocal
set "editor=%ProgramFiles%\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor.exe"
if not exist "%~dp0Binaries\Win64\UnrealEditor-Trident.dll" (
 echo Run Unreal\Setup.ps1 to compile the project.
 pause
 exit /b 1
)
"%editor%" "%~dp0Trident.uproject" -game -LongWake -windowed -ResX=1440 -ResY=900 -NoSplash
