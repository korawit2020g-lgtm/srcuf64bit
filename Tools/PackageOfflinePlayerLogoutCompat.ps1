param([string]$Patch='D:\srcuf\_Package\OfflinePlayer-P2-LogoutCompat-20261021-01')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
$taskOriginal=Join-Path $taskRoot '_Package\OfflinePlayer-P2-20261020-01'
$taskOriginalHash='9DAB9D995A0071040E4CCA71027A6AF59603FC73E70CECD1D1469F566E0EDB9E'
if((Get-FileHash -LiteralPath ($taskOriginal+'.zip') -Algorithm SHA256).Hash -ne $taskOriginalHash){throw 'Original released zip differs'}
if((Get-FileHash -LiteralPath (Join-Path $taskOriginal 'Export\SQL\RanUser\02-Migration-P2-AccountSessions.sql')).Hash -ne
   (Get-FileHash -LiteralPath (Join-Path $Patch 'Before\Migration-P2-AccountSessions.sql')).Hash){throw 'Original released migration differs'}
if(Test-Path -LiteralPath ($Patch+'.zip')){throw 'Patch zip already exists; use a new version'}
$taskSqlDestination=Join-Path $Patch 'SQL\RanUser'
Copy-Item -LiteralPath (Join-Path $taskRoot 'Database\OfflinePlayer\Migration-P2-AccountSessions.sql') -Destination (Join-Path $taskSqlDestination '02-Migration-P2-AccountSessions.sql')
foreach($taskName in @('03-Migration-P2-BotDebit.sql','04-Audit-ReconnectAuth-ReadOnly.sql','05-Audit-P2-ReadOnly.sql')){
    Copy-Item -LiteralPath (Join-Path $taskOriginal ('Export\SQL\RanUser\'+$taskName)) -Destination $taskSqlDestination
}
foreach($taskRecord in @(
    @('_Build\OfflinePlayerAccountStore-LogoutCompat-20261021-01\results.log','AccountStore-results.log'),
    @('_Build\OfflinePlayerAccountStore-LogoutCompat-20261021-01\LogoutSignature\results.log','LogoutSignature-results.log'),
    @('_Build\OfflinePlayerSqlSyntax-LogoutCompat-20261021-01\results.log','SqlSyntax-results.log'))){
    $taskLog=Join-Path $taskRoot $taskRecord[0]
    if(-not ([IO.File]::ReadAllText($taskLog).Contains('PASS'))){throw "Missing passing log: $taskLog"}
    Copy-Item -LiteralPath $taskLog -Destination (Join-Path (Join-Path $Patch 'QA') $taskRecord[1])
}
$taskFiles=@((Get-ChildItem -LiteralPath (Join-Path $Patch 'SQL'),(Join-Path $Patch 'QA') -File -Recurse))
$taskFiles+=Get-Item -LiteralPath (Join-Path $Patch 'README-TH.txt')
$taskManifest=@($taskFiles | Sort-Object FullName | ForEach-Object {
    [pscustomobject]@{Path=$_.FullName.Substring($Patch.Length+1);Length=$_.Length;SHA256=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash}
})
$taskManifest | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $Patch 'SHA256.json') -Encoding UTF8
Compress-Archive -LiteralPath (Join-Path $Patch 'SQL'),(Join-Path $Patch 'QA'),(Join-Path $Patch 'README-TH.txt'),(Join-Path $Patch 'SHA256.json') -DestinationPath ($Patch+'.zip')
Get-FileHash -LiteralPath ($Patch+'.zip') -Algorithm SHA256
