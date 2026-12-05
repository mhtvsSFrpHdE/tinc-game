cd /d %~dp0
call "build_tinc-game_env.bat"
cd ..
cd out_x86
gdb.exe updater.exe
cmd
