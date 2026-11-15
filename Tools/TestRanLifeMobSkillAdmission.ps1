param()
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
if($root -ne 'F:\srcuf64bit'){throw 'F-only test'}
$source=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeHuntField.cpp'))
function Extract([string]$marker){$at=$source.IndexOf($marker);if($at -lt 0){throw $marker};$open=$source.IndexOf('{',$at);$depth=0
 for($i=$open;$i -lt $source.Length;++$i){if($source[$i] -eq '{'){++$depth}elseif($source[$i] -eq '}'){--$depth;if(!$depth){return $source.Substring($at,$i-$at+1)}}};throw 'Unclosed method'}
$actual=(Extract 'bool GLGaeaServer::GetRanLifeMobSkillBounds(')+"`r`n"+(Extract 'BOOL GLGaeaServer::ValidateRanLifeHit (')
$output=Join-Path $root ('test-results\MobSkillAdmission-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
foreach($arch in @('x86','x64')){$dir=Join-Path $output $arch;New-Item -ItemType Directory -Path $dir|Out-Null
 [IO.File]::WriteAllText((Join-Path $dir 'MobAdmissionActual.inc'),$actual,[Text.UTF8Encoding]::new($false))
 $command='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /MD /I"{2}" "{3}" /Fo"{2}\test.obj" /Fe"{2}\test.exe"' -f $vc,$arch,$dir,(Join-Path $root 'Tests\RanLifeMobSkillAdmissionTests.cpp')
 & cmd /d /s /c $command 2>&1|Tee-Object -FilePath (Join-Path $dir 'compile.log');if($LASTEXITCODE -ne 0){throw 'AoE admission compile failed'}
 & (Join-Path $dir 'test.exe') 2>&1|Tee-Object -FilePath (Join-Path $dir 'tests.log');if($LASTEXITCODE -ne 0){throw 'AoE admission tests failed'}
}
'Output='+$output
