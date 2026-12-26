@echo off
rem The strikes the radios call in (game/heavy_fire_support.cpp), MinGW; runs heavy_fire_support_test.exe
rem ("heavy_fire_support: N checks, 0 failures"). The intermediates go to %TEMP% (the tree is synced).
set PATH=C:\nim-2.2.6\dist\mingw32\bin;%PATH%
cd /d %~dp0
set SRC=..\..\..\src
g++ -std=c++17 -faligned-new=8 -O1 -Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof -msse2 -mfpmath=sse -DHD2_COMPAT_112=0 -DLS3D_API= -DRW_DATA_API= -I%SRC% heavy_fire_support_test.cpp heavy_fire_support_globals.cpp %SRC%\game\heavy_fire_support.cpp %SRC%\common\c_str.cpp -o "%TEMP%\heavy_fire_support_test.exe" 2>&1
"%TEMP%\heavy_fire_support_test.exe"
