@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars32.bat"
if errorlevel 1 exit /b 1
set "ranEffectQa=D:\srcuf64bit\_Package\ClientRenderOptimize-20261017\QA"
if not "%~1"=="" set "ranEffectQa=%~1"
set "INCLUDE=%INCLUDE%;D:\srcuf\=DXInclude"
cl /nologo /EHsc /O2 /MD /W4 /wd4828 /DNDEBUG /utf-8 /I"D:\srcuf\Lib_Engine\Common" /I"D:\srcuf\Lib_Engine\DxCommon" /I"%ranEffectQa%" "D:\srcuf\Tests\EffectNativePixelTests.cpp" /Fe"%ranEffectQa%\EffectNativePixelTests.exe" /Fo"%ranEffectQa%\EffectNativePixelTests.obj" /link d3d9.lib user32.lib
if errorlevel 1 exit /b 1
"%ranEffectQa%\EffectNativePixelTests.exe"
if errorlevel 1 exit /b 1
"%ranEffectQa%\EffectNativePixelTests.exe" mixed
exit /b %errorlevel%
