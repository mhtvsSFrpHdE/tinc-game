@REM Copy program files
rd /s /q "out\build\x64-Debug\po"
xcopy "tinc-game\po" "out\build\x64-Debug\po" /E /I /Y
rd /s /q "out\build\x64-Release\po"
xcopy "tinc-game\po" "out\build\x64-Release\po" /E /I /Y
rd /s /q "out\build\x86-Debug\po"
xcopy "tinc-game\po" "out\build\x86-Debug\po" /E /I /Y

pause
