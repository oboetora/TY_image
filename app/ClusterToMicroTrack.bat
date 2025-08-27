@echo off
setlocal enabledelayedexpansion

REM === 設定 ===
set "EXE=C:\Users\LEPP\src\TY_image\app\build\Release\ClusterToMicroTrack.exe"
set "BASE=G:\Scanning\D2023_M3_pl002_re_rescan"
set "START=0"
set "END=99"

echo [INFO] Starting processing from %START% to %END%...

for /L %%i in (%START%,1,%END%) do (
    set "INPUT=!BASE!\Tracking\Cluster\%%i"
    set "OUTPUT=!BASE!\Tracking_chainLineDetection_anglechain_2Ddistance_WeightedFit\MicroTrack\%%i"

    REM 出力フォルダを作成（既に存在していてもOK）
    if not exist "!OUTPUT!" (
        mkdir "!OUTPUT!"
    )

    echo.
    echo [INFO] Processing folder: %%i
    "%EXE%" --input "!INPUT!" --output "!OUTPUT!" --depth 572 --xpitch 0.27 --ypitch 0.27 --zpitch 0.70 --save-config --line-algorithm "chain" --fit-algorithm "Weighted" --merge-algorithm "2Ddistance"

    if ERRORLEVEL 1 (
        echo [ERROR] Process failed at folder %%i
        REM エラー時に処理を中断したい場合は以下のコメントを外す
        REM exit /b 1
    ) else (
        echo [INFO] Completed folder: %%i
    )
)

echo.
echo [INFO] All done.
pause
