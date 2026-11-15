@echo off
setlocal
set "VSDEV=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat"
if not exist "%VSDEV%" exit /b 2
call "%VSDEV%" x86 >nul || exit /b 3
if not exist "%TEMP%\RanLifeM4Tests" mkdir "%TEMP%\RanLifeM4Tests"
cl /nologo /EHsc /W4 /Fo"%TEMP%\RanLifeM4Tests\\" /Fe"%TEMP%\RanLifeM4Tests\RanLifeM4Tests.exe" "%~dp0RanLifeM4Tests.cpp" || exit /b 4
"%TEMP%\RanLifeM4Tests\RanLifeM4Tests.exe"
exit /b %errorlevel%
