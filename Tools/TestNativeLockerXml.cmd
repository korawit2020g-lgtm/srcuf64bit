@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars32.bat"
if errorlevel 1 exit /b 1
set "ranLockerQa=D:\srcuf64bit\_Package\ClientLocker6x6Fix-20261016\QA"
cl /nologo /EHsc /MD /O2 /Gy /utf-8 /D_CRT_SECURE_NO_WARNINGS /I"D:\srcuf64bit\Lib_Engine\GUInterface" /I"%ranLockerQa%\native-xml" "D:\srcuf\Tests\NativeLockerXmlTests.cpp" "%ranLockerQa%\native-xml\tinyxml.cpp" "%ranLockerQa%\native-xml\tinyxmlparser.cpp" "%ranLockerQa%\native-xml\tinyxmlerror.cpp" "%ranLockerQa%\native-xml\GuiCrypto.cpp" /Fe"%ranLockerQa%\NativeLockerXmlTests.exe" /Fo"%ranLockerQa%\native-xml\\" /link /OPT:REF
if errorlevel 1 exit /b 1
"%ranLockerQa%\NativeLockerXmlTests.exe" "D:\srcuf64bit\_Package\ClientLocker6x6Fix-20261016\Client\Data\Gui\uiinnercfg02.xml"
exit /b %errorlevel%
