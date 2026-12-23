@echo off
rem Carrying dead enemies' bodies in co-op (game/carry_bodies.cpp, host_options.cpp), MinGW; runs carry_bodies_test.exe
rem ("carry_bodies: N checks, 0 failures"). The intermediates go to %TEMP% (the tree is synced).
set PATH=C:\nim-2.2.6\dist\mingw32\bin;%PATH%
cd /d %~dp0
set SRC=..\..\..\src
g++ -std=c++17 -faligned-new=8 -O1 -Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof -msse2 -mfpmath=sse -DLS3D_API= -DRW_DATA_API= -DHD2_COMPAT_112=0 -I%SRC% carry_bodies_test.cpp carry_bodies_globals.cpp %SRC%\game\carry_bodies.cpp %SRC%\game\host_options.cpp -o "%TEMP%\carry_bodies_test.exe" 2>&1
"%TEMP%\carry_bodies_test.exe"
