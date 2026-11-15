param([int]$UserNum=20058,[string]$ServerDirectory)
$ErrorActionPreference='Stop'
if($UserNum -lt 20050 -or $UserNum -gt 20499){throw 'Reserved hunter identity required.'}
if(-not $ServerDirectory){
    $process=Get-Process ServerField -ErrorAction Stop | Select-Object -First 1
    if(-not $process.Path){throw 'Cannot read ServerField path. Pass -ServerDirectory.'}
    $ServerDirectory=Split-Path -Parent $process.Path
}
$logs=Join-Path $ServerDirectory 'log'
$files=Get-ChildItem -LiteralPath $logs -File -Filter 'NETWORK_*.log' |
    Sort-Object LastWriteTime -Descending | Select-Object -First 4
$pattern='RanLife potion (inventory|wait|starter|step): user='+$UserNum+'\b'
$rows=@($files | Select-String -Pattern $pattern | Select-Object -Last 35 -ExpandProperty Line)
if(-not $rows.Count){Write-Host 'No matching potion inventory rows yet. Allow AI restore and at least 60 seconds.';return}
$rows
$desktop=[Environment]::GetFolderPath('Desktop')
if($desktop -and (Test-Path -LiteralPath $desktop -PathType Container)){
    $name='RanLife-Potion-'+$UserNum+'-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff')+'.txt'
    $destination=Join-Path $desktop $name
    if(Test-Path -LiteralPath $destination){throw 'Output already exists.'}
    $rows | Set-Content -LiteralPath $destination -Encoding UTF8
    Write-Host ('Saved: '+$destination)
}
