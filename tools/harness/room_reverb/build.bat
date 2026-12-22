@echo off
rem The rooms' reverb (game/room_acoustics.cpp, game/room_reverb.cpp), MinGW; runs room_reverb_test.exe
rem ("room_reverb: N checks, 0 failures"). The intermediates go to %TEMP% (the tree is synced).
set PATH=C:\nim-2.2.6\dist\mingw32\bin;%PATH%
cd /d %~dp0
set SRC=..\..\..\src
g++ -std=c++17 -faligned-new=8 -O1 -Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof -msse2 -mfpmath=sse -DLS3D_API= -DRW_DATA_API= -I%SRC% room_reverb_test.cpp room_reverb_globals.cpp %SRC%\game\room_acoustics.cpp %SRC%\game\room_reverb.cpp -o "%TEMP%\room_reverb_test.exe" 2>&1
"%TEMP%\room_reverb_test.exe"
