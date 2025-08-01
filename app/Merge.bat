@echo off
setlocal enabledelayedexpansion

REM === 設定 ===
set "EXE=C:\Users\LEPP\src\TY_image\app\build\Release\MicroTrackToBaseTrack.exe"
set "BASE=G:\Scanning\D2023_M3_pl002_re_rescan"
set "START=0"
set "END=99"

set "CONDITION=_2_2_20_Linear_Recursive"


"C:\Users\LEPP\src\TY_image\app\build\Release\BT_Merge.exe" "!BASE!\Tracking!CONDITION!\BaseTrack/"

echo.
echo [INFO] All done.
pause