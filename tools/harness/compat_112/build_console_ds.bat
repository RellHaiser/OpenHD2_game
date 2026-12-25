@echo off
rem The dedicated server's console of the 1.12-compatible build: net\console_test.cpp without the commands of the host's options. MinGW; runs
rem compat_112_console_ds_test.exe ("console: N checks, 0 failures").
set PATH=C:\nim-2.2.6\dist\mingw32\bin;%PATH%
cd /d %~dp0..\net
set SRC=..\..\..\src
g++ -std=c++17 -O1 -Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof -msse2 -mfpmath=sse -DHD2_DEDICATED -DLS3D_API= -DRW_DATA_API= -I%SRC% console_test.cpp console_globals.cpp %SRC%\net\net_console_commands.cpp %SRC%\net\net_console_vars.cpp %SRC%\game\game_state.cpp %SRC%\game\host_options.cpp %SRC%\common\c_str.cpp -lws2_32 -o "%TEMP%\compat_112_console_ds_test.exe" || exit /b 1
"%TEMP%\compat_112_console_ds_test.exe"
