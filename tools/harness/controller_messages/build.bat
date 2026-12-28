@echo off
rem The controllers' messages read past the end of a stream (game/controller_messages.cpp with net/bitstream.cpp),
rem MinGW; runs controller_messages_test.exe ("controller_messages: N checks, 0 failures"). The intermediates go to
rem %TEMP% (the tree is synced).
set PATH=C:\nim-2.2.6\dist\mingw32\bin;%PATH%
cd /d %~dp0
set SRC=..\..\..\src
g++ -std=c++17 -faligned-new=8 -O1 -Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof -msse2 -mfpmath=sse -DLS3D_API= -DRW_DATA_API= -I%SRC% controller_messages_test.cpp controller_messages_globals.cpp %SRC%\game\controller_messages.cpp %SRC%\net\bitstream.cpp %SRC%\common\c_str.cpp -o "%TEMP%\controller_messages_test.exe" 2>&1
if errorlevel 1 exit /b 1
"%TEMP%\controller_messages_test.exe"
