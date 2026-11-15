@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars32.bat"
if errorlevel 1 exit /b 1
set "ranRenderQa=D:\srcuf64bit\_Package\ClientRenderOptimize-20261017\QA"
cl /nologo /EHsc /O2 /MD /W4 "D:\srcuf\Tests\ClientFramePacingTests.cpp" /Fe"%ranRenderQa%\ClientFramePacingTests.exe" /Fo"%ranRenderQa%\ClientFramePacingTests.obj" /link user32.lib
if errorlevel 1 exit /b 1
"%ranRenderQa%\ClientFramePacingTests.exe"
exit /b %errorlevel%
