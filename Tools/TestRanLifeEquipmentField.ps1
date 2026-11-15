param()
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
if($root -ne 'F:\srcuf64bit'){throw 'F-only test'}
$source=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp'))
function Block([string]$marker){$at=$source.IndexOf($marker,[StringComparison]::Ordinal);if($at -lt 0){throw 'Missing actual function'}
 $start=$source.IndexOf('{',$at);$depth=0;for($i=$start;$i -lt $source.Length;++$i){if($source[$i] -eq '{'){++$depth}elseif($source[$i] -eq '}'){--$depth;if(!$depth){return $source.Substring($at,$i-$at+1)}}};throw 'Unclosed actual function'}
$code=(Block 'EMSLOT ResolveWearSlot (')+"`r`n"+(Block 'LONGLONG EquipmentScore (')+"`r`n"+(Block 'bool TryEquipUpgrade (')
$output=Join-Path $root ('test-results\EquipmentField-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
foreach($arch in @('x86','x64')){$dir=Join-Path $output $arch;New-Item -ItemType Directory -Path $dir|Out-Null
 [IO.File]::WriteAllText((Join-Path $dir 'EquipmentActual.inc'),$code,[Text.UTF8Encoding]::new($false))
 $cmd='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /MD /I"{2}" "{3}" /Fo"{2}\test.obj" /Fe"{2}\test.exe"' -f $vc,$arch,$dir,(Join-Path $root 'Tests\RanLifeEquipmentFieldTests.cpp')
 & cmd /d /s /c $cmd 2>&1|Tee-Object -FilePath (Join-Path $dir 'compile.log');if($LASTEXITCODE -ne 0){throw 'Equipment compile failed'}
 & (Join-Path $dir 'test.exe') 2>&1|Tee-Object -FilePath (Join-Path $dir 'tests.log');if($LASTEXITCODE -ne 0){throw 'Equipment regression failed'}
}
'Output='+$output
