@echo off
setlocal
set "ranLifeRoot=%~dp0.."
set "ranLifeArch=%~1"
if "%ranLifeArch%"=="" set "ranLifeArch=x86"
if not "%ranLifeArch%"=="x86" if not "%ranLifeArch%"=="x64" exit /b 2
set "ranLifeConfig=%~2"
if "%ranLifeConfig%"=="" set "ranLifeConfig=Release"
if not "%ranLifeConfig%"=="Release" if not "%ranLifeConfig%"=="Debug" exit /b 2
set "ranLifeVcVars=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat"
if not exist "%ranLifeVcVars%" (
    echo Visual C++ build tools not found. Set ranLifeVcVars in this test launcher.
    exit /b 2
)
call "%ranLifeVcVars%" %ranLifeArch%
if errorlevel 1 exit /b 1
set "ranLifeQa=%ranLifeRoot%\_Build\RanLife-Phase0-20261017\%ranLifeArch%\%ranLifeConfig%"
if not exist "%ranLifeQa%" mkdir "%ranLifeQa%"
if errorlevel 1 exit /b 1
pushd "%ranLifeQa%"
if errorlevel 1 exit /b 1
set "ranLifeFlags=/O2 /MD"
if "%ranLifeConfig%"=="Debug" set "ranLifeFlags=/Od /RTC1 /MDd /D_DEBUG"
cl /nologo /EHsc %ranLifeFlags% /W4 /WX /GR- /DRAN_LIFE_STANDALONE /I"%ranLifeRoot%\Tests\RanLifeSupport" "%ranLifeRoot%\Tests\RanLifeTests.cpp" "%ranLifeRoot%\Lib_Client\G-Logic\RanLife\RanLife.cpp" /FeRanLifeTests.exe > build.log 2>&1
if errorlevel 1 (
    type build.log
    popd
    exit /b 1
)
type build.log
RanLifeTests.exe > tests.log 2>&1
set "ranLifeTestExit=%errorlevel%"
type tests.log
if not "%ranLifeTestExit%"=="0" (
    popd
    exit /b %ranLifeTestExit%
)
cl /nologo /EHsc %ranLifeFlags% /W4 /WX /GR- /DRAN_LIFE_STANDALONE /I"%ranLifeRoot%\Tests\RanLifeSupport" "%ranLifeRoot%\Tests\RanLifePilotTests.cpp" "%ranLifeRoot%\Lib_Client\G-Logic\RanLife\RanLife.cpp" /FeRanLifePilotTests.exe >> build.log 2>&1
if errorlevel 1 (
    type build.log
    popd
    exit /b 1
)
RanLifePilotTests.exe > pilot-tests.log 2>&1
set "ranLifeTestExit=%errorlevel%"
type pilot-tests.log
if not "%ranLifeTestExit%"=="0" (
    popd
    exit /b %ranLifeTestExit%
)
cl /nologo /EHsc %ranLifeFlags% /W4 /WX /GR- "%ranLifeRoot%\Tests\RanLifeNamesTests.cpp" /FeRanLifeNamesTests.exe >> build.log 2>&1
if errorlevel 1 (
    type build.log
    popd
    exit /b 1
)
RanLifeNamesTests.exe > names-tests.log 2>&1
set "ranLifeTestExit=%errorlevel%"
type names-tests.log
if not "%ranLifeTestExit%"=="0" (
    popd
    exit /b %ranLifeTestExit%
)
cl /nologo /EHsc %ranLifeFlags% /W4 /WX /GR- "%ranLifeRoot%\Tests\RanLifeHuntTests.cpp" /FeRanLifeHuntTests.exe >> build.log 2>&1
if errorlevel 1 (
    type build.log
    popd
    exit /b 1
)
RanLifeHuntTests.exe > hunt-tests.log 2>&1
set "ranLifeTestExit=%errorlevel%"
type hunt-tests.log
if not "%ranLifeTestExit%"=="0" (
    popd
    exit /b %ranLifeTestExit%
)
cl /nologo /EHsc %ranLifeFlags% /W4 /WX /GR- "%ranLifeRoot%\Tests\RanLifePopulationTests.cpp" /FeRanLifePopulationTests.exe >> build.log 2>&1
if errorlevel 1 (
    type build.log
    popd
    exit /b 1
)
RanLifePopulationTests.exe > population-tests.log 2>&1
set "ranLifeTestExit=%errorlevel%"
type population-tests.log
if not "%ranLifeTestExit%"=="0" (
    popd
    exit /b %ranLifeTestExit%
)
cl /nologo /EHsc %ranLifeFlags% /W4 /WX /GR- "%ranLifeRoot%\Tests\RanLifeCapacityTests.cpp" /FeRanLifeCapacityTests.exe >> build.log 2>&1
if errorlevel 1 (
    type build.log
    popd
    exit /b 1
)
RanLifeCapacityTests.exe > capacity-tests.log 2>&1
set "ranLifeTestExit=%errorlevel%"
type capacity-tests.log
if not "%ranLifeTestExit%"=="0" (
    popd
    exit /b %ranLifeTestExit%
)
powershell -NoProfile -ExecutionPolicy Bypass -File "%ranLifeRoot%\Tools\ExtractRanLifeRewardTest.ps1" -Output "%ranLifeQa%\RanLifeRewardUnderTest.inc" >> build.log 2>&1
if errorlevel 1 (
    type build.log
    popd
    exit /b 1
)
cl /nologo /EHsc %ranLifeFlags% /W4 /WX /GR- /I"%ranLifeQa%" "%ranLifeRoot%\Tests\RanLifeRewardTests.cpp" /FeRanLifeRewardTests.exe >> build.log 2>&1
if errorlevel 1 (
    type build.log
    popd
    exit /b 1
)
RanLifeRewardTests.exe > reward-tests.log 2>&1
set "ranLifeTestExit=%errorlevel%"
type reward-tests.log
popd
exit /b %ranLifeTestExit%
