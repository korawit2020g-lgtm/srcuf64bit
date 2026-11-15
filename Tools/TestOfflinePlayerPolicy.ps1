param(
    [string]$Output='F:\srcuf64bit\standalone-tests\OfflinePlayer-Policy',
    [ValidateSet('x64','x86','both')][string]$Architecture='both'
)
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
$relative='Lib_Client\G-Logic\GLBotSystem\OfflinePlayerPolicy.h'
$primary=Join-Path $root $relative
'Independent source mirror comparison: NOT PERFORMED; testing only the staged F policy header.'
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
if(!(Test-Path -LiteralPath $vc)){throw "Compiler environment not found: $vc"}
$test=Join-Path $root 'Tests\OfflinePlayerPolicyTests.cpp'
$architectures=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
foreach($target in $architectures){
    $targetOutput=Join-Path $Output $target
    $cursor=$targetOutput
    while ($cursor) {
        if ((Test-Path -LiteralPath $cursor) -and ((Get-Item -LiteralPath $cursor -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw 'Reparse output prohibited.' }
        $cursor=[IO.Path]::GetDirectoryName($cursor.TrimEnd('\'))
    }
    if ((Test-Path -LiteralPath $targetOutput) -and @(Get-ChildItem -LiteralPath $targetOutput -Force | Where-Object { $_.Attributes -band [IO.FileAttributes]::ReparsePoint }).Count) { throw 'Reparse output child prohibited.' }
    New-Item -ItemType Directory -Force -Path $targetOutput|Out-Null
    $exe=Join-Path $targetOutput 'OfflinePlayerPolicyTests.exe'
    $obj=Join-Path $targetOutput 'OfflinePlayerPolicyTests.obj'
    $command='call "{0}" {1} -vcvars_ver=14.50 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- "{2}" /Fo"{3}" /Fe"{4}" && "{4}"' -f $vc,$target,$test,$obj,$exe
    Push-Location -LiteralPath $targetOutput
    try { & cmd /d /s /c $command } finally { Pop-Location }
    if($LASTEXITCODE -ne 0){throw "OfflinePlayer policy regression ($target) failed"}
    "OfflinePlayer policy $target /W4 /WX: PASS"
}
'Scope: C++03-compatible unintegrated lifecycle policy only. No Client/Agent/Field build, DB mutation, disconnect/login, AFK rewards, offline Bot, restart resume or live-game test.'
