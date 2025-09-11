@echo off
setlocal enabledelayedexpansion

REM === 設定 ===
set "EXE=C:\Users\LEPP\src\TY_image\app\build\Release\ClusterToMicroTrack.exe"
set "BASE=G:\Scanning\D2023_M3_pl002_re_rescan"
set "START=0"
set "END=100"

echo [INFO] Starting processing from %START% to %END%...

for /L %%i in (%START%,1,%END%) do (
    set "INPUT=!BASE!\Deconv_100average_singlePSF_S6000_afterMedian_cutoff1.0\%%i"
    set "OUTPUT=!BASE!\Deconv_100average_singlePSF_S6000_afterMedian_cutoff1.0\MicroTrack\%%i"

    REM 出力フォルダを作成（既に存在していてもOK）
    if not exist "!OUTPUT!" (
        mkdir "!OUTPUT!"
    )

    echo.
    echo [INFO] Processing folder: %%i
    "%EXE%" --input "!INPUT!" --output "!OUTPUT!" --depth 572 --bins 1600 --xpitch 0.27 --ypitch 0.27 --zpitch 0.70 --save-config --line-algorithm "chain" --fit-algorithm "Linear" --bottom-radius 3.0 --top-radius 3.0 --merge-algorithm "2Ddistance"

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
