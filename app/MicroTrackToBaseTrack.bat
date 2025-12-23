@echo off
setlocal enabledelayedexpansion

REM === 設定 ===
set "EXE=C:\Users\LEPP\src\TY_image\app\cubuild\Release\MicroTrackToBaseTrack.exe"
set "BASE=G:\\Scanning\\D23_M3_pl002_10bit"
set "START=0"
set "END=330"

set "CONDITION=chainLineDetection_anglechain_2Ddistance_WeightedFit"

echo [INFO] Starting processing from %START% to %END%...

for /L %%i in (%START%,1,%END%) do (
    set "INPUT=!BASE!\NoDeconvolution_MicroTrack_newLineDetection_test\%%i"
    set "OUTPUT=!BASE!\NoDeconvolution_BaseTrack_newLineDetection_test\%%i"

    REM 出力フォルダを作成（存在しなければ）
    if not exist "!OUTPUT!" (
        mkdir "!OUTPUT!"
    )

    echo.
    echo [INFO] Processing folder: %%i
    "%EXE%" --input "!INPUT!" --output "!OUTPUT!" --numberofview "%%i" --save-config --numberofview "%%i" -s "!BASE!"

    if ERRORLEVEL 1 (
        echo [ERROR] Process failed at folder %%i
        REM エラーで中断したい場合は以下を有効化:
        REM exit /b 1
    ) else (
        echo [INFO] Completed folder: %%i
    )
)

"C:\Users\LEPP\src\TY_image\app\cubuild\Release\BT_Merge.exe" "!BASE!/NoDeconvolution_BaseTrack_newLineDetection_test/"

echo.
echo [INFO] All done.
pause
