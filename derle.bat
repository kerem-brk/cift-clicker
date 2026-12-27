@echo off
rem Kullanim: derle.bat [cikti.exe] [ek derleyici secenegi]
cd /d "%~dp0"
set OUT=%~1
if "%OUT%"=="" set OUT=CiftClicker.exe
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
rc /nologo clicker.rc || exit /b 1
cl /nologo /utf-8 /W4 /O2 /MT /GL %~2 clicker.c clicker.res /Fe:"%OUT%" /link /SUBSYSTEM:WINDOWS /LTCG /MANIFEST:EMBED
set ERR=%ERRORLEVEL%
del clicker.obj clicker.res 2>nul
exit /b %ERR%
