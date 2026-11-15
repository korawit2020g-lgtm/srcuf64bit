param([string]$Output='F:\srcuf64bit\standalone-tests\RanLife-Mode-Wire')
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if ([IO.Path]::GetFullPath($root).TrimEnd('\') -ine 'F:\srcuf64bit') { throw 'Run only the staged F test runner.' }
$Output=[IO.Path]::GetFullPath($Output)
if (-not $Output.StartsWith('F:\srcuf64bit\standalone-tests\',[StringComparison]::OrdinalIgnoreCase) -or $Output -match '[&|<>^%!\"]') { throw 'Test output must remain in fixed F standalone-tests.' }
foreach ($checkedPath in @($root,$Output)) {
    $cursor=$checkedPath
    while ($cursor) {
        if ((Test-Path -LiteralPath $cursor) -and ((Get-Item -LiteralPath $cursor -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw 'Reparse point prohibited.' }
        $cursor=[IO.Path]::GetDirectoryName($cursor.TrimEnd('\'))
    }
}
function Extract-Wire([string]$SourceRoot) {
$latin=[Text.Encoding]::GetEncoding(28591)
$net=$latin.GetString([IO.File]::ReadAllBytes((Join-Path $SourceRoot 'Lib_Network\s_NetGlobal.h')))
$protocol=$latin.GetString([IO.File]::ReadAllBytes((Join-Path $SourceRoot 'Lib_Client\G-Logic\GLContrlServerMsg.h')))
$activeNet=[regex]::Replace($net,'(?s)/\*.*?\*/','')
$base=[regex]::Match($activeNet,'(?m)^#define\s+NET_MSG_BASE\s+\d+').Value
$control=[regex]::Match($activeNet,'(?m)^#define\s+NET_MSG_GCTRL\s+\(NET_MSG_BASE\s*\+\s*\d+\)').Value
$ids=@([regex]::Matches($activeNet,'(?m)^\s*NET_MSG_GM_RANLIFE_(?:C2A|A2F|F2A)\s*=\s*\(NET_MSG_GCTRL\s*\+\s*\d+\),') | ForEach-Object {$_.Value})
if(-not $base -or -not $control -or $ids.Count -ne 3){throw 'Actual wire identifier definitions not found'}
$genericStart=$net.IndexOf('struct NET_MSG_GENERIC')
$genericEnd=$net.IndexOf('typedef NET_MSG_GENERIC*',$genericStart)
$start=$protocol.IndexOf('enum ERANLIFE_GM_ACTION')
$finish=$protocol.IndexOf('// Revert to default structure packing',$start)
if($genericStart -lt 0 -or $genericEnd -le $genericStart -or $start -lt 0 -or $finish -le $start){throw 'Actual wire structures not found'}
$extracted=$base+"`n"+$control+"`nenum EMNET_MSG {`n"+($ids -join "`n")+"`n};`n"+
    $net.Substring($genericStart,$genericEnd-$genericStart)+"`nnamespace GLMSG {`n#pragma pack(push,1)`n"+
    $protocol.Substring($start,$finish-$start)+"`n#pragma pack(pop)`n}`n"
return $extracted
}
$extracted=Extract-Wire $root
'Independent source mirror comparison: NOT PERFORMED; both architectures consume the same staged F declarations.'
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$test=Join-Path $root 'Tests\RanLifeModeWireTests.cpp'
foreach($arch in @('x86','x64')) {
    $directory=Join-Path $Output $arch
    $cursor=$directory
    while ($cursor) {
        if ((Test-Path -LiteralPath $cursor) -and ((Get-Item -LiteralPath $cursor -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw 'Reparse output prohibited.' }
        $cursor=[IO.Path]::GetDirectoryName($cursor.TrimEnd('\'))
    }
    if ((Test-Path -LiteralPath $directory) -and @(Get-ChildItem -LiteralPath $directory -Force | Where-Object { $_.Attributes -band [IO.FileAttributes]::ReparsePoint }).Count) { throw 'Reparse output child prohibited.' }
    New-Item -ItemType Directory -Force -Path $directory | Out-Null
    [IO.File]::WriteAllText((Join-Path $directory 'RanLifeModeWireUnderTest.inc'),$extracted,[Text.Encoding]::UTF8)
    $exe=Join-Path $directory 'RanLifeModeWireTests.exe'
    $command='call "{0}" {1} -vcvars_ver=14.50 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{2}" "{3}" /Fo"{2}\RanLifeModeWireTests.obj" /Fe"{4}" && "{4}"' -f $vc,$arch,$directory,$test,$exe
    Push-Location -LiteralPath $directory
    try { & cmd /d /s /c $command } finally { Pop-Location }
    if($LASTEXITCODE -ne 0){throw "Actual $arch wire regression failed: $LASTEXITCODE"}
}
'Same staged F wire declarations tested on both architectures; independent source mirror was NOT checked. No live network/server execution.'
