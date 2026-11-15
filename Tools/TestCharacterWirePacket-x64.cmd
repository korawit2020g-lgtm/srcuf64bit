@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat" x64
if errorlevel 1 exit /b 1
cd /d D:\srcuf64bit\Lib_Client
cl /nologo /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS /I"." /I".\NpcTalk" /I".\G-Logic" /I"..\Lib_Network" /I"..\Lib_Engine" /I"..\Lib_Engine\Common" /I"..\Lib_Engine\DxCommon" /I"..\Lib_Engine\DxCommon9" /I"..\Lib_Engine\DxEffect" /I"..\Lib_Engine\DxEffect\Char" /I"..\Lib_Engine\DxEffect\EffAni" /I"..\Lib_Engine\DxEffect\EffKeep" /I"..\Lib_Engine\DxEffect\EffProj" /I"..\Lib_Engine\DxEffect\Single" /I"..\Lib_Engine\Dxframe" /I"..\Lib_Engine\DxOctree" /I"..\Lib_Engine\DxSound" /I"..\Lib_Engine\G-Logic" /I"..\Lib_Engine\GUInterface" /I"..\Lib_Engine\Meshs" /I"..\Lib_Engine\NaviMesh" /I"..\Lib_Engine\Utils" /I"..\Lib_Helper" /I"..\Lib_ClientUI" /I"..\Lib_ClientUI\Interface" /I"..\=DXInclude" /I"..\=Include" /I"..\=Lua\include" /I"..\=TbbLib\include" /I"..\=ZLIB" /I"..\=boost" "D:\srcuf64bit\Tests\CharacterWirePacketFixture.cpp" /Fe"D:\srcuf64bit\_Package\ServerCharWireFix-x64-20261016\QA\WireFixture-x64.exe" /Fo"D:\srcuf64bit\_Package\ServerCharWireFix-x64-20261016\QA\WireFixture-x64.obj" /link /OPT:REF /LIBPATH:"D:\srcuf64bit\=Library\x64" /NODEFAULTLIB:lzo2.lib /NODEFAULTLIB:ggsrvlib.lib /NODEFAULTLIB:tbb.lib /NODEFAULTLIB:lua50.lib
if errorlevel 1 exit /b 1
"D:\srcuf64bit\_Package\ServerCharWireFix-x64-20261016\QA\WireFixture-x64.exe" "D:\srcuf64bit\_Package\ServerCharWireFix-x64-20261016\QA\packet-x64.bin"
exit /b %errorlevel%
