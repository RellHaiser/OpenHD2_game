@echo off
rem The same in the dedicated server (HD2_DEDICATED), which has no particles, MinGW; runs smoke_ds_test.exe
rem ("smoke: N checks, 0 failures"). The intermediates go to %TEMP% (the tree is synced).
set PATH=C:\nim-2.2.6\dist\mingw32\bin;%PATH%
cd /d %~dp0
set SRC=..\..\..\src
g++ -std=c++17 -faligned-new=8 -O1 -Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof -msse2 -mfpmath=sse -DHD2_DEDICATED -DLS3D_API= -DRW_DATA_API= -I%SRC% smoke_test.cpp smoke_globals.cpp %SRC%\game\smoke.cpp %SRC%\game\sight.cpp %SRC%\game\module.cpp %SRC%\common\chunk.cpp %SRC%\common\c_str.cpp -o "%TEMP%\smoke_ds_test.exe" 2>&1
"%TEMP%\smoke_ds_test.exe"
