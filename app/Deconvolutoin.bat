@echo off
setlocal enabledelayedexpansion

REM === 設定 ===
set "EXE=C:\Users\LEPP\src\TY_image\app\build\Release\Deconvlution.exe"
set "BASE=G:\Scanning\D2023_M3_pl002_re_rescan"
set "START=0"
set "END=99"

echo [INFO] Starting processing from %START% to %END%...

for /L %%i in (%START%,1,%END%) do (
    set "INPUT=!BASE!\%%i\Basic_Preparation_ZSC\BGDIFF"
    set "OUTPUT=!BASE!\%%i\Basic_Preparation_ZSC\Deconvolution_pocketfft"

    REM 出力フォルダを作成（既に存在していてもOK）
    if not exist "!OUTPUT!" (
        mkdir "!OUTPUT!"
    )

    echo.
    echo [INFO] Processing folder: %%i
    "%EXE%" --input "!INPUT!" --output "!OUTPUT!" --width 640 --height 512 --depth 572 --cwidth 1024 --cheight 1024 --cdepth 1024 --epsilon 1.0e-23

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
