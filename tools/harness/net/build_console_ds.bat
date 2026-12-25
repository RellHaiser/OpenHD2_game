@echo off
rem The dedicated server's console commands (console_test.cpp, the game faked), MinGW; runs console_ds_test.exe
rem ("console: N checks, 0 failures"). The intermediates go to %TEMP% (the tree is synced).
set PATH=C:\nim-2.2.6\dist\mingw32\bin;%PATH%
cd /d %~dp0
set SRC=..\..\..\src
g++ -std=c++17 -O1 -Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof -msse2 -mfpmath=sse -DHD2_DEDICATED -DHD2_COMPAT_112=0 -DLS3D_API= -DRW_DATA_API= -I%SRC% console_test.cpp console_globals.cpp %SRC%\net\net_console_commands.cpp %SRC%\net\net_console_vars.cpp %SRC%\game\game_state.cpp %SRC%\game\host_options.cpp %SRC%\common\c_str.cpp -lws2_32 -o "%TEMP%\console_ds_test.exe" || exit /b 1
copy /y "%TEMP%\console_ds_test.exe" console_ds_test.exe >nul
"%TEMP%\console_ds_test.exe"
