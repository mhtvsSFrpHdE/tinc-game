@REM CPP_DEVEL_MINGW: path to g++.exe located
@REM CPP_DEVEL_CMAKE: pato to cmake.exe located
@REM CPP_DEVEL_MT: path to mt.exe located
set path=%CPP_DEVEL_CMAKE%\bin;%CPP_DEVEL_MINGW%\bin;%CPP_DEVEL_MT%;%path%
@REM http_proxy=http://ip:port
set http_proxy=
set https_proxy=%http_proxy%
