param([string]$ServerDirectory='C:\RAN REFRESH',[string]$LogDirectory,[string]$OutputDirectory,[switch]$NoPrompt)
$ErrorActionPreference='Stop'
if(-not (Test-Path -LiteralPath $ServerDirectory -PathType Container)) {
    throw 'Server directory not found. Pass -ServerDirectory with the folder containing ServerField.exe.'
}
if(-not $NoPrompt) {
    Write-Host 'In the game run /ranlife_status once. No restart or AI reset is needed.'
    [void](Read-Host 'Press Enter after the command has returned')
}
$taskDirectories=@($ServerDirectory)
foreach($taskRelative in @('log','Logs','Logs\ErrorLog','ServerDebugLog','Logs\ServerDebugLog')) {
    $taskDirectories+=Join-Path $ServerDirectory $taskRelative
}
if($LogDirectory) { $taskDirectories+=$LogDirectory }
$taskFiles=@(foreach($taskDirectory in ($taskDirectories | Select-Object -Unique)) {
    if(Test-Path -LiteralPath $taskDirectory -PathType Container) {
        Get-ChildItem -LiteralPath $taskDirectory -File -Filter 'NETWORK_*.log'
        Get-ChildItem -LiteralPath $taskDirectory -File -Filter 'RanLifeSupply-Field.log'
    }
})
$taskFiles=@($taskFiles | Sort-Object FullName -Unique)
$taskNetworks=@($taskFiles | Where-Object { $_.Name -like 'NETWORK_*.log' } |
    Sort-Object LastWriteTime -Descending | Select-Object -First 4)
$taskSupplies=@($taskFiles | Where-Object { $_.Name -eq 'RanLifeSupply-Field.log' } |
    Sort-Object LastWriteTime -Descending | Select-Object -First 1)
if(-not ($taskNetworks.Count+$taskSupplies.Count)) {
    throw 'No matching logs in the usual folders. Pass -LogDirectory with the actual log folder. No directory was created.'
}
$taskRows=New-Object 'System.Collections.Generic.List[string]'
$taskRows.Add('Collected='+[DateTimeOffset]::Now.ToString('o'))
$taskRows.Add('ServerDirectory='+$ServerDirectory)
$taskRows.Add('Disk file hashes (these do not prove which image an existing process loaded):')
foreach($taskName in @('ServerAgent.exe','ServerField.exe','ServerLogin.exe','ServerSession.exe')) {
    $taskExe=Join-Path $ServerDirectory $taskName
    if(Test-Path -LiteralPath $taskExe -PathType Leaf) {
        $taskRows.Add($taskName+' SHA256='+(Get-FileHash -LiteralPath $taskExe -Algorithm SHA256).Hash)
    }
}
$taskStatusPattern='RanLife (population:|hunt:|hunt health:|skill actor:|support actor:|skills:|support:|GM field:)'
$taskWaitPattern='RanLife (potion (wait:|deferred:|starter:|restock:|inventory:|recovery)|supply (visit:|return:)|mode denied:|persistent (lease lost|unload:))'
$taskStatusCount=0
foreach($taskFile in $taskNetworks) {
    # Bounded read of running logs; export only whitelisted RanLife diagnostics.
    $taskTail=@(Get-Content -LiteralPath $taskFile.FullName -Tail 60000)
    $taskStatus=@($taskTail | Select-String -Pattern $taskStatusPattern | Select-Object -Last 160 -ExpandProperty Line)
    $taskWaits=@($taskTail | Select-String -Pattern $taskWaitPattern | Select-Object -Last 70 -ExpandProperty Line)
    $taskStatusCount+=$taskStatus.Count
    $taskRows.Add('NETWORK '+$taskFile.FullName+' LastWrite='+$taskFile.LastWriteTime.ToString('o'))
    foreach($taskLine in $taskStatus) { $taskRows.Add($taskLine) }
    foreach($taskLine in $taskWaits) { $taskRows.Add($taskLine) }
}
foreach($taskFile in $taskSupplies) {
    $taskRows.Add('SUPPLY '+$taskFile.FullName+' LastWrite='+$taskFile.LastWriteTime.ToString('o'))
    foreach($taskLine in @(Get-Content -LiteralPath $taskFile.FullName -Tail 5000 |
        Select-String -Pattern '\b(preflight|buy|sell|return|return-authorized|visit)\b.*\buser=20[0-4][0-9][0-9]\b' |
        Select-Object -Last 45 -ExpandProperty Line)) { $taskRows.Add($taskLine) }
}
if(-not $taskStatusCount) {
    $taskRows.Add('NO_STATUS_SNAPSHOT: run /ranlife_status once and collect again after the log has flushed.')
}
if(-not $OutputDirectory) { $OutputDirectory=[Environment]::GetFolderPath('Desktop') }
if(-not $OutputDirectory -or -not (Test-Path -LiteralPath $OutputDirectory -PathType Container)) {
    throw 'Output folder unavailable. Pass -OutputDirectory with an existing folder.'
}
$taskReport=Join-Path $OutputDirectory ('RanLife-Hunt-Status-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff')+'.txt')
if(Test-Path -LiteralPath $taskReport) { throw 'Report path already exists; refusing overwrite.' }
$taskRows | Set-Content -LiteralPath $taskReport -Encoding UTF8
Write-Host ('Saved report: '+$taskReport)
Write-Host ('Status rows: '+$taskStatusCount)
Write-Host 'Reads logs and hashes; writes only this report. No SQL, restart, AI reset or settings change.'
