@echo off
rem The weapons' sounds (game/item_instances.cpp), MinGW; runs weapon_sounds_test.exe
rem ("weapon_sounds: N checks, 0 failures"). The intermediates go to %TEMP% (the tree is synced).
set PATH=C:\nim-2.2.6\dist\mingw32\bin;%PATH%
cd /d %~dp0
set SRC=..\..\..\src
g++ -std=c++17 -faligned-new=8 -O1 -Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof -msse2 -mfpmath=sse -DLS3D_API= -DRW_DATA_API= -I%SRC% weapon_sounds_test.cpp weapon_sounds_globals.cpp %SRC%\game\item_instances.cpp %SRC%\game\item_containers.cpp -o "%TEMP%\weapon_sounds_test.exe" 2>&1
"%TEMP%\weapon_sounds_test.exe"
