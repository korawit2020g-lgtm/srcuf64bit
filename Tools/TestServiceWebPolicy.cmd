@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars32.bat"
if errorlevel 1 exit /b 1
cl /nologo /EHsc /W4 "D:\srcuf\Tests\ServiceWebPolicyTests.cpp" /Fe"D:\srcuf64bit\_Package\ClientTopupRefresh-NoWebRank-20261016\QA\ServiceWebPolicyTests.exe" /Fo"D:\srcuf64bit\_Package\ClientTopupRefresh-NoWebRank-20261016\QA\ServiceWebPolicyTests.obj"
if errorlevel 1 exit /b 1
"D:\srcuf64bit\_Package\ClientTopupRefresh-NoWebRank-20261016\QA\ServiceWebPolicyTests.exe"
exit /b %errorlevel%
