param([string]$Output='F:\srcuf64bit\test-results\AIComplete-Recovery43')
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($root).TrimEnd('\') -ne 'F:\srcuf64bit' -or -not [IO.Path]::GetFullPath($Output).StartsWith('F:\srcuf64bit\',[StringComparison]::OrdinalIgnoreCase)){throw 'F-only tests'}
$source=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifePotionRecoveryField.inl'))
$service=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifePotionServiceField.inl'))
$stock=[regex]::Match($service,'(?s)inline bool Stock\(GLChar& actor,__time64_t reserve\).*?return mask==7;\s*\}')
$delay=[regex]::Match($service,'(?s)const bool complete=Stock\(actor,0\);\s*if\(!HunterSupplyTrip::Ready\(now,state.nextCheck\)\)\s*\{.*?return false;[^\r\n]*\r?\n\s*\}')
if(!$stock.Success -or !$delay.Success){throw 'Missing actual stock/retry gate for post-recovery resume test'}
if($source -notmatch 'SaveRanLifePersistentAI\(actor.GetRanLifeUserNum\(\),&beforeStream\)' -or
   $source -match 'current.GETINVENTORYE_BYBUF\(beforeStream\)'){
 throw 'Recovery must compare the exact successful-save inventory image, never an independent copy'
}
$field=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeField.cpp'))
if($field -notmatch 'if \(RanLife::IsHunterPotionRecoveryUncertain\(\*actor\)\) return FALSE;' -or
   $field -notmatch '(?s)IsHunterPotionRecoveryUncertain\(\*actor\)\)\s*\{ lostLeaseChars.push_back' -or
   $field -notmatch '(?s)ClearRanLifePersistent\(\);\s*DespawnServerAI\(lostLeaseChars\[i\]\)'){
 throw 'Ambiguous-commit save fence/retire wiring missing'
}
$sql=[IO.File]::ReadAllText((Join-Path $root 'SQL\RanLife-PotionRecovery43-20261025.sql'))
$matches=[regex]::Matches($sql,"(?s)EXEC\(N'((?:[^']|'')*)'\);")
if($matches.Count -ne 1){throw 'Expected exactly one recovery procedure'}
$body=$matches[0].Groups[1].Value.Replace("''","'")
$scope=[regex]::Matches($body,"\((20\d{3}),CONVERT\(datetime,'([^']+)',121\)\)")
if($scope.Count -ne 43 -or @($scope|ForEach-Object{$_.Groups[1].Value}|Sort-Object -Unique).Count -ne 43){throw 'Wrong recovery scope'}
if($body -notmatch '(?s)BEGIN TRANSACTION.*UPDATE dbo.ChaInfo SET ChaInven=@After.*INSERT INTO dbo.RanLifePotionRecoveryAudit.*UPDATE dbo.RanLifeStarterPotionGrant SET State=2.*COMMIT; SET @Result=1' -or
 $body -notmatch 'DATALENGTH\(ChaInven\)=DATALENGTH\(@Before\) AND CONVERT\(varbinary\(max\),ChaInven\)=@Before' -or
 $body -notmatch 'A.ClaimedAt=J.ClaimedAt' -or $body -notmatch 'R.LeaseToken=@LeaseToken AND R.LeaseUntil>=GETDATE\(\)'){
 throw 'Atomic inventory/receipt/original-claim/owner guards missing'
}
$parser='C:\Windows\assembly\GAC_MSIL\Microsoft.SqlServer.Management.SqlParser\10.0.0.0__89845dcd8080cc91\Microsoft.SqlServer.Management.SqlParser.dll'
[void][Reflection.Assembly]::LoadFrom($parser)
New-Item -ItemType Directory -Force -Path $Output|Out-Null
$report=@()
foreach($version in @([Microsoft.SqlServer.Management.SqlParser.Common.TransactSqlVersion]::Version105,[Microsoft.SqlServer.Management.SqlParser.Common.TransactSqlVersion]::Version110)){
 $options=[Microsoft.SqlServer.Management.SqlParser.Parser.ParseOptions]::new();$options.TransactSqlVersion=$version
 $options.CompatibilityLevel=[Microsoft.SqlServer.Management.SqlParser.Common.DatabaseCompatibilityLevel]::Version100
 foreach($text in @($sql,$body)){$r=[Microsoft.SqlServer.Management.SqlParser.Parser.Parser]::Parse($text,$options);$errors=@($r.Errors|Where-Object{-not $_.IsWarning});if($errors.Count){$errors|Format-List *;throw 'SQL syntax failed'};$report+="PASS $version recovery migration/procedure"}
}
$report|Set-Content -LiteralPath (Join-Path $Output 'SQL-parser.log') -Encoding utf8
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
foreach($arch in @('x86','x64')){
 $directory=Join-Path $Output $arch;New-Item -ItemType Directory -Force -Path $directory|Out-Null
 [IO.File]::WriteAllText((Join-Path $directory 'PotionRecoveryActual.inc'),$source,[Text.UTF8Encoding]::new($false))
 [IO.File]::WriteAllText((Join-Path $directory 'PotionRecoveryStockActual.inc'),$stock.Value,[Text.UTF8Encoding]::new($false))
 [IO.File]::WriteAllText((Join-Path $directory 'PotionRecoveryDelayActual.inc'),$delay.Value,[Text.UTF8Encoding]::new($false))
 $test=Join-Path $root 'Tests\RanLifePotionRecoveryTests.cpp'
 $command='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /MD /I"{2}" "{3}" /Fo"{2}\Recovery.obj" /Fe"{2}\Recovery.exe" && "{2}\Recovery.exe"' -f $vc,$arch,$directory,$test
 & cmd /d /s /c $command 2>&1|Tee-Object -FilePath (Join-Path $directory 'tests.log')
 if($LASTEXITCODE -ne 0){throw "Actual recovery tests failed $arch"}
}
'PASS scope43 + actual inventory/uncertain-commit adapters x86/x64. SQL parser/source contracts only; no database or server execution.'
