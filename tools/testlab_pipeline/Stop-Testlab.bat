@echo off
REM Hard stop of a testlab install (the normal stop is Ctrl+C in its window).
REM Kills the installer named in <testlab_root>\install_running.lock and everything it started, removes the lock.
REM
REM     Stop-Testlab.bat -ConfigPath C:\WOW\testlab\testlab.config.json
REM     Stop-Testlab.bat -Root C:\WOW\testlab
setlocal
powershell.exe -NoProfile -File "%~dp0Stop-Testlab.ps1" %*
exit /b %ERRORLEVEL%
