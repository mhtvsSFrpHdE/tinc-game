@REM 32 bit Release build for publish

cd /d %~dp0
call "build_tinc-game_env.bat"
cd ..

@REM Backup downloaded library
move "out_x86\_deps" "out_x86_deps_bak"
echo "Backup success? If not close window and check background process."
pause
rd /s /q "out_x86"
md "out_x86"
move "out_x86_deps_bak" "out_x86\_deps"

@REM Delete _deps build cache
rd /s /q "out_x86\_deps\cpr-build"
del "out_x86\_deps\cpr-subbuild\CMakeCache.txt"
rd /s /q "out_x86\_deps\curl-build"
del "out_x86\_deps\curl-subbuild\CMakeCache.txt"

REM Update MinGW manifest, fail is safe
mt.exe -inputresource:"out\build\x64-Release\tinc-game.exe" -out:"resource\app_MinGW.manifest"
@REM Replace x64-Release generated amd64 to x86, fix x86 exe doesn't run (0xc000007b)
powershell -NoProfile -Command "(Get-Content 'resource\app_MinGW.manifest' -Raw) -replace 'processorArchitecture=\"amd64\"', 'processorArchitecture=\"x86\"' | Set-Content 'resource\app_MinGW.manifest' -Encoding UTF8 -NoNewline"

@REM Boost_ARCHITECTURE is required to locate correct lib files when using legacy compiler
cmake -B out_x86 -G "MinGW Makefiles" ^
-DCMAKE_BUILD_TYPE=Release

pause
