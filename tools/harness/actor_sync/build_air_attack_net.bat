@echo off
rem Attacking planes in network games (game/air_attack.cpp with the real replication), MinGW; runs air_attack_net_test.exe
rem ("air_attack_net: N checks, 0 failures"). The intermediates go to %TEMP% (the tree is synced).
set PATH=C:\nim-2.2.6\dist\mingw32\bin;%PATH%
cd /d %~dp0
set SRC=..\..\..\src
g++ -std=c++17 -O1 -w -mfpmath=387 -DLS3D_API= -I..\..\..\ls3df\src -c ..\..\..\ls3df\src\math\math.cpp -o "%TEMP%\air_attack_net_math.o" 2>&1
g++ -std=c++17 -faligned-new=8 -O1 -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -Wno-invalid-offsetof -msse2 -mfpmath=sse -DLS3D_API= -DRW_DATA_API= -DHD2_COMPAT_112=0 -I%SRC% air_attack_net_test.cpp actor_sync_globals.cpp %SRC%\game\air_attack.cpp %SRC%\game\actor.cpp %SRC%\game\actor_net.cpp %SRC%\net\bitstream.cpp %SRC%\net\net_track.cpp %SRC%\net\net_object.cpp %SRC%\common\chunk.cpp %SRC%\common\c_str.cpp "%TEMP%\air_attack_net_math.o" -o "%TEMP%\air_attack_net_test.exe" 2>&1
"%TEMP%\air_attack_net_test.exe"
