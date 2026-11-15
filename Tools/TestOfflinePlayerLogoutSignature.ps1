param([string]$Output='D:\srcuf\_Build\OfflinePlayerLogoutSignature-Tests')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
$taskSql=[IO.File]::ReadAllText((Join-Path $taskRoot 'Database\OfflinePlayer\Migration-P2-AccountSessions.sql'))
$taskFinish=$taskSql.Substring($taskSql.IndexOf("EXEC(N'CREATE PROCEDURE dbo.sp_FinishOfflineSession")).Replace("''", "'")
$taskGate=[regex]::Match($taskSql,'(?s)IF @LogoutParameters NOT IN.*?(?=BEGIN RAISERROR)').Value.Substring(3).Trim()
$taskRuntimeGate=[regex]::Match($taskFinish,'(?s)IF @Parameters NOT IN.*?(?=BEGIN ROLLBACK)').Value.Substring(3).Trim()
$taskEvaluator=New-Object System.Data.DataTable
$script:taskRowCache=@{}
$script:taskChecks=0
function Assert-Task([bool]$Value,[string]$Message){
    $script:taskChecks++
    if(-not $Value){throw $Message}
}
function Get-TaskClose([string]$Text,[int]$Open){
    $taskDepth=0; $taskQuoted=$false
    for($taskI=$Open;$taskI -lt $Text.Length;$taskI++){
        $taskChar=$Text[$taskI]
        if($taskChar -eq "'"){
            if($taskQuoted -and $taskI+1 -lt $Text.Length -and $Text[$taskI+1] -eq "'"){$taskI++;continue}
            $taskQuoted=-not $taskQuoted;continue
        }
        if($taskQuoted){continue}
        if($taskChar -eq '('){$taskDepth++}
        if($taskChar -eq ')'){$taskDepth--;if($taskDepth -eq 0){return $taskI}}
    }
    throw 'Unbalanced SQL predicate'
}
# Evaluate only metadata predicates extracted from the actual migration. This is
# a source regression, NOT a SQL Server parser, transaction or database test.
function Invoke-TaskScalar([string]$Expression,[object]$Row){
    $taskCacheKey=$null
    if($null -ne $Row){
        $taskCacheKey=$Expression+'|'+$Row.parameter_id+'|'+$Row.system_type_id+'|'+$Row.max_length+'|'+$Row.is_output+'|'+$Row.name
        if($script:taskRowCache.ContainsKey($taskCacheKey)){return $script:taskRowCache[$taskCacheKey]}
        $Expression=[regex]::Replace($Expression,'CASE WHEN parameter_id=(\d+) THEN (\d+) ELSE (\d+) END',{
            param($taskMatch)
            if($Row.parameter_id -eq [int]$taskMatch.Groups[1].Value){$taskMatch.Groups[2].Value}else{$taskMatch.Groups[3].Value}
        })
        $Expression=[regex]::Replace($Expression,'(?s)CASE parameter_id(.*?)END',{
            param($taskMatch)
            $taskPairs=[regex]::Matches($taskMatch.Groups[1].Value,"WHEN (\d+) THEN N'([^']*)'")
            $taskName=$null
            foreach($taskPair in $taskPairs){if($Row.parameter_id -eq [int]$taskPair.Groups[1].Value){$taskName=$taskPair.Groups[2].Value}}
            if($null -eq $taskName){throw 'Missing CASE ordinal'}
            "'"+$taskName.Replace("'","''")+"'"
        })
        foreach($taskField in @('parameter_id','system_type_id','max_length','is_output','name')){
            $taskValue=[string]$Row.$taskField
            if($taskField -eq 'name'){$taskValue="'"+$taskValue.Replace("'","''")+"'"}
            $Expression=[regex]::Replace($Expression,"\b$taskField\b",[System.Text.RegularExpressions.MatchEvaluator]{param($taskMatch) $taskValue})
        }
    }
    $taskValue=[bool]$taskEvaluator.Compute($Expression,'')
    if($null -ne $taskCacheKey){$script:taskRowCache[$taskCacheKey]=$taskValue}
    return $taskValue
}
function Test-TaskRejected([string]$Gate,[object[]]$Rows,[int]$NameBytes=25){
    $taskExpression=$Gate
    # A true first OR term determines the entire rejection predicate; avoid
    # inventing semantics for CASE ordinals absent from an invalid signature.
    $taskFirst=[regex]::Match($Gate,'^@(LogoutParameters|Parameters) NOT IN\([0-9,]+\)').Value
    if(-not $taskFirst){throw 'Expected count rejection term'}
    $taskFirst=$taskFirst -replace '@(LogoutParameters|Parameters)\b',([string]$Rows.Count)
    if(Invoke-TaskScalar $taskFirst $null){return $true}
    while($taskExpression -match '\bEXISTS\('){
        $taskStart=$taskExpression.IndexOf('EXISTS(',[StringComparison]::Ordinal)
        $taskOpen=$taskStart+6
        $taskClose=Get-TaskClose $taskExpression $taskOpen
        $taskQuery=$taskExpression.Substring($taskOpen+1,$taskClose-$taskOpen-1)
        $taskWhere=[regex]::Match($taskQuery,'(?s)^SELECT 1 FROM sys.parameters WHERE object_id=OBJECT_ID\(.*?\) AND\s+(.*)$')
        if(-not $taskWhere.Success){throw 'Unexpected metadata subquery'}
        $taskAny=$false
        foreach($taskRow in $Rows){if(Invoke-TaskScalar $taskWhere.Groups[1].Value $taskRow){$taskAny=$true;break}}
        $taskExpression=$taskExpression.Substring(0,$taskStart)+$taskAny.ToString()+$taskExpression.Substring($taskClose+1)
    }
    $taskOutputs=@($Rows | Where-Object {$_.is_output -ne 0}).Count
    $taskWidth=if($Rows.Count){$Rows[0].max_length}else{0}
    $taskExpression=$taskExpression -replace '@(LogoutParameters|Parameters)\b',([string]$Rows.Count)
    $taskExpression=$taskExpression -replace '@(LogoutOutputs|OutputParameters)\b',([string]$taskOutputs)
    $taskExpression=$taskExpression -replace '@IdWidth\b',([string]$taskWidth) -replace '@NameBytes\b',([string]$NameBytes)
    return Invoke-TaskScalar $taskExpression $null
}
function New-TaskRows([int]$Count,[int]$Mask){
    $taskNames=@('@userId','@usernum','@gametime','@chanum','@svrgrp','@svrnum','@extra','@nReturn','@other','@another')
    for($taskI=0;$taskI -lt $Count;$taskI++){
        [pscustomobject]@{parameter_id=$taskI+1;name=$taskNames[$taskI];system_type_id=$(if($taskI -eq 0){175}else{56});
            max_length=$(if($taskI -eq 0){25}else{4});is_output=$(if($Mask -band (1 -shl $taskI)){1}else{0})}
    }
}
New-Item -ItemType Directory -Force -Path $Output | Out-Null
Start-Transcript -Path (Join-Path $Output 'results.log') -Force | Out-Null
try{
    Assert-Task ($taskGate.Length -gt 500 -and $taskRuntimeGate.Length -gt 500) 'Actual signature gates must be found'
    foreach($taskCount in 0..10){
        foreach($taskMask in 0..((1 -shl $taskCount)-1)){
            $taskRows=@(New-TaskRows $taskCount $taskMask)
            $taskExpected=($taskCount -in @(6,8) -and ($taskMask -eq 0 -or ($taskCount -eq 8 -and $taskMask -eq 128)))
            Assert-Task ((Test-TaskRejected $taskGate $taskRows) -eq (-not $taskExpected)) "Preflight count/output mask $taskCount/$taskMask"
            Assert-Task ((Test-TaskRejected $taskRuntimeGate $taskRows) -eq (-not $taskExpected)) "Runtime count/output mask $taskCount/$taskMask"
        }
    }
    foreach($taskMask in @(0,128)){
        foreach($taskOrdinal in 0..7){
            foreach($taskProperty in @('name','system_type_id','max_length')){
                $taskRows=@(New-TaskRows 8 $taskMask)
                switch($taskProperty){
                    'name' {$taskRows[$taskOrdinal].name='@unexpected';$taskExpected=($taskMask -eq 0)}
                    'system_type_id' {$taskRows[$taskOrdinal].system_type_id=231;$taskExpected=$false}
                    'max_length' {$taskRows[$taskOrdinal].max_length=0;$taskExpected=$false}
                }
                Assert-Task ((Test-TaskRejected $taskGate $taskRows) -eq (-not $taskExpected)) "Preflight $taskMask/$taskOrdinal/$taskProperty"
                Assert-Task ((Test-TaskRejected $taskRuntimeGate $taskRows) -eq (-not $taskExpected)) "Runtime $taskMask/$taskOrdinal/$taskProperty"
            }
        }
        foreach($taskWidth in @(1,24,25,26)){
            $taskRows=@(New-TaskRows 8 $taskMask);$taskRows[0].max_length=$taskWidth
            Assert-Task ((Test-TaskRejected $taskGate $taskRows) -eq ($taskMask -eq 128 -and $taskWidth -ne 25)) 'Reviewed custom ID width must be exactly char25'
            Assert-Task ((Test-TaskRejected $taskRuntimeGate $taskRows) -eq ($taskWidth -lt 25 -or ($taskMask -eq 128 -and $taskWidth -ne 25))) 'Runtime must also reject account-name truncation'
        }
        $taskRows=@(New-TaskRows 8 $taskMask);$taskRows[0].system_type_id=167
        Assert-Task ((Test-TaskRejected $taskGate $taskRows) -eq ($taskMask -eq 128)) 'Only canonical INPUT form permits varchar'
        Assert-Task ((Test-TaskRejected $taskRuntimeGate $taskRows) -eq ($taskMask -eq 128)) 'Runtime varchar compatibility is identical'
    }
    $taskCustomCall='EXEC dbo.user_logout @Name,@UserNum,@GameTime,@Char,@ClaimGroup,@ClaimServer,0,@LegacyReturn OUTPUT;'
    Assert-Task ($taskFinish.Contains($taskCustomCall)) 'Reviewed call must bind unused extra=0 and an OUTPUT local'
    Assert-Task ($taskFinish.Contains('SET @LegacyReturn=NULL;')) 'Unset legacy return is initialized safely'
    Assert-Task (([regex]::Matches($taskFinish,'@LegacyReturn')).Count -eq 3) 'Legacy output is never treated as success proof'
    Assert-Task ($taskFinish.IndexOf('SET NOCOUNT ON;',$taskFinish.IndexOf($taskCustomCall)) -gt $taskFinish.IndexOf($taskCustomCall)) 'Restore NOCOUNT after the legacy procedure'
    Assert-Task ($taskFinish.Contains('AND UserLoginState=0') -and $taskFinish.Contains('XACT_STATE()<>1')) 'Observed logout and transaction safety must remain'
    $taskReplayAt=$taskFinish.IndexOf('IF EXISTS(SELECT 1 FROM dbo.OfflinePlayerSessions WHERE OwnerToken=@OwnerToken AND UserNum=@UserNum AND State=0)')
    Assert-Task ($taskReplayAt -ge 0 -and $taskReplayAt -lt $taskFinish.IndexOf('BEGIN TRANSACTION;')) 'Confirmed released token retry must return before invoking legacy logout again'
    $taskAgent=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Network\OfflinePlayerAgentRuntime.inl'))
    Assert-Task ($taskAgent -match 'FinishOfflineSession\(owner.wire.user,owner.wire.token,\s*owner.game,owner.total,owner.offline\)!=1\) continue;') 'Ambiguous finish response must retain the same token and retry rather than release login'
    "Logout signature actual-source predicate regression: PASS ($script:taskChecks checks). NO SQL Server/DB executed."
}finally{Stop-Transcript | Out-Null}
