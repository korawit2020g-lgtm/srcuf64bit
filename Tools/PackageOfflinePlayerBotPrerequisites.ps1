param([string]$Patch='D:\srcuf\_Package\OfflinePlayer-P2-BotPrerequisites-20261021-01')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
$taskOriginal=Join-Path $taskRoot '_Package\OfflinePlayer-P2-20261020-01'
if((Get-FileHash -LiteralPath ($taskOriginal+'.zip')).Hash -ne '9DAB9D995A0071040E4CCA71027A6AF59603FC73E70CECD1D1469F566E0EDB9E'){throw 'Original released archive differs'}
if(Test-Path -LiteralPath ($Patch+'.zip')){throw 'Patch archive already exists; use a new version'}
$taskLog=Join-Path $taskRoot '_Build\OfflinePlayerBotPrerequisites-20261021-01\results.log'
if(-not ([IO.File]::ReadAllText($taskLog).Contains('43 source/schema/compatibility/syntax checks; 6 SQL2008 batches parsed.'))){throw 'Required passing test transcript not found'}
$taskSqlDestination=Join-Path $Patch 'SQL\RanUser'
New-Item -ItemType Directory -Force -Path $taskSqlDestination | Out-Null
Copy-Item -LiteralPath (Join-Path $taskRoot 'Database\OfflinePlayer\Create-BotTime-Prerequisites-RanUser.sql') -Destination (Join-Path $taskSqlDestination '02a-Create-BotTime-Prerequisites.sql')
foreach($taskName in @('03-Migration-P2-BotDebit.sql','04-Audit-ReconnectAuth-ReadOnly.sql','05-Audit-P2-ReadOnly.sql')){
 $taskSource=Join-Path $taskOriginal ('Export\SQL\RanUser\'+$taskName)
 [IO.File]::WriteAllText((Join-Path $taskSqlDestination $taskName),("USE [RanUser];`r`n"+[IO.File]::ReadAllText($taskSource)),(New-Object Text.UTF8Encoding($true)))
}
Copy-Item -LiteralPath (Join-Path $taskRoot 'Database\OfflinePlayer\Audit-BotTime-Prerequisites-ReadOnly.sql') -Destination (Join-Path $taskSqlDestination '06-Audit-BotTime-Prerequisites-ReadOnly.sql')
Copy-Item -LiteralPath $taskLog -Destination (Join-Path $Patch 'QA\BotPrerequisites-results.log')
$taskSources=@('Database\OfflinePlayer\Create-BotTime-Prerequisites-RanUser.sql','Database\OfflinePlayer\Audit-BotTime-Prerequisites-ReadOnly.sql',
 'SQL\BotAccountTime.sql','SQL\BotPremiumTime.sql','Lib_Network\s_COdbcBotTime.cpp','Database\OfflinePlayer\Migration-P2-BotDebit.sql','Tools\TestOfflinePlayerBotPrerequisites.ps1')
@($taskSources | ForEach-Object {[pscustomobject]@{Path=$_;SHA256=(Get-FileHash -LiteralPath (Join-Path $taskRoot $_)).Hash}}) |
 ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $Patch 'QA\Source-SHA256.json') -Encoding UTF8
$taskFiles=@(Get-ChildItem -LiteralPath (Join-Path $Patch 'SQL'),(Join-Path $Patch 'QA') -File -Recurse)
$taskFiles+=Get-Item -LiteralPath (Join-Path $Patch 'README-TH.txt')
@($taskFiles | Sort-Object FullName | ForEach-Object {
 [pscustomobject]@{Path=$_.FullName.Substring($Patch.Length+1);Length=$_.Length;SHA256=(Get-FileHash -LiteralPath $_.FullName).Hash}
}) | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $Patch 'SHA256.json') -Encoding UTF8
Compress-Archive -LiteralPath (Join-Path $Patch 'SQL'),(Join-Path $Patch 'QA'),(Join-Path $Patch 'README-TH.txt'),(Join-Path $Patch 'SHA256.json') -DestinationPath ($Patch+'.zip')
Get-FileHash -LiteralPath ($Patch+'.zip') -Algorithm SHA256
