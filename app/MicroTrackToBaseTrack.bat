@echo off
setlocal enabledelayedexpansion

REM === 設定 ===
set "EXE=C:\Users\LEPP\src\TY_image\app\build\Release\MicroTrackToBaseTrack.exe"
set "BASE=G:\Scanning\D2023_M3_pl002_re_rescan"
set "START=0"
set "END=99"

set "CONDITION=chainLineDetection_anglechain_2Ddistance_WeightedFit"

echo [INFO] Starting processing from %START% to %END%...

for /L %%i in (%START%,1,%END%) do (
    set "INPUT=!BASE!\Deconv_100average_singlePSF_S6000_afterMedian_cutoff1.0\MicroTrack_candidateline_radius0.5_pos_ZPeakRefit\%%i"
    set "OUTPUT=!BASE!\Deconv_100average_singlePSF_S6000_afterMedian_cutoff1.0\BaseTrack_candidateline_radius0.5_pos_ZPeakRefit_GhostRejected\%%i"

    REM 出力フォルダを作成（存在しなければ）
    if not exist "!OUTPUT!" (
        mkdir "!OUTPUT!"
    )

    echo.
    echo [INFO] Processing folder: %%i
    "%EXE%" --input "!INPUT!" --output "!OUTPUT!" --save-config

    if ERRORLEVEL 1 (
        echo [ERROR] Process failed at folder %%i
        REM エラーで中断したい場合は以下を有効化:
        REM exit /b 1
    ) else (
        echo [INFO] Completed folder: %%i
    )
)

"C:\Users\LEPP\src\TY_image\app\build\Release\BT_Merge.exe" "!BASE!/Deconv_100average_singlePSF_S6000_afterMedian_cutoff1.0/BaseTrack_candidateline_radius0.5_pos_ZPeakRefit_GhostRejected/"

echo.
echo [INFO] All done.
pause
