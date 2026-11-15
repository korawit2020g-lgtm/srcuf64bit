param([string]$Output='D:\srcuf\_Build\RanLife-Mode-Rebirth-Tests',[string]$SourceFile='')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
if(-not $SourceFile){$SourceFile=Join-Path $taskRoot 'Lib_Client\G-Logic\GLCharMsg.cpp'}
$taskSource=[IO.File]::ReadAllText($SourceFile)
$taskStart=$taskSource.IndexOf('inline HRESULT GLChar::MsgReqReBirth (')
$taskFinish=$taskSource.IndexOf('inline HRESULT GLChar::MsgReqRevive (',$taskStart)
if($taskStart -lt 0 -or $taskFinish -le $taskStart){throw 'Rebirth source bounds not found'}
New-Item -ItemType Directory -Force -Path $Output | Out-Null
[IO.File]::WriteAllText((Join-Path $Output 'RanLifeModeRebirthUnderTest.inc'),$taskSource.Substring($taskStart,$taskFinish-$taskStart),[Text.Encoding]::UTF8)
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskTest=Join-Path $taskRoot 'Tests\RanLifeModeRebirthTests.cpp'
$taskCommand='call "{0}" x64 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{1}" "{2}" /Fo"{1}\test.obj" /Fe"{1}\test.exe" && "{1}\test.exe"' -f $taskVC,$Output,$taskTest
& cmd /d /s /c $taskCommand
if($LASTEXITCODE -ne 0){throw 'Scoped rebirth regression failed'}
