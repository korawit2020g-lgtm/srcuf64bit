param(
    [string]$Stage='D:\srcuf\_Package\ชีวิตของแรน\M5.8-TownTrial-20261020',
    [string]$Baseline='D:\srcuf\_Package\ชีวิตของแรน\M5.7.1-StarterJobBoxes-25691020-150717'
)
$ErrorActionPreference='Stop'
$source='D:\srcuf64bit'
$msbuild='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$overrides=Join-Path $PSScriptRoot 'RanLifeTownBuild.targets'
if(-not [IO.Path]::GetFullPath($Stage).StartsWith('D:\srcuf\_Package\ชีวิตของแรน\',[StringComparison]::OrdinalIgnoreCase) -or
    -not (Test-Path -LiteralPath "$Stage\Before")){throw 'Use a versioned, backed-up package stage'}
if([IO.Path]::GetFullPath($Stage) -eq [IO.Path]::GetFullPath($Baseline)){throw 'Never overwrite baseline'}
if((Get-FileHash -Algorithm SHA256 -LiteralPath "$Baseline\Server\ServerField_1.exe").Hash -ne
    'E020B8A14C2A859BA361A6408890BE715B87204D29E0DE8A34687CA89AA243EF'){throw 'Expected verified M5.7.1 baseline'}
$guardPaths=@("$Baseline\Server\ServerField_1.exe","$Baseline\Build\Lib_Client\Lib_Client.lib")
$guardPaths+=@(Get-ChildItem -LiteralPath "$source\_Bin\x64\Release" -File |
    Where-Object {$_.Extension -in '.exe','.dll'} | Select-Object -ExpandProperty FullName)
$guards=@($guardPaths | ForEach-Object {[pscustomobject]@{Path=$_;Hash=(Get-FileHash -LiteralPath $_).Hash}})
$guards | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath "$Stage\QA\original-output-hashes.json" -Encoding utf8
try {
    if(-not (Test-Path -LiteralPath "$Stage\Build\Lib_Client\Lib_Client.lib")){
        & robocopy "$Baseline\Build" "$Stage\Build" /E /COPY:DAT /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
        if($LASTEXITCODE -ge 8){throw 'Baseline intermediate copy failed'}
    }
    $env:_CL_='/Gm-'
    $common=@('/p:Configuration=Release','/p:Platform=x64',"/p:SolutionDir=$source\",
        '/p:BuildProjectReferences=false',"/p:RanLifeOutputRoot=$Stage",
        "/p:ForceImportAfterCppTargets=$overrides",'/p:PostBuildEventUseInBuild=false',
        '/v:quiet','/nologo','/clp:ErrorsOnly;Summary')
    # Keep the original PCH object for unchanged baseline objects. New objects
    # compile without a PCH so two incompatible PCH signatures are never mixed.
    Copy-Item -LiteralPath "$Baseline\Build\Lib_Client\obj\stdafx.obj" -Destination "$Stage\Build\Lib_Client\obj\stdafx.obj"
    foreach($file in @('G-Logic\GLGaeaServer.cpp','G-Logic\RanLife\RanLifeField.cpp',
        'G-Logic\RanLife\RanLifeHuntField.cpp','G-Logic\RanLife\RanLifePopulationField.cpp',
        'G-Logic\RanLife\RanLifeIntegratedField.cpp')){
        $name=[IO.Path]::GetFileNameWithoutExtension($file)
        $compileArgs=$common+@('/t:ClCompile',"/p:SelectedFiles=$file",'/p:SelectedFilesBuildPCH=false',
            "/flp:LogFile=$Stage\QA\compile-$name.log;Verbosity=normal")
        & $msbuild "$source\Lib_Client\Lib_Client.vcxproj" @compileArgs
        if($LASTEXITCODE -ne 0){throw "Selective compile failed: $file"}
    }
    $listCommand='call "{0}" x64 >nul && lib.exe /nologo /LIST "{1}\Build\Lib_Client\Lib_Client.lib"' -f $vc,$Baseline
    $members=@(& cmd /d /s /c $listCommand)
    if($LASTEXITCODE -ne 0){throw 'Cannot inspect baseline archive'}
    $members | Set-Content -LiteralPath "$Stage\QA\baseline-archive-members.txt" -Encoding utf8
    $objects=@(Get-ChildItem -LiteralPath "$Stage\Build\Lib_Client\obj" -File -Filter '*.obj')
    $memberNames=@($members | Where-Object {$_ -match '\.obj$'} | ForEach-Object {[IO.Path]::GetFileName($_.Trim())})
    if($memberNames.Count -ne $objects.Count){throw "Archive/object count mismatch: $($memberNames.Count)/$($objects.Count)"}
    foreach($member in $memberNames){if(-not (Test-Path -LiteralPath "$Stage\Build\Lib_Client\obj\$member")){throw "Missing baseline object: $member"}}
    # Archive ALL baseline objects, not just the selectively recompiled subset.
    $response=Join-Path $Stage 'QA\lib-client-objects.rsp'
    [IO.File]::WriteAllLines($response,[string[]]@($objects | ForEach-Object {'"'+$_.FullName+'"'}),[Text.Encoding]::Unicode)
    $archiveCommand='call "{0}" x64 >nul && lib.exe /nologo /OUT:"{1}\Build\Lib_Client\Lib_Client.lib" @"{2}"' -f $vc,$Stage,$response
    & cmd /d /s /c $archiveCommand 2>&1 | Tee-Object -FilePath "$Stage\QA\archive.log"
    if($LASTEXITCODE -ne 0){throw 'Client library archive failed'}
    $fieldArgs=$common+@('/t:Build',"/flp:LogFile=$Stage\QA\server-build.log;Verbosity=normal")
    & $msbuild "$source\ServerField\ServerField.vcxproj" @fieldArgs
    if($LASTEXITCODE -ne 0){throw 'Field relink/build failed'}
    Get-FileHash -Algorithm SHA256 -LiteralPath "$Stage\Build\ServerField\ServerField.exe"
} finally {
    foreach($old in $guards){if((Get-FileHash -LiteralPath $old.Path).Hash -ne $old.Hash){throw "Unexpected baseline/standard binary mutation: $($old.Path)"}}
}
