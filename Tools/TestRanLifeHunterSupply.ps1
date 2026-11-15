param([string]$Output='F:\srcuf64bit\test-results\HunterSupply',[ValidateSet('x64','x86','both')][string]$Architecture='both')
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($root).TrimEnd('\') -ne 'F:\srcuf64bit' -or -not [IO.Path]::GetFullPath($Output).StartsWith('F:\srcuf64bit\',[StringComparison]::OrdinalIgnoreCase)){throw 'F-only reconstruction test'}
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$project=[xml][IO.File]::ReadAllText((Join-Path $root 'Lib_Client\Lib_Client.vcxproj'))
$ns=[Xml.XmlNamespaceManager]::new($project.NameTable);$ns.AddNamespace('p','http://schemas.microsoft.com/developer/msbuild/2003')
$includes=$project.SelectNodes('//p:ItemDefinitionGroup/p:ClCompile/p:AdditionalIncludeDirectories',$ns)[0].InnerText
$sdk='C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0'
$arguments=@('shared','um','ucrt','winrt')|ForEach-Object{'/I"'+(Join-Path $sdk $_)+'"'}
foreach($include in $includes.Split(';')){if($include -and $include -notmatch '%\('){$arguments+='/I"'+[IO.Path]::GetFullPath((Join-Path (Join-Path $root 'Lib_Client') $include)).TrimEnd('\')+'"'}}
$architectures=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
$source=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeSupplyField.inl'))
$start=$source.IndexOf('inline bool BuyOffer(');$open=$source.IndexOf('{',$start);$depth=0;$body=$null
for($index=$open;$index -lt $source.Length;++$index){if($source[$index] -eq '{'){++$depth}elseif($source[$index] -eq '}'){--$depth;if($depth -eq 0){$body=$source.Substring($start,$index-$start+1);break}}}
if(-not $body){throw 'Native NPC supply buy adapter extraction failed'}
function Supply-Block([string]$marker,[bool]$isStruct=$false){
    $s=$source.IndexOf($marker,[StringComparison]::Ordinal);if($s -lt 0){throw ('Missing supply block '+$marker)}
    $o=$source.IndexOf('{',$s);$d=0
    for($at=$o;$at -lt $source.Length;++$at){
        if($source[$at] -eq '{'){$d++}elseif($source[$at] -eq '}'){$d--;if(!$d){return $source.Substring($s,$at-$s+1)+$(if($isStruct){';'}else{''})}}
    }
    throw ('Unbalanced supply block '+$marker)
}
$returnDetail=(Supply-Block 'struct Runtime' $true)+"`r`nstatic Runtime states[450];`r`n"
foreach($marker in @('inline bool Identity(','inline Runtime* Current(','inline bool TripCurrent(','inline bool Desired(','inline bool Return(')){$returnDetail+=(Supply-Block $marker)+"`r`n"}
$returnMaintain=''
foreach($marker in @('bool IsHunterSupplyBusy(','bool HunterSupplyMatchesDesired(','bool MaintainHunterSupply(','bool MaintainActiveHunterSupply(','bool HunterSupplyRefillDue(')){$returnMaintain+=(Supply-Block $marker)+"`r`n"}
$integrated=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp'))
if($integrated -notmatch '(?s)void MaintainActor.*?HasHunterMobSkillPendingEffects\(field,actor\).*?if \(RanLife::MaintainActiveHunterSupply\(field,actor,now\)\)\s*\{ state\.nextActionTick=now\+RANLIFE_MAINTENANCE_ACTION_DELAY; return; \}.*?MaintainHunterPotions\(field,actor,now\).*?MaintainHunterProgression\(field,actor\).*?TryOpenInventoryBox\(actor\) \|\| TryEquipUpgrade\(actor\)'){
 throw 'Active ammo ownership must precede optional medicine/bootstrap/progression/equipment work'
}
foreach($target in $architectures){
    $directory=Join-Path $Output $target;New-Item -ItemType Directory -Force -Path $directory|Out-Null
    $test=Join-Path $root 'Tests\RanLifeSupplyPolicyTests.cpp'
    $command='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX "{2}" /Fo"{3}\Policy.obj" /Fe"{3}\Policy.exe" && "{3}\Policy.exe" && cl /nologo /c /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS {4} "{5}" /Fo"{3}\HunterSupplyNativeProbe.obj"' -f $vc,$target,$test,$directory,($arguments -join ' '),(Join-Path $root 'Tools\HunterSupplyCompileProbe.cpp')
    & cmd /d /s /c $command
    if($LASTEXITCODE -ne 0){throw "Hunter supply policy/native compile probe failed: $target"}
    [IO.File]::WriteAllText((Join-Path $directory 'RanLifeSupplyBuyUnderTest.inc'),$body,[Text.Encoding]::UTF8)
    $buyTest=Join-Path $root 'Tests\RanLifeSupplyBuyTests.cpp'
    $buyCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /I"{2}" "{3}" /Fo"{2}\Buy.obj" /Fe"{2}\Buy.exe" && "{2}\Buy.exe"' -f $vc,$target,$directory,$buyTest
    & cmd /d /s /c $buyCommand
    if($LASTEXITCODE -ne 0){throw "Hunter supply actual buy adapter tests failed: $target"}
    [IO.File]::WriteAllText((Join-Path $directory 'RanLifeSupplyReturnDetailUnderTest.inc'),$returnDetail,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $directory 'RanLifeSupplyMaintainUnderTest.inc'),$returnMaintain,[Text.Encoding]::UTF8)
    $returnTest=Join-Path $root 'Tests\RanLifeSupplyReturnTests.cpp'
    $returnCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /I"{2}" "{3}" /Fo"{2}\Return.obj" /Fe"{2}\Return.exe" && "{2}\Return.exe"' -f $vc,$target,$directory,$returnTest
    & cmd /d /s /c $returnCommand 2>&1 | Tee-Object -FilePath (Join-Path $directory 'return-tests.log')
    if($LASTEXITCODE -ne 0){throw "Hunter supply actual return/maintenance tests failed: $target"}
}
'Supply source SHA256='+(Get-FileHash -LiteralPath (Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeSupplyField.inl')).Hash
'Scope: actual timing/revision, buy and return/maintenance/proof functions tested with fake native purchase/travel/SQL-read ports; real production include compiles against native headers. NPC data/gold, live travel/lease and DB integration require server testing; no game/server or DB execution.'
