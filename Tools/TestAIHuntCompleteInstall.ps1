param([string]$Output='F:\srcuf64bit\test-results\AIComplete-Install')
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if($root -ne 'F:\srcuf64bit' -or -not [IO.Path]::GetFullPath($Output).StartsWith($root+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'F-only validation'}
$sql=[IO.File]::ReadAllText((Join-Path $root 'SQL\AIHunt-Complete-Install-20261025.sql'))
$children=[regex]::Matches($sql,"(?s)EXEC\(N'((?:[^']|'')*)'\);")
if($children.Count -ne 2){throw 'Expected exactly two ordered installation scripts'}
$expected=@('RanLife-StarterPotion-FinishRecovery-20261025.sql','RanLife-PotionRecovery43-20261025.sql')
$texts=[Collections.Generic.List[string]]::new();$texts.Add($sql)
for($i=0;$i -lt 2;++$i){
 $child=$children[$i].Groups[1].Value.Replace("''","'")
 $original=[IO.File]::ReadAllText((Join-Path (Join-Path $root 'SQL') $expected[$i]))
 if($child.Trim() -cne $original.Trim()){throw 'Combined installer payload differs from reviewed source'}
 $texts.Add($child)
 foreach($nested in [regex]::Matches($child,"(?s)EXEC\(N'((?:[^']|'')*)'\);")){$texts.Add($nested.Groups[1].Value.Replace("''","'"))}
}
$report=[IO.File]::ReadAllText((Join-Path $root 'SQL\RanLife-Recovery43-Report-20261025.sql'))
if($report -match '(?im)^\s*(?:UPDATE|DELETE|CREATE|ALTER|DROP|MERGE|EXEC)\b'){throw 'Read-only report contains a database mutation'}
$texts.Add($report)
$parser='C:\Windows\assembly\GAC_MSIL\Microsoft.SqlServer.Management.SqlParser\10.0.0.0__89845dcd8080cc91\Microsoft.SqlServer.Management.SqlParser.dll'
[void][Reflection.Assembly]::LoadFrom($parser)
$lines=[Collections.Generic.List[string]]::new()
foreach($version in @([Microsoft.SqlServer.Management.SqlParser.Common.TransactSqlVersion]::Version105,[Microsoft.SqlServer.Management.SqlParser.Common.TransactSqlVersion]::Version110)){
 $options=[Microsoft.SqlServer.Management.SqlParser.Parser.ParseOptions]::new();$options.TransactSqlVersion=$version
 $options.CompatibilityLevel=[Microsoft.SqlServer.Management.SqlParser.Common.DatabaseCompatibilityLevel]::Version100
 foreach($text in $texts){
  $parsed=[Microsoft.SqlServer.Management.SqlParser.Parser.Parser]::Parse($text,$options)
  $errors=@($parsed.Errors|Where-Object{-not $_.IsWarning})
  if($errors.Count){$errors|Format-List *;throw 'SQL syntax failed'}
 }
 $lines.Add("PASS $version compatibility100: $($texts.Count) installer/report/nested-procedure batches")
}
$lines.Add('PASS ordered install payloads are identical to reviewed source; report is read-only; no database connection or execution')
New-Item -ItemType Directory -Force -Path $Output|Out-Null
$lines|Set-Content -LiteralPath (Join-Path $Output 'SQL-parser.log') -Encoding utf8
$lines
