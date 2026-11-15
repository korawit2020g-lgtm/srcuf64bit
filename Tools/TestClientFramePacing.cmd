@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars32.bat"
if errorlevel 1 exit /b 1
set "ranPerfQa=D:\srcuf64bit\_Package\ClientPerformanceSafe-20261017\QA"
cl /nologo /EHsc /O2 /MD /W4 "D:\srcuf\Tests\ClientFramePacingTests.cpp" /Fe"%ranPerfQa%\ClientFramePacingTests.exe" /Fo"%ranPerfQa%\ClientFramePacingTests.obj" /link user32.lib
if errorlevel 1 exit /b 1
"%ranPerfQa%\ClientFramePacingTests.exe"
exit /b %errorlevel%
