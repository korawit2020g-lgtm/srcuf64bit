@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars32.bat"
if errorlevel 1 exit /b 1
set "ranPerfQa=D:\srcuf64bit\_Package\ClientPerformanceSafe-20261017\QA"
if not "%~1"=="" set "ranPerfQa=%~1"
cl /nologo /EHsc /O2 /MD /W4 /utf-8 /I"%ranPerfQa%" "D:\srcuf\Tests\ClientLoopSafetyTests.cpp" /Fe"%ranPerfQa%\ClientLoopSafetyTests.exe" /Fo"%ranPerfQa%\ClientLoopSafetyTests.obj" /link user32.lib
if errorlevel 1 exit /b 1
"%ranPerfQa%\ClientLoopSafetyTests.exe"
exit /b %errorlevel%
