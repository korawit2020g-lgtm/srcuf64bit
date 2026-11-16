#requires -Version 5.1
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$SourceRoot,
    [Parameter(Mandatory=$true)][string]$OutputRoot,
    [ValidateSet('both','x86','x64')][string]$Architecture='both',
    [Parameter(Mandatory=$true)][string]$VcVarsAll,
    [Parameter(Mandatory=$true)][string]$ToolsetVersion,
    [string]$GameDataRoot=''
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$SourceRoot=[IO.Path]::GetFullPath($SourceRoot).TrimEnd('\')
$OutputRoot=[IO.Path]::GetFullPath($OutputRoot).TrimEnd('\')
if(-not $OutputRoot.StartsWith($SourceRoot+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Armor test output must stay under the source checkout.'}
foreach($path in @($SourceRoot,$OutputRoot,$VcVarsAll,$GameDataRoot)){
    if($path -match '[%"!\r\n]'){throw 'Test paths contain unsupported command expansion characters.'}
}
$utf8=New-Object Text.UTF8Encoding($false)
$results=New-Object 'Collections.Generic.List[object]'
$sourceHashes=@{}
$liveHashes=@{}
$exitCode=2
$setupError=$null
New-Item -ItemType Directory -Path $OutputRoot | Out-Null
$summaryPath=Join-Path $OutputRoot 'summary.json'

function Hash-File([string]$Path){return (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToLowerInvariant()}
function Run-Child([string]$File,[string[]]$Arguments,[string]$Log,[int]$Timeout=300000){
    $start=New-Object Diagnostics.ProcessStartInfo
    $start.FileName=$File
    $start.Arguments=($Arguments | ForEach-Object {'"'+$_+'"'}) -join ' '
    $start.WorkingDirectory=$OutputRoot
    $start.UseShellExecute=$false;$start.CreateNoWindow=$true
    $start.RedirectStandardOutput=$true;$start.RedirectStandardError=$true
    $process=New-Object Diagnostics.Process
    $process.StartInfo=$start
    try{
        if(-not $process.Start()){throw 'Cannot start native test child.'}
        $stdout=$process.StandardOutput.ReadToEndAsync();$stderr=$process.StandardError.ReadToEndAsync()
        if(-not $process.WaitForExit($Timeout)){$process.Kill();$process.WaitForExit();throw ('Native test timed out: '+$File)}
        $text=$stdout.GetAwaiter().GetResult()+$stderr.GetAwaiter().GetResult()
        [IO.File]::WriteAllText($Log,$text,$utf8)
        return [int]$process.ExitCode
    }finally{$process.Dispose()}
}
function Add-Result([string]$Name,[string]$Arch,[bool]$Passed,[string]$Log,[string]$Detail=''){
    $results.Add([pscustomobject]@{name=$Name;architecture=$Arch;status=$(if($Passed){'PASS'}else{'FAIL'});runLog=$Log;detail=$Detail})
    Write-Output ($(if($Passed){'PASS'}else{'FAIL'})+' '+$Name+' '+$Arch)
}
function Build-Probe([string]$Arch,[string]$Name){
    $out=Join-Path $OutputRoot $Arch
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    $project=[xml][IO.File]::ReadAllText((Join-Path $SourceRoot 'Lib_Client\Lib_Client.vcxproj'))
    $ns=New-Object Xml.XmlNamespaceManager($project.NameTable)
    $ns.AddNamespace('p','http://schemas.microsoft.com/developer/msbuild/2003')
    $includes=$project.SelectNodes('//p:ItemDefinitionGroup/p:ClCompile/p:AdditionalIncludeDirectories',$ns)[0].InnerText
    $includeArgs=@('/I"%WindowsSdkDir%Include\%WindowsSDKVersion%shared"','/I"%WindowsSdkDir%Include\%WindowsSDKVersion%um"',
            '/I"%WindowsSdkDir%Include\%WindowsSDKVersion%ucrt"','/I"%WindowsSdkDir%Include\%WindowsSDKVersion%winrt"')
    foreach($include in $includes.Split(';')){
        if($include -and $include -notmatch '^%\('){
            if($include -match '\$\('){throw 'Unresolved project include macro.'}
            $includeArgs+='/I"'+[IO.Path]::GetFullPath((Join-Path (Join-Path $SourceRoot 'Lib_Client') $include)).TrimEnd('\')+'"'
        }
    }
    if($Arch -eq 'x64'){
        $libs=@('_Build\x64\Release\Lib_Client\Lib_Client.lib','_Build\x64\Release\Lib_ClientUI\Lib_ClientUI.lib',
                '_Build\x64\Release\Lib_Network\Lib_Network.lib','_Build\x64\Release\Lib_Engine\Lib_Engine.lib',
                '_Build\x64\Release\Lib_Helper\Lib_Helper.lib','=ZLIB\x64\Unzip64.lib','=ZLIB\x64\zlibstat64.lib',
                '=Library\x64\lzo2.lib','=Lua\x64\lua50.lib','ThirdParty\ServerX64Compat\x64\Release\ServerX64Compat.lib')
    }else{
        $libs=@('_Build\Release\Lib_Client\Lib_Client.lib','_Build\Release\Lib_ClientUI\Lib_ClientUI.lib',
                '_Build\Release\Lib_Network\Lib_Network.lib','_Build\Release\Lib_Engine\Lib_Engine.lib',
                '_Build\Release\Lib_Helper\Lib_Helper.lib','=ZLIB\Unzip.lib','=ZLIB\Zlibstat.lib','=Library\lzo2.lib',
                '=Lua\lua50.lib','=DXLib\d3dxof.lib','=DXLib\dxerr9.lib','=Library\vorbisfile_static.lib',
                '=Library\ogg_static.lib','=Library\ijl15.lib','=Library\ggsrvlib.lib','=TbbLib\lib\tbb.lib')
    }
    $libs+='ThirdParty\Microsoft.DXSDK.D3DX.9.29.952.3\build\native\release\lib\'+$Arch+'\d3dx9.lib'
    foreach($rel in $libs){
        $file=Join-Path $SourceRoot $rel
        if(-not(Test-Path -LiteralPath $file -PathType Leaf)){throw ('Native test library missing: '+$rel+'. Run Dev.cmd menu 2 or 4 first.')}
        $sourceHashes[$rel]=Hash-File $file
    }
    $libArgs=($libs | ForEach-Object {'"'+(Join-Path $SourceRoot $_)+'"'}) -join ' '
    $flags='/nologo /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS '+($includeArgs -join ' ')
    $link='/OPT:REF /NODEFAULTLIB:LIBCMT.lib /NODEFAULTLIB:LIBC.lib /NODEFAULTLIB:LIBC /NODEFAULTLIB:Zlibstat.lib /NODEFAULTLIB:Unzip.lib /NODEFAULTLIB:ijl15.lib /NODEFAULTLIB:lzo2.lib /NODEFAULTLIB:lua50.lib /NODEFAULTLIB:tbb.lib /NODEFAULTLIB:ggsrvlib.lib /NODEFAULTLIB:../=ZLib/Unzip.lib /NODEFAULTLIB:../=ZLib/Zlibstat.lib /NODEFAULTLIB:../=Library/ijl15.lib legacy_stdio_definitions.lib winmm.lib imm32.lib version.lib ws2_32.lib dsound.lib dinput8.lib d3d9.lib dxguid.lib dbghelp.lib'
    $exe=Join-Path $out ($Name+'.exe');$cmd=Join-Path $out ($Name+'-compile.cmd')
    $lines=@('@echo off',('call "'+$VcVarsAll+'" '+$Arch+' -vcvars_ver='+$ToolsetVersion+' >nul'),
             'if errorlevel 1 exit /b 90',('cl '+$flags+' "'+(Join-Path $SourceRoot ('Tests\'+$Name+'.cpp'))+'" /Fo"'+(Join-Path $out ($Name+'.obj'))+'" /Fe"'+$exe+'" /link '+$libArgs+' '+$link),'exit /b %errorlevel%')
    [IO.File]::WriteAllText($cmd,($lines -join "`r`n"),[Text.Encoding]::ASCII)
    # cmd.exe /c needs its outer quote pair retained on Windows PowerShell 5.1.
    $start=New-Object Diagnostics.ProcessStartInfo
    $start.FileName=$env:ComSpec;$start.Arguments='/d /s /c ""'+$cmd+'""';$start.WorkingDirectory=$out
    $start.UseShellExecute=$false;$start.CreateNoWindow=$true;$start.RedirectStandardOutput=$true;$start.RedirectStandardError=$true
    $process=New-Object Diagnostics.Process;$process.StartInfo=$start
    try{
        if(-not $process.Start()){throw 'Cannot start native test compiler.'}
        $stdout=$process.StandardOutput.ReadToEndAsync();$stderr=$process.StandardError.ReadToEndAsync();$process.WaitForExit()
        [IO.File]::WriteAllText((Join-Path $out ($Name+'-compile.log')),($stdout.GetAwaiter().GetResult()+$stderr.GetAwaiter().GetResult()),$utf8)
        if($process.ExitCode -ne 0){throw ('Native test compile failed: '+$Name+' '+$Arch+'; see '+$out)}
    }finally{$process.Dispose()}
    Copy-Item -LiteralPath (Join-Path $SourceRoot ('ThirdParty\Microsoft.DXSDK.D3DX.9.29.952.3\build\native\release\bin\'+$Arch+'\D3DX9_43.dll')) -Destination $out -Force
    return $exe
}
function Snapshot-LiveData([string]$Root,[string]$Contracts){
    $Root=[IO.Path]::GetFullPath($Root).TrimEnd('\')
    if(-not(Test-Path -LiteralPath $Root -PathType Container)){throw ('Configured game data root is missing: '+$Root)}
    $snapshot=Join-Path $OutputRoot 'live-snapshot'
    $files=@('Data\Glogic\item.isf','Data\Glogic\crow.mnsf','Data\Glogic\ItemMix.ims','Data\Glogic\glogic.rcc','Data\glogicserver\glogicserver.rcc')
    foreach($line in [IO.File]::ReadAllLines((Join-Path $Contracts 'CrowBindings.tsv'))){
        if(-not $line.Trim() -or $line.StartsWith('#')){continue}
        $parts=$line -split '\s+',3
        if($parts.Count -ne 3){throw 'Invalid Crow binding contract.'}
        foreach($name in $parts[2].Split(';')){
            if(-not $name){continue}
            if($name -match '[/\\:]|\.\.'){throw 'Unsafe bound genitem filename.'}
            $files+='Data\glogicserver\'+$name
        }
    }
    foreach($rel in ($files | Sort-Object -Unique)){
        $source=Join-Path $Root $rel
        if(-not(Test-Path -LiteralPath $source -PathType Leaf)){throw ('Configured game data input missing: '+$source)}
        if((Get-Item -LiteralPath $source).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Game input cannot be a reparse point.'}
        $liveHashes[$source]=Hash-File $source
        $dest=Join-Path $snapshot $rel;New-Item -ItemType Directory -Path (Split-Path -Parent $dest) -Force | Out-Null
        Copy-Item -LiteralPath $source -Destination $dest
        if((Hash-File $dest) -ne $liveHashes[$source]){throw 'Live data changed while taking read-only snapshot.'}
    }
    return $snapshot
}

try{
    $fixture=Join-Path $SourceRoot 'Tests\Fixtures\ArmorRewards'
    $metaPath=Join-Path $fixture 'Fixture-Manifest.json'
    $meta=ConvertFrom-Json ([IO.File]::ReadAllText($metaPath))
    if($meta.schemaVersion -ne 1){throw 'Unsupported armor fixture manifest.'}
    foreach($row in $meta.files){
        if($row.relative -match '(^|[/\\])\.\.([/\\]|$)|:|^[\\/]'){throw 'Unsafe fixture relative path.'}
        $path=Join-Path $fixture $row.relative
        if((Hash-File $path) -ne $row.sha256){throw ('Fixture changed without updating provenance: '+$row.relative)}
        $sourceHashes['Tests/Fixtures/ArmorRewards/'+$row.relative]=Hash-File $path
    }
    foreach($rel in @('Tests\ArmorRewardNativeTests.cpp','Tests\NativeCraftChanceTests.cpp',
                      'Lib_Client\G-Logic\ArmorRewardsCraftPolicy.h','Lib_Client\G-Logic\Global260CraftPolicy.h',
                      'Lib_Client\G-Logic\Global260CraftTransaction.h','Lib_Client\G-Logic\Global260ProductionQuests.h')){
        $sourceHashes[$rel]=Hash-File (Join-Path $SourceRoot $rel)
    }
    $sourceHashes['Tests/Fixtures/ArmorRewards/Fixture-Manifest.json']=Hash-File $metaPath
    $dataRoot=Join-Path $fixture $meta.paths.dataRoot
    $contracts=Join-Path $fixture $meta.paths.contractsRoot
    $quest=Join-Path $fixture $meta.paths.questFolder
    Add-Result 'ArmorFixtureIntegrity' 'shared' $true '' 'Committed isolated fixture hashes verified.'
    $live=$null
    if($GameDataRoot){$live=Snapshot-LiveData $GameDataRoot $contracts}
    $archs=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
    $parity=@{Fixture=@();Live=@()}
    foreach($arch in $archs){
        $dataExe=Build-Probe $arch 'ArmorRewardNativeTests'
        $chanceExe=Build-Probe $arch 'NativeCraftChanceTests'
        foreach($dataset in @('Fixture','Live')){
            if($dataset -eq 'Live' -and -not $live){continue}
            $root=if($dataset -eq 'Live'){$live}else{$dataRoot}
            $items=if($dataset -eq 'Live'){0}else{$meta.counts.items}
            $crows=if($dataset -eq 'Live'){0}else{$meta.counts.crows}
            $recipes=if($dataset -eq 'Live'){0}else{$meta.counts.recipes}
            foreach($mode in @('loose','rcc')){
                $log=Join-Path (Join-Path $OutputRoot $arch) ($dataset+'-'+$mode+'.log')
                $code=Run-Child $dataExe @('verify',$mode,$root,$contracts,[string]$items,[string]$crows,[string]$recipes,[string]$meta.counts.managed,[string]$meta.counts.legacyIngredientAliases) $log
                $nativeText=[IO.File]::ReadAllText($log)
                $expectedPointer=if($arch -eq 'x86'){4}else{8}
                $marker='PASS_ARMOR_REWARD_NATIVE pointerBytes='+$expectedPointer+' mode='+$mode+' '
                if($code -eq 0 -and -not $nativeText.Contains($marker)){$code=1}
                Add-Result ('ArmorRewards'+$dataset+$mode) $arch ($code -eq 0) $log
                if($code -eq 0){
                    # Compare data semantics. PASS metadata deliberately differs:
                    # pointer width is validated above; RCC has two mount checks.
                    $semanticRows=@($nativeText -split '\r?\n' | Where-Object {$_ -match '^(CROW |CROW_TABLE |ITEM_TABLE |MIX_NATIVE_MAPS |MIX key=|MIX_TABLE |GEN |GEN_LEGACY )'})
                    if(-not $semanticRows.Count){throw 'Native reader emitted no semantic parity records.'}
                    $text=($semanticRows | Sort-Object -CaseSensitive) -join "`n"
                    $parity[$dataset]+=[pscustomobject]@{architecture=$arch;mode=$mode;text=$text}
                }
            }
        }
        $log=Join-Path (Join-Path $OutputRoot $arch) 'CraftChanceKeep.log'
        $code=Run-Child $chanceExe @((Join-Path $dataRoot 'Data\Glogic\item.isf'),(Join-Path $dataRoot 'Data\Glogic\ItemMix.ims'),$quest,[string]$meta.counts.items,[string]$meta.counts.managed) $log
        $expectedPointer=if($arch -eq 'x86'){4}else{8}
        if($code -eq 0 -and -not ([IO.File]::ReadAllText($log)).Contains('PASS_ATOMIC_CRAFT_CHANCE pointerBytes='+$expectedPointer+' ')){$code=1}
        Add-Result 'CraftChanceKeep' $arch ($code -eq 0) $log 'Actual inventory transaction, failed/successful rolls, Keep, rollback and quest proof adapter.'
    }
    foreach($dataset in @('Fixture','Live')){
        if($dataset -eq 'Live' -and -not $live){continue}
        $rows=@($parity[$dataset]);$expected=2*$archs.Count
        $equal=$rows.Count -eq $expected
        if($equal){foreach($r in $rows){if($r.text -cne $rows[0].text){$equal=$false}}}
        Add-Result ('ArmorRewards'+$dataset+'Parity') $Architecture $equal '' 'Native reader results agree across loose/RCC and requested architectures.'
    }
    foreach($rel in $sourceHashes.Keys){if((Hash-File (Join-Path $SourceRoot $rel)) -ne $sourceHashes[$rel]){throw ('Source/library/fixture changed during tests: '+$rel)}}
    foreach($path in $liveHashes.Keys){if((Hash-File $path) -ne $liveHashes[$path]){throw ('Live input changed during read-only tests: '+$path)}}
    $exitCode=if(@($results | Where-Object {$_.status -eq 'FAIL'}).Count){1}else{0}
}catch{$setupError=$_.Exception.Message;Write-Output ('ARMOR_SETUP_ERROR '+$setupError);$exitCode=2}
finally{
    $summary=[ordered]@{schemaVersion=1;exitCode=$exitCode;setupError=$setupError;sourceRoot=$SourceRoot;
        architecture=$Architecture;gameDataRoot=$GameDataRoot;passCount=@($results | Where-Object {$_.status -eq 'PASS'}).Count;
        failCount=@($results | Where-Object {$_.status -eq 'FAIL'}).Count;tests=$results.ToArray();
        sourceInputSHA256=$sourceHashes;readOnlyLiveInputSHA256=$liveHashes;
        scope='Offline native drop/mix/Keep fixtures plus optional read-only live data snapshot. No game process, deployment, network or SQL.';
        limits='Quest cases use a production-template proof adapter, not live quest reward delivery or database persistence.'}
    [IO.File]::WriteAllText($summaryPath,($summary | ConvertTo-Json -Depth 12),$utf8)
    Write-Output ('ARMOR_SUMMARY='+$summaryPath)
}
exit $exitCode
