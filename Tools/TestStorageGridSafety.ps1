param(
    [string]$SourceRoot='D:\srcuf64bit',
    [string]$PackageRoot='D:\srcuf64bit\_Package\ClientLocker6x6Fix-20261016',
    [switch]$Before
)
$ErrorActionPreference='Stop'
$sourceDir=Join-Path $SourceRoot 'Lib_ClientUI\Interface'
if($Before){$sourceDir=Join-Path $PackageRoot 'Before\srcuf64bit'}
$raw=[Text.Encoding]::Latin1.GetString([IO.File]::ReadAllBytes((Join-Path $sourceDir 'StoragePage.cpp')))
$header=[Text.Encoding]::Latin1.GetString([IO.File]::ReadAllBytes((Join-Path $sourceDir 'StoragePage.h')))
$defines=[IO.File]::ReadAllText((Join-Path $SourceRoot 'Lib_Client\G-Logic\GLCharDefine.h'))
$x=[regex]::Match($defines,'STORAGE_INVEN_X\s*=\s*(\d+)').Groups[1].Value
$y=[regex]::Match($defines,'STORAGE_INVEN_Y\s*=\s*(\d+)').Groups[1].Value
$viewMatches=[regex]::Matches($header,'nMAX_ONE_VIEW_SLOT\s*=\s*(STORAGE_INVEN_Y|\d+)')
if($viewMatches.Count -ne 2){throw 'Expected personal and club view row declarations'}
if($viewMatches[0].Groups[1].Value -cne $viewMatches[1].Groups[1].Value){throw 'Personal/club row declarations differ'}
$view=$viewMatches[0].Groups[1].Value
$suffix=if($Before){'before'}else{'after'}
$qa=Join-Path $PackageRoot ('QA\grid-'+$suffix)
New-Item -ItemType Directory -Path $qa -Force | Out-Null
[IO.File]::WriteAllText((Join-Path $qa 'StorageGridConstants.inl'),('enum {STORAGE_INVEN_X='+$x+',STORAGE_INVEN_Y='+$y+',TEST_VIEW_ROWS='+$view+'};'),[Text.Encoding]::ASCII)
$methods=@()
foreach($cls in @('CStoragePage','CClubStoragePage')){
    foreach($name in @('CreateControl','CreateItemSlot','CreateSubControl','ResetAllItemSlotRender','SetItemSlotRender')){
        $pattern='(?ms)^(?:void|CUIControl\*|CItemSlot\*)\s+'+$cls+'::'+$name+'\s*\([^\r\n]*\)\r?\n\{.*?^\}'
        $match=[regex]::Match($raw,$pattern)
        if(-not $match.Success){throw ('Production method not found: '+$cls+'::'+$name)}
        $methods+=$match.Value
    }
}
[IO.File]::WriteAllText((Join-Path $qa 'StorageGridMethods.inl'),($methods -join "`r`n"),[Text.UTF8Encoding]::new($false))
$output=& cmd /d /c "D:\srcuf\Tools\TestStorageGridSafety.cmd `"$qa`"" 2>&1
$testExit=$LASTEXITCODE
$output | Write-Output
if($Before){
    if($testExit -ne 1 -or ($output -join "`n") -notmatch 'FAIL: inventory array access outside storage rows'){throw 'Before fixture did not reproduce the expected runtime bounds failure'}
    Write-Output 'PASS: original code reproduces out-of-bounds access during CreateSubControl.'
} elseif($testExit -ne 0){throw 'Storage regression failed'}
