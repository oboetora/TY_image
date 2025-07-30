@echo off
setlocal enabledelayedexpansion

set EXE=C:\Users\LEPP\src\TY_image\app\build\Release\ClusterToMicroTrack.exe
set BASE=G:\Scanning\D2023_M3_pl002_re_rescan
set START=0
set END=99

for /L %%i in (%START%,1,%END%) do (
    set INPUT=%BASE%\%%i\NewLib
    set OUTPUT=%BASE%\%%i\NewLib

    echo [INFO] Processing folder: %%i
    "%EXE%" --input "!INPUT!" --output "!OUTPUT!" --depth 572 --xpitch 0.27 --ypitch 0.27 --zpitch 0.70 --save-config /F 100000

    if ERRORLEVEL 1 (
        echo [ERROR] Process failed at folder %%i
        REM 必要に応じて exit /b 1
    )
)

echo [INFO] All done.
pause
