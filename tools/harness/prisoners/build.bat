@echo off
rem Surrendered and tied-up enemies in co-op (game/prisoners.cpp, human_net.cpp; the place sent with net_object.cpp), MinGW;
rem runs prisoners_test.exe ("prisoners: N checks, 0 failures"). The intermediates go to %TEMP% (the tree is synced).
set PATH=C:\nim-2.2.6\dist\mingw32\bin;%PATH%
cd /d %~dp0
set SRC=..\..\..\src
g++ -std=c++17 -faligned-new=8 -O1 -Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof -msse2 -mfpmath=sse -DLS3D_API= -DRW_DATA_API= -I%SRC% prisoners_test.cpp prisoners_globals.cpp %SRC%\game\prisoners.cpp %SRC%\game\human_net.cpp %SRC%\common\c_str.cpp %SRC%\net\bitstream.cpp %SRC%\net\net_track.cpp %SRC%\net\net_object.cpp -o "%TEMP%\prisoners_test.exe" 2>&1
"%TEMP%\prisoners_test.exe"
