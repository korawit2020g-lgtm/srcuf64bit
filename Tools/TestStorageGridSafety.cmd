@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars32.bat"
if errorlevel 1 exit /b 1
cl /nologo /EHsc /W4 /utf-8 /I"%~1" "D:\srcuf\Tests\StorageGridSafetyTests.cpp" /Fe"%~1\StorageGridSafetyTests.exe" /Fo"%~1\StorageGridSafetyTests.obj"
if errorlevel 1 exit /b 1
"%~1\StorageGridSafetyTests.exe"
exit /b %errorlevel%
