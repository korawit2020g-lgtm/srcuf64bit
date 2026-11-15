@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b 1
cl /nologo /EHsc /W4 /O2 /I"D:\srcuf64bit\_Package\ServerAgentClubWarEndFix-20261016\QA" "D:\srcuf\Tests\ClubWarEndOrderTests.cpp" /Fe"D:\srcuf64bit\_Package\ServerAgentClubWarEndFix-20261016\QA\ClubWarEndOrderTests.exe" /Fo"D:\srcuf64bit\_Package\ServerAgentClubWarEndFix-20261016\QA\ClubWarEndOrderTests.obj"
if errorlevel 1 exit /b 1
"D:\srcuf64bit\_Package\ServerAgentClubWarEndFix-20261016\QA\ClubWarEndOrderTests.exe"
exit /b %errorlevel%
