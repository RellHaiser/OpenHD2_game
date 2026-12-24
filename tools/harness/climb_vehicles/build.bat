@echo off
rem Climbing onto vehicles (game/human_special_moves.cpp's TryClimbOver with the collision world), MinGW; runs
rem climb_vehicles_test.exe ("climb_vehicles: N checks, 0 failures"). The intermediates go to %TEMP% (the tree is synced).
set PATH=C:\nim-2.2.6\dist\mingw32\bin;%PATH%
cd /d %~dp0
set SRC=..\..\..\src
g++ -std=c++17 -O1 -w -mfpmath=387 -DLS3D_API= -I..\..\..\ls3df\src -c ..\..\..\ls3df\src\math\math.cpp -o "%TEMP%\climb_vehicles_math.o" 2>&1
g++ -std=c++17 -faligned-new=8 -O1 -Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof -msse2 -mfpmath=sse -DLS3D_API= -DRW_DATA_API= -I%SRC% climb_vehicles_test.cpp climb_vehicles_globals.cpp %SRC%\game\human_special_moves.cpp %SRC%\game\collision.cpp %SRC%\game\collision_file.cpp %SRC%\game\collision_ray.cpp %SRC%\game\collision_sweep.cpp %SRC%\game\collision_body.cpp "%TEMP%\climb_vehicles_math.o" -o "%TEMP%\climb_vehicles_test.exe" 2>&1
"%TEMP%\climb_vehicles_test.exe"
