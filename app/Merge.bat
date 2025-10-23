@echo off

setlocal enabledelayedexpansion


set "BASE=G:\Scanning\D2023_M3_pl002_re_rescan"
set "START=0"
set "END=99"

"C:\Users\LEPP\src\TY_image\app\build\Release\BT_Merge_robast.exe" "!BASE!/Deconv_100average_singlePSF_S6000_afterMedian_cutoff1.0/BaseTrack_candidateline_radius0.5_pos_ZPeakRefit_GhostRejected/"