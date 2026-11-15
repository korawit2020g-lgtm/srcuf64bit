param([ValidateSet('both','x86','x64')][string]$Architecture='both')
$ErrorActionPreference='Stop'
$taskRoot='F:\srcuf64bit'
$taskOutput=Join-Path $taskRoot ('test-results\SupplyOfferField-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
$taskSource=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeSupplyField.inl'))
function Extract-Block([string]$marker,[bool]$struct=$false){
    $taskStart=$taskSource.IndexOf($marker,[StringComparison]::Ordinal)
    if($taskStart -lt 0){throw ('Missing actual source block '+$marker)}
    $taskOpen=$taskSource.IndexOf('{',$taskStart);$taskDepth=0
    for($taskIndex=$taskOpen;$taskIndex -lt $taskSource.Length;++$taskIndex){
        if($taskSource[$taskIndex] -eq '{'){++$taskDepth}
        elseif($taskSource[$taskIndex] -eq '}'){--$taskDepth;if(!$taskDepth){return $taskSource.Substring($taskStart,$taskIndex-$taskStart+1)+$(if($struct){';'}else{''})}}
    }
    throw 'Unclosed adapter block'
}
$taskBlocks=@((Extract-Block 'inline bool Compatible'),(Extract-Block 'inline DWORD EquippedStock'),(Extract-Block 'inline DWORD Stock'),(Extract-Block 'struct Offer' $true),(Extract-Block 'inline bool ReadOffer'))
$taskExtract='namespace RanLife { namespace SupplyDetail {'+"`r`n"+($taskBlocks -join "`r`n")+"`r`n}}"
New-Item -ItemType Directory -Path $taskOutput|Out-Null
$taskPython='C:\Users\admin\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe'
& $taskPython (Join-Path $taskRoot 'Tools\AuditRanLifeBasicAmmoAssets.py') | Set-Content -LiteralPath (Join-Path $taskOutput 'NativeAssetAudit.txt') -Encoding utf8
if($LASTEXITCODE -ne 0){throw 'Native asset audit failed'}
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskArchs=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
foreach($taskArch in $taskArchs){
    $taskDir=Join-Path $taskOutput $taskArch;New-Item -ItemType Directory -Path $taskDir|Out-Null
    [IO.File]::WriteAllText((Join-Path $taskDir 'RanLifeSupplyOfferAdapterUnderTest.inc'),$taskExtract,[Text.Encoding]::UTF8)
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /MT /Gm- /D_CRT_SECURE_NO_WARNINGS /I"{2}" /Fo"{3}" /Fe"{4}" "{5}"' -f $taskVc,$taskArch,$taskDir,(Join-Path $taskDir 'Test.obj'),(Join-Path $taskDir 'Test.exe'),(Join-Path $taskRoot 'Tests\RanLifeSupplyOfferFieldTests.cpp')
    & $env:ComSpec /d /s /c $taskCommand
    if($LASTEXITCODE -ne 0){throw ('Compile failed '+$taskArch)}
    & (Join-Path $taskDir 'Test.exe')
    if($LASTEXITCODE -ne 0){throw ('Tests failed '+$taskArch)}
}
'Output: '+$taskOutput
'Actual production Compatible/EquippedStock/Stock/ReadOffer extracted; honest preflight mock separately checked by TestRanLifeSupplyPurchaseField native-prefix tests. Fake acceptance/NPC/inventory. No live server, SQL or deployment.'
