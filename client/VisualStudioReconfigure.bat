@REM Delete out but keep downloaded _deps

@REM Backup downloaded library
move "out\build\x64-Debug\_deps" "out_deps_x64_debug_bak"
move "out\build\x64-Release\_deps" "out_deps_x64_release_bak"
move "out\build\x86-Debug\_deps" "out_deps_x86_debug_bak"
echo "Backup success? If not close window and check background process."
pause

@REM Delete and restore backup files
rd /s /q "out\build"
md "out\build\x64-Debug"
move "out_deps_x64_debug_bak" "out\build\x64-Debug\_deps"
md "out\build\x64-Release"
move "out_deps_x64_release_bak" "out\build\x64-Release\_deps"
md "out\build\x86-Debug"
move "out_deps_x86_debug_bak" "out\build\x86-Debug\_deps"

@REM Invalid CMakeCache of _deps
rd /s /q "out\build\x64-Debug\_deps\cpr-build"
rd /s /q "out\build\x64-Debug\_deps\curl-build"
del "out\build\x64-Debug\_deps\cpr-subbuild\CMakeCache.txt"
del "out\build\x64-Debug\_deps\curl-subbuild\CMakeCache.txt"

rd /s /q "out\build\x64-Release\_deps\cpr-build"
rd /s /q "out\build\x64-Release\_deps\curl-build"
del "out\build\x64-Release\_deps\curl-subbuild\CMakeCache.txt"
del "out\build\x64-Release\_deps\cpr-subbuild\CMakeCache.txt"

rd /s /q "out\build\x86-Debug\_deps\cpr-build"
rd /s /q "out\build\x86-Debug\_deps\curl-build"
del "out\build\x86-Debug\_deps\curl-subbuild\CMakeCache.txt"
del "out\build\x86-Debug\_deps\cpr-subbuild\CMakeCache.txt"

pause
