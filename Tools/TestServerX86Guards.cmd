@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars32.bat"
if errorlevel 1 exit /b 1
cl /nologo /EHsc /W4 /Od /RTC1 /MDd /D_DEBUG /D_ITERATOR_DEBUG_LEVEL=2 /I"D:\srcuf\_Package\ServerFullRebuild-x86-20261016\QA" "D:\srcuf\Tests\EventScheduleSafetyTests.cpp" /Fe"D:\srcuf\_Package\ServerFullRebuild-x86-20261016\QA\EventScheduleSafetyTests-x86.exe" /Fo"D:\srcuf\_Package\ServerFullRebuild-x86-20261016\QA\EventScheduleSafetyTests-x86.obj"
if errorlevel 1 exit /b 1
"D:\srcuf\_Package\ServerFullRebuild-x86-20261016\QA\EventScheduleSafetyTests-x86.exe"
if errorlevel 1 exit /b 1
exit /b 0
