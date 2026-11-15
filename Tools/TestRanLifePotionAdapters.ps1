param([ValidateSet('both','x86','x64')][string]$Architecture='both',[ValidateSet('adapters','restock')][string]$Suite='adapters')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($taskRoot).TrimEnd('\') -ne 'F:\srcuf64bit'){throw 'F-only adapter test'}
$taskOutput=Join-Path $taskRoot ('test-results\Potion-'+$Suite+'-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
$taskPath=Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifePotionServiceField.inl'
$taskSource=[IO.File]::ReadAllText($taskPath)
function Get-ActualBlock([string]$Pattern,[bool]$Struct=$false,[string]$Source=$taskSource){
    $taskMatch=[regex]::Match($Source,$Pattern)
    if(!$taskMatch.Success){throw ('Missing actual source block '+$Pattern)}
    $taskOpen=$Source.IndexOf('{',$taskMatch.Index)
    $taskDepth=0;$taskEnd=-1
    for($taskIndex=$taskOpen;$taskIndex -lt $Source.Length;++$taskIndex){
        if($Source[$taskIndex] -eq '{'){++$taskDepth}
        elseif($Source[$taskIndex] -eq '}'){--$taskDepth;if(!$taskDepth){$taskEnd=$taskIndex+1;break}}
    }
    if($taskEnd -lt 0){throw 'Unclosed extracted actual source block'}
    if($Struct -and $Source[$taskEnd] -eq ';'){++$taskEnd}
    return $Source.Substring($taskMatch.Index,$taskEnd-$taskMatch.Index)
}
$taskAdapters=Get-ActualBlock '\bstruct Runtime\b' $true
$taskAdapters+="`r`nstatic Runtime states[450];"
foreach($taskFunction in @('PotionIndex','Box','Stock','Room','Open','CanClaimStarter','BootstrapRequested','Grant','Complete','Buy')){
    $taskAdapters+="`r`n"+(Get-ActualBlock ('\binline (?:bool|int|SINVENITEM\*) '+$taskFunction+'\('))
}
$taskStarter=Get-ActualBlock 'if\(state.starter==1\)'
$taskPending=Get-ActualBlock 'if\(state.starter==2\)\s*\{'
$taskPreClaim=Get-ActualBlock 'if\(state.starter==-1\)'
$taskSupply=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeSupplyField.inl'))
$taskIdentity=Get-ActualBlock '\binline bool Identity\(' $false $taskSupply
$taskIntegrated=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp'))
$taskBlocked=Get-ActualBlock 'if \(RanLife::MaintainHunterPotions\(field,actor,now\)\)' $false $taskIntegrated
$taskAdapterCode=[regex]::Replace([regex]::Replace($taskAdapters,'(?s)/\*.*?\*/',''),'(?m)//[^\r\n]*','')
if($taskAdapterCode -match '\bCItemDrop\b|\bInsertToInven\s*\(|\bIsInsertToInven\s*\('){throw 'Starter Grant must not use the ground-pickup boundary'}
$taskNative=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLItemDef.h'),[Text.Encoding]::GetEncoding(28591))
$taskEnums=''
foreach($taskEnum in @('EMITEM_TYPE','EMITEM_DRUG','EMITEM_FLAG')){
    $taskMatch=[regex]::Match($taskNative,'(?s)\benum\s+'+$taskEnum+'\s*\{.*?\}\s*;')
    if(!$taskMatch.Success){throw ('Missing native enum '+$taskEnum)}
    $taskEnums+=[regex]::Replace([regex]::Replace($taskMatch.Value,'(?s)/\*.*?\*/',''),'(?m)//[^\r\n]*','')+"`r`n"
}
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskTargets=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
foreach($taskArch in $taskTargets){
    $taskDirectory=Join-Path $taskOutput $taskArch;New-Item -ItemType Directory -Path $taskDirectory|Out-Null
    [IO.File]::WriteAllText((Join-Path $taskDirectory 'PotionServiceAdaptersUnderTest.inc'),$taskAdapters,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $taskDirectory 'PotionStarterBranchUnderTest.inc'),$taskStarter,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $taskDirectory 'PotionPendingBranchUnderTest.inc'),$taskPending,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $taskDirectory 'PotionPreClaimBranchUnderTest.inc'),$taskPreClaim,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $taskDirectory 'PotionSupplyIdentityUnderTest.inc'),$taskIdentity,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $taskDirectory 'PotionIntegratedBlockUnderTest.inc'),$taskBlocked,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $taskDirectory 'PotionServiceNativeEnums.inc'),$taskEnums,[Text.Encoding]::ASCII)
    $taskExe=Join-Path $taskDirectory 'PotionServiceTests.exe';$taskFixture=Join-Path $taskRoot 'Tests\RanLifePotionServiceTests.cpp'
    if($Suite -eq 'restock'){
        $taskFixture=Join-Path $taskRoot 'Tests\RanLifeRestockTests.cpp'
        [IO.File]::WriteAllText((Join-Path $taskDirectory 'SupplyRuntimeUnderTest.inc'),(Get-ActualBlock '\bstruct Runtime\b' $true $taskSupply),[Text.Encoding]::UTF8)
        $taskRestock=(Get-ActualBlock '\binline void Defer\(')+"`r`n"+(Get-ActualBlock '\binline bool BeginVisit\(')+"`r`n"+(Get-ActualBlock '\binline void ReturnVisit\(')
        [IO.File]::WriteAllText((Join-Path $taskDirectory 'PotionRestockHelpersUnderTest.inc'),$taskRestock,[Text.Encoding]::UTF8)
        [IO.File]::WriteAllText((Join-Path $taskDirectory 'PotionMaintainUnderTest.inc'),(Get-ActualBlock '\bbool MaintainHunterPotions\('),[Text.Encoding]::UTF8)
        $taskSale=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeSupplySaleField.inl'))
        $taskSale=[regex]::Replace($taskSale,'(?m)^#include[^\r\n]*','')
        [IO.File]::WriteAllText((Join-Path $taskDirectory 'SupplySaleUnderTest.inc'),$taskSale,[Text.Encoding]::UTF8)
    }
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /W4 /WX /MD /I"{2}" "{3}" /Fo"{4}" /Fe"{5}"' -f $taskVc,$taskArch,$taskDirectory,$taskFixture,(Join-Path $taskDirectory 'tests.obj'),$taskExe
    $taskCompile=& cmd /d /s /c $taskCommand 2>&1;$taskExit=$LASTEXITCODE
    $taskCompile|Set-Content -LiteralPath (Join-Path $taskDirectory 'compile.log') -Encoding utf8
    $taskCompile|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw ('Actual potion adapters compile failed '+$taskArch)}
    $taskResult=& $taskExe 2>&1;$taskExit=$LASTEXITCODE
    $taskResult|Set-Content -LiteralPath (Join-Path $taskDirectory 'tests.log') -Encoding utf8
    $taskResult|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw ('Actual potion adapters failed '+$taskArch)}
}
'Source SHA256='+(Get-FileHash -LiteralPath $taskPath).Hash
'Extracted actual adapter/starter code tested with fake native inventory/save/DB/NPC ports. No production writes, SQL connection, server or real save test.'
'Output='+$taskOutput
