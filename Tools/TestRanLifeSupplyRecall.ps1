param([ValidateSet('both','x86','x64')][string]$Architecture='both',[string]$Output)
$ErrorActionPreference='Stop';Set-StrictMode -Version Latest
$root='F:\srcuf64bit'
if(!$Output){$Output=Join-Path $root ('test-results\SupplyRecall-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))}
if($PSScriptRoot -ne (Join-Path $root 'Tools') -or -not [IO.Path]::GetFullPath($Output).StartsWith($root+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'F-only tests'}
$source=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeSupplyField.inl'))
$requirement=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\GLLevelRequire.cpp'))
function Block([string]$Text,[string]$Marker,[bool]$Struct=$false){
 $s=$Text.IndexOf($Marker,[StringComparison]::Ordinal);if($s -lt 0){throw ('Missing '+$Marker)}
 $o=$Text.IndexOf('{',$s);$depth=0
 for($at=$o;$at -lt $Text.Length;++$at){if($Text[$at] -eq '{'){++$depth}elseif($Text[$at] -eq '}'){--$depth;if(!$depth){return $Text.Substring($s,$at-$s+1)+$(if($Struct){';'}else{''})}}}
 throw ('Unbalanced '+$Marker)
}
$actual=(Block $source 'struct Runtime' $true)+"`r`nstatic Runtime states[450];`r`n"
foreach($marker in @('inline bool Identity(','inline Runtime* Current(','inline bool TripCurrent(','inline bool Desired(','inline bool ReturnPermit(','inline bool Recall(')){$actual+=(Block $source $marker)+"`r`n"}
$native=(Block $requirement 'template<class TYPE>')+"`r`n"+(Block $requirement 'EMREQFAIL SLEVEL_REQUIRE::ISCOMPLETE (')
$returnBody=Block $source 'inline bool Return('
if($returnBody -notmatch 'Recall\(field,actor,state\.trip\.originalMap,position,&state,now\)'){
 throw 'Return must pass its current runtime proof and time to the actual Recall'
}
if($source -notmatch 'Recall\(field,actor,merchantMap,destination\)'){
 throw 'New merchant departure must retain default normal map requirements'
}
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$arches=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
foreach($arch in $arches){
 $dir=Join-Path $Output $arch;New-Item -ItemType Directory -Force -Path $dir|Out-Null
 [IO.File]::WriteAllText((Join-Path $dir 'RanLifeSupplyRecallUnderTest.inc'),$actual,[Text.Encoding]::UTF8)
 [IO.File]::WriteAllText((Join-Path $dir 'RanLifeNativeRequirementUnderTest.inc'),$native,[Text.Encoding]::UTF8)
 $command='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /I"{2}" "{3}" /Fo"{2}\Test.obj" /Fe"{2}\Test.exe" && "{2}\Test.exe"' -f $vc,$arch,$dir,(Join-Path $root 'Tests\RanLifeSupplyRecallTests.cpp')
 & $env:ComSpec /d /s /c $command 2>&1|Tee-Object -FilePath (Join-Path $dir 'tests.log')
 if($LASTEXITCODE -ne 0){throw ('Recall/native requirement fixture failed: '+$arch)}
}
@(('Supply source SHA256='+(Get-FileHash -LiteralPath (Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeSupplyField.inl')).Hash),
 ('Canonical requirement source SHA256='+(Get-FileHash -LiteralPath (Join-Path $root 'Lib_Client\G-Logic\GLLevelRequire.cpp')).Hash),
 'PASS 2 source integration contracts: return passes proof/time; departure keeps normal requirements')|Tee-Object -FilePath (Join-Path $Output 'source.txt')
('Output: '+$Output)
