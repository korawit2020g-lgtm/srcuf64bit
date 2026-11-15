#requires -Version 7.0
param([Parameter(Mandatory=$true)][string]$BuildName)
$ErrorActionPreference='Stop';Set-StrictMode -Version Latest
$root='F:\srcuf64bit';$name='AIHunt-Complete-20261026-02'
$candidate=Join-Path $root $name;$base=Join-Path $root 'AIHunt-Complete-20261026-01'
$review=Join-Path $root 'change-reviews\AIHunt-Idle-20261026-02'
if($PSScriptRoot -ne (Join-Path $root 'Tools') -or $BuildName -notmatch '^verified-entry-[0-9TZ]+$'){throw 'F-only verified build required'}
$build=Join-Path $root ('build-logs\'+$BuildName)
$results=@(Get-Content -LiteralPath (Join-Path $build 'build-results.json') -Raw|ConvertFrom-Json)
if($results.Count -ne 1 -or $results[0].Target -ne 'Server-x64' -or $results[0].ExitCode -ne 0){throw 'Four-server x64 build required'}
$freeze=@(Get-Content -LiteralPath (Join-Path $review 'source-freeze.json') -Raw|ConvertFrom-Json)
foreach($entry in $freeze){if((Get-FileHash -LiteralPath (Join-Path $root $entry.Path)).Hash -ne $entry.SHA256){throw ('Frozen source changed '+$entry.Path)}}
function Same([string]$a,[string]$b){if((Get-FileHash -LiteralPath $a).Hash -ne (Get-FileHash -LiteralPath $b).Hash){throw ('Hash mismatch '+$a)}}
$staged=Get-Content -LiteralPath (Join-Path $candidate 'candidate-manifest.json') -Raw|ConvertFrom-Json
if($staged.SourceTree -ne $root -or $staged.Candidate -ne $candidate){throw 'Fresh staged candidate required'}
$servers=@('ServerAgent.exe','ServerField.exe','ServerLogin.exe','ServerSession.exe')
foreach($server in $servers){
    $file=Join-Path $candidate ('Server-x64\'+$server)
    $record=@($staged.Files|Where-Object{$_.Group -eq 'Server-x64' -and $_.Name -eq $server})
    if($record.Count -ne 1 -or $record[0].Architecture -ne 'x64' -or $record[0].Machine -ne '8664' -or
       (Get-FileHash -LiteralPath $file).Hash -ne $record[0].SHA256){throw 'Bad staged server'}
    Same $file (Join-Path $root ('_Bin\x64\Release\'+$server))
}
Same (Join-Path $candidate 'Client-x86\MiniA.exe') (Join-Path $base 'Client-x86\MiniA.exe')
foreach($path in @('README.txt','SQL','OptionalConfig','Validation','feature-manifest.json','Tools')){
    if(Test-Path -LiteralPath (Join-Path $candidate $path)){throw ('Refusing overwrite '+$path)}
}
Copy-Item -LiteralPath (Join-Path $root 'AIHunt-Restock-README.txt') -Destination (Join-Path $candidate 'README.txt')
Copy-Item -LiteralPath (Join-Path $base 'README.txt') -Destination (Join-Path $candidate 'README-Support01.txt')
foreach($directory in @('SQL','OptionalConfig')){
    Copy-Item -LiteralPath (Join-Path $base $directory) -Destination $candidate -Recurse
    foreach($file in Get-ChildItem -LiteralPath (Join-Path $base $directory) -File -Recurse){
        Same $file.FullName (Join-Path $candidate ([IO.Path]::GetRelativePath($base,$file.FullName)))
    }
}
$validation=Join-Path $candidate 'Validation';New-Item -ItemType Directory -Path $validation|Out-Null
Copy-Item -LiteralPath (Join-Path $base 'Validation') -Destination (Join-Path $validation 'Base01') -Recurse
Copy-Item -LiteralPath (Join-Path $build 'Server-x64.log'),(Join-Path $build 'build-results.json'),(Join-Path $review 'source-freeze.json') -Destination $validation
Get-ChildItem -LiteralPath $review -File -Filter '*.log'|Copy-Item -Destination $validation
Get-ChildItem -LiteralPath $review -File -Filter '*.diff'|Copy-Item -Destination $validation
Copy-Item -LiteralPath (Join-Path $review 'negative-gate-x86\expected-failure.log') -Destination (Join-Path $validation 'old-gate-expected-failure.log')
$tools=Join-Path $candidate 'Tools';New-Item -ItemType Directory -Path $tools|Out-Null
Copy-Item -LiteralPath (Join-Path $root 'Tools\Collect-RanLifeHuntStatus.ps1') -Destination $tools
$manifest=Get-Content -LiteralPath (Join-Path $base 'feature-manifest.json') -Raw|ConvertFrom-Json -AsHashtable
$manifest.Package=$name;$manifest.Build=$BuildName;$manifest.CreatedUTC=[DateTime]::UtcNow.ToString('o')
$manifest.DeferredWork='No pending journal reset/expanded recovery scope; no live recovery status claim'
$manifest.NPCRestock=[ordered]@{
    NativeSales=$true;MonsterLootOnly=$true;KeepBetterEquipmentAndUsefulMaterials=$true;
    ProtectedMedicineAmmoQuestStarterTimedEventDisguisePetsVehicles=$true;
    PotionMerchant='51/47';PotionMerchantMap='22/0';FirstKitEntitlementUnchanged=$true;
    NativeSaleMoneyPaysNativeBuy=$true;OneSalePerSlice=$true;
    OrdinaryPaidRetryAllowsHunting=$true;SeparatePotionAmmoRetryClocks=$true;
    FailedOrAmbiguousSaveStillFenced=$true;PendingSaleVisitNeverBuysKit=$true;
    BoundedVisitSeconds=30;RecoveryScopeExpanded=$false;SQLChanged=$false;
    OldGateReproducedExpectedFailure=$true
}
$manifest.TestsPerArchitecture.RestockCoordinatorAndSale=1001
$manifest.TestsPerArchitecture.SupplyReturnAndActiveOwner=87
$manifest.TestsPerArchitecture.SupplyOfferAndStock=107
$manifest.TestsPerArchitecture.PotionAdapter=182
$manifest.NewValidation='Actual source regression tests with controlled native world/handler/save/SQL boundaries; see root Validation logs. Earlier validation retained under Base01.'
$paths=@($manifest.Sources|ForEach-Object{$_.Path})+@($freeze|ForEach-Object{$_.Path})
$manifest.Sources=@($paths|Sort-Object -Unique|ForEach-Object{[ordered]@{Path=$_;SHA256=(Get-FileHash -LiteralPath (Join-Path $root $_)).Hash}})
$manifest.Servers=@($servers|ForEach-Object{$file=Join-Path $candidate ('Server-x64\'+$_);[ordered]@{Name=$_;Bytes=(Get-Item -LiteralPath $file).Length;SHA256=(Get-FileHash -LiteralPath $file).Hash}})
$manifest.LiveIntegrationTested=$false;$manifest.GameplayTested=$false;$manifest.SQLExecuted=$false;$manifest.Deployed=$false
$manifest.ClientChanged=$false;$manifest.SQLChangedFromSupport01=$false;$manifest.INIChangedFromSupport01=$false
$manifest|ConvertTo-Json -Depth 12|Set-Content -LiteralPath (Join-Path $candidate 'feature-manifest.json') -Encoding utf8
'Prepared '+$candidate+'; no deployment or server/SQL execution'
