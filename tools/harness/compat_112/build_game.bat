@echo off
rem The same test (build.bat) built as the game, not the server: the frame limit too, which the server has not. MinGW; runs
rem compat_112_game_test.exe ("compat_112: N checks, 0 failures") in a folder of its own, for its HD2_Improved.ini.
set PATH=C:\nim-2.2.6\dist\mingw32\bin;%PATH%
cd /d %~dp0
set SRC=..\..\..\src
if not exist "%TEMP%\compat_112_game" md "%TEMP%\compat_112_game"
g++ -std=c++17 -faligned-new=8 -O1 -Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof -msse2 -mfpmath=sse -DLS3D_API= -DRW_DATA_API= -I%SRC% compat_112_test.cpp compat_112_globals.cpp %SRC%\game\host_options.cpp %SRC%\game\improved_options.cpp -o "%TEMP%\compat_112_game\compat_112_game_test.exe" 2>&1
"%TEMP%\compat_112_game\compat_112_game_test.exe"
