@echo off
setlocal
cd /d "%~dp0"
if not defined UE_ROOT set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.9"
if not exist "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" (
    echo Install Unreal Engine 5.9 and Visual Studio with Game development with C++.
    echo If using a custom Unreal installation, set UE_ROOT to its folder and try again.
    pause
    exit /b 1
)
echo Compiling DoubleTake. The first run can take several minutes.
call "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" DoubleTakeEditor Win64 Development -Project="%CD%\DoubleTake.uproject" -WaitMutex -NoHotReloadFromIDE
if errorlevel 1 (
    echo Build failed. Review the message above and PLAYTEST.md.
    pause
    exit /b 1
)
start "" "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%CD%\DoubleTake.uproject" -game -windowed -ResX=1280 -ResY=720 %*
