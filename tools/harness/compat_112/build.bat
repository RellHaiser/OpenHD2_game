@echo off
rem The 1.12-compatible build's network games (game/compat_112.h: host_options.cpp, improved_options.cpp), MinGW; runs
rem compat_112_test.exe ("compat_112: N checks, 0 failures") in a folder of its own, for its HD2_Improved.ini.
set PATH=C:\nim-2.2.6\dist\mingw32\bin;%PATH%
cd /d %~dp0
set SRC=..\..\..\src
if not exist "%TEMP%\compat_112" md "%TEMP%\compat_112"
g++ -std=c++17 -faligned-new=8 -O1 -Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof -msse2 -mfpmath=sse -DLS3D_API= -DRW_DATA_API= -DHD2_DEDICATED -I%SRC% compat_112_test.cpp compat_112_globals.cpp %SRC%\game\host_options.cpp %SRC%\game\improved_options.cpp -o "%TEMP%\compat_112\compat_112_test.exe" 2>&1
"%TEMP%\compat_112\compat_112_test.exe"
