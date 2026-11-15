@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b 1
cl /nologo /EHsc /W4 /Od /RTC1 /MDd /D_DEBUG /D_ITERATOR_DEBUG_LEVEL=2 /I"D:\srcuf64bit\_Package\EventScheduleSafety-20261016\QA" "D:\srcuf\Tests\EventScheduleSafetyTests.cpp" /Fe"D:\srcuf64bit\_Package\EventScheduleSafety-20261016\QA\EventScheduleSafetyTests.exe" /Fo"D:\srcuf64bit\_Package\EventScheduleSafety-20261016\QA\EventScheduleSafetyTests.obj"
if errorlevel 1 exit /b 1
"D:\srcuf64bit\_Package\EventScheduleSafety-20261016\QA\EventScheduleSafetyTests.exe"
exit /b %errorlevel%
