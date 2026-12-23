@echo off
rem Uniforms and disguise in co-op (game/coop_disguise.cpp, host_options.cpp), MinGW; runs coop_disguise_test.exe
rem ("coop_disguise: N checks, 0 failures"). The intermediates go to %TEMP% (the tree is synced).
set PATH=C:\nim-2.2.6\dist\mingw32\bin;%PATH%
cd /d %~dp0
set SRC=..\..\..\src
g++ -std=c++17 -faligned-new=8 -O1 -Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof -msse2 -mfpmath=sse -DLS3D_API= -DRW_DATA_API= -DHD2_COMPAT_112=0 -I%SRC% coop_disguise_test.cpp coop_disguise_globals.cpp %SRC%\game\coop_disguise.cpp %SRC%\game\host_options.cpp -o "%TEMP%\coop_disguise_test.exe" 2>&1
"%TEMP%\coop_disguise_test.exe"
