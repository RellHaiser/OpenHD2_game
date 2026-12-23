@echo off
rem The knife's takedown (game/knife_takedown.cpp, host_options.cpp) and the knife's keys (game/player_weapons.cpp), MinGW; runs
rem knife_takedown_test.exe ("knife_takedown: N checks, 0 failures"). The intermediates go to %TEMP% (the tree is synced).
set PATH=C:\nim-2.2.6\dist\mingw32\bin;%PATH%
cd /d %~dp0
set SRC=..\..\..\src
g++ -std=c++17 -faligned-new=8 -O1 -Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof -msse2 -mfpmath=sse -DLS3D_API= -DRW_DATA_API= -DHD2_COMPAT_112=0 -I%SRC% knife_takedown_test.cpp knife_takedown_globals.cpp %SRC%\game\knife_takedown.cpp %SRC%\game\host_options.cpp %SRC%\game\player_weapons.cpp -o "%TEMP%\knife_takedown_test.exe" 2>&1
"%TEMP%\knife_takedown_test.exe"
