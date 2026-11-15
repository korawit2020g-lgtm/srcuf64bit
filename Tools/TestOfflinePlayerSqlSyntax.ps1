param(
    [string]$Output='D:\srcuf\_Build\OfflinePlayerSqlSyntax-Tests',
    [string]$ScriptDom='C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\Extensions\Microsoft\SQLCommon\Microsoft.SqlServer.TransactSql.ScriptDom.dll'
)
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
Add-Type -Path $ScriptDom
$taskSql=[IO.File]::ReadAllText((Join-Path $taskRoot 'Database\OfflinePlayer\Migration-P2-AccountSessions.sql'))
$taskParser=New-Object Microsoft.SqlServer.TransactSql.ScriptDom.TSql100Parser($true)
$taskBatches=@($taskSql)+@([regex]::Matches($taskSql,"EXEC\(N'((?:[^']|'')*)'\);") |
    ForEach-Object {$_.Groups[1].Value.Replace("''","'")})
if($taskBatches.Count -ne 7){throw 'Expected one outer migration and six dynamic procedure bodies'}
New-Item -ItemType Directory -Force -Path $Output | Out-Null
Start-Transcript -Path (Join-Path $Output 'results.log') -Force | Out-Null
try{
    foreach($taskBatch in $taskBatches){
        $taskErrors=$null
        $taskAst=$taskParser.Parse((New-Object IO.StringReader($taskBatch)),[ref]$taskErrors)
        if($taskErrors.Count -gt 0){$taskErrors | Select-Object Line,Column,Message;throw 'SQL2008 syntax errors'}
        if($null -eq $taskAst){throw 'SQL parser returned no AST'}
    }
    "Microsoft ScriptDom TSql100Parser syntax PASS: $($taskBatches.Count) batches, including dynamic procedure bodies. NO database executed."
}finally{Stop-Transcript | Out-Null}
