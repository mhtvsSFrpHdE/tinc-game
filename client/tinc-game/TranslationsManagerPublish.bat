cd /d %~dp0
call "env.bat"
python TranslationsManager.py -Publish
pause
