@echo off
setlocal enabledelayedexpansion

REM === 設定 ===
set EXE=C:\Users\LEPP\src\TY_image\app\build\Release\ImageToCluster.exe
set BASE=G:\Scanning\D2023_M3_pl002_re_rescan
set TOTAL=58
echo [INFO] Starting sequential execution...

for /L %%i in (58,1,%TOTAL%) do (
    set "INPUT=!BASE!\%%i\Basic_Preparation_ZSC\BGDIFF"
    set "OUTPUT=!BASE!\Cluster_analysis\NoDeconv\Cluster_TH16\%%i"

    echo.
    echo [INFO] Processing %%i

    REM 出力フォルダを作成（既に存在していてもOK）
    if not exist "!OUTPUT!" (
        mkdir "!OUTPUT!"
    )

    "%EXE%" --input "!INPUT!" --output "!OUTPUT!" --width 640 --height 512 --depth 572 --xpitch 0.27 --ypitch 0.27 --zpitch 0.70

    if errorlevel 1 (
        echo [ERROR] Processing %%i failed.
    ) else (
        echo [INFO] Done with %%i
    )
)

echo.
echo [INFO] All tasks completed sequentially.
pause
