@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars32.bat"
if errorlevel 1 exit /b 1
set "ranFpsQa=D:\srcuf64bit\_Package\ClientFixed60FPS-NoIni-20261017\QA"
if not "%~1"=="" set "ranFpsQa=%~1"
cl /nologo /EHsc /O2 /MD /W4 /D_CRT_SECURE_NO_WARNINGS "D:\srcuf\Tests\ForegroundFrameLimitTests.cpp" /Fe"%ranFpsQa%\ForegroundFrameLimitTests.exe" /Fo"%ranFpsQa%\ForegroundFrameLimitTests.obj" /link user32.lib
if errorlevel 1 exit /b 1
"%ranFpsQa%\ForegroundFrameLimitTests.exe"
exit /b %errorlevel%
