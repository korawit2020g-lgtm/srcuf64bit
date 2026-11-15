@echo off
setlocal
set "ranRunRoot=%~dp0.."
set "ranRunArch=%~1"
set "ranRunConfig=%~2"
if "%ranRunArch%"=="" set "ranRunArch=x64"
if "%ranRunConfig%"=="" set "ranRunConfig=Release"
if not "%ranRunArch%"=="x86" if not "%ranRunArch%"=="x64" exit /b 2
if not "%ranRunConfig%"=="Release" if not "%ranRunConfig%"=="Debug" exit /b 2
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat" %ranRunArch%
if errorlevel 1 exit /b 1
set "ranRunOut=%ranRunRoot%\_Build\RanLife-Integrated\%ranRunArch%\%ranRunConfig%"
if not exist "%ranRunOut%" mkdir "%ranRunOut%"
if errorlevel 1 exit /b 1
pushd "%ranRunOut%"
if errorlevel 1 exit /b 1
powershell -NoProfile -ExecutionPolicy Bypass -File "%ranRunRoot%\Tools\ExtractRanLifeRunTest.ps1" -Output "%ranRunOut%\RanLifeRunUnderTest.inc" > run-build.log 2>&1
if errorlevel 1 goto failed
set "ranRunFlags=/O2 /MD"
if "%ranRunConfig%"=="Debug" set "ranRunFlags=/Od /RTC1 /MDd /D_DEBUG"
cl /nologo /EHsc %ranRunFlags% /W4 /WX /GR- /I"%ranRunOut%" "%ranRunRoot%\Tests\RanLifeRunModeTests.cpp" /FeRanLifeRunModeTests.exe >> run-build.log 2>&1
if errorlevel 1 goto failed
RanLifeRunModeTests.exe > run-tests.log 2>&1
set "ranRunExit=%errorlevel%"
type run-tests.log
popd
exit /b %ranRunExit%
:failed
type run-build.log
popd
exit /b 1
