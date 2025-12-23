@echo off

setlocal enabledelayedexpansion


set "BASE=G:\\Scanning\\D23_M3_pl002_10bit"
set "START=0"
set "END=330"

"C:\Users\LEPP\src\TY_image\app\cubuild\Release\BT_Merge_robast.exe" "!BASE!/NoDeconvolution_BaseTrack_newLineDetection_test/"