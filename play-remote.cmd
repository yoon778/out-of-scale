@echo off
call "%~dp0play-release.cmd" -Remote %*
exit /b %errorlevel%
