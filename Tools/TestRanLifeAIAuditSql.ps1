param(
    [string]$SqlFile = 'D:\srcuf\SQL\AuditRanLifeAI-Full-ReadOnly.sql',
    [string]$Output = 'D:\srcuf\_Build\RanLifeAI-AuditSql-Tests',
    [string]$ScriptDom = 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\Extensions\Microsoft\SQLCommon\Microsoft.SqlServer.TransactSql.ScriptDom.dll'
)
$ErrorActionPreference = 'Stop'
# The installed VS ScriptDom assembly targets .NET Framework 4. Build its small
# visitor with the matching compiler/runtime rather than PowerShell 7 CoreCLR.
if ($PSVersionTable.PSEdition -eq 'Core') {
    & "$env:WINDIR\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File $PSCommandPath -SqlFile $SqlFile -Output $Output -ScriptDom $ScriptDom
    if ($LASTEXITCODE -ne 0) {throw "Framework ScriptDom audit validation failed: $LASTEXITCODE"}
    return
}
Add-Type -Path $ScriptDom
if (-not ('RanLifeAuditSqlVisitor' -as [type])) {
    Add-Type -ReferencedAssemblies $ScriptDom -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Text;
using Microsoft.SqlServer.TransactSql.ScriptDom;
public sealed class RanLifeAuditSqlVisitor : TSqlFragmentVisitor
{
    public readonly List<string> Writes = new List<string>();
    public readonly List<string> Dynamic = new List<string>();
    public readonly List<string> NamedReads = new List<string>();
    public int UnsupportedDynamic;
    bool IsAuditTemp(SchemaObjectName name)
    {
        return name!=null && name.BaseIdentifier!=null &&
            name.BaseIdentifier.Value.StartsWith("#RLAudit",StringComparison.Ordinal) &&
            name.ServerIdentifier==null && name.DatabaseIdentifier==null && name.SchemaIdentifier==null;
    }
    void CheckTarget(TableReference target, TSqlFragment node)
    {
        NamedTableReference named=target as NamedTableReference;
        if (!(target is VariableTableReference) && (named==null || !IsAuditTemp(named.SchemaObject)))
            Writes.Add("Persistent/unknown DML target at line " + node.StartLine);
    }
    public override void ExplicitVisit(InsertStatement node)
    { CheckTarget(node.InsertSpecification.Target,node);base.ExplicitVisit(node); }
    public override void ExplicitVisit(UpdateStatement node)
    { CheckTarget(node.UpdateSpecification.Target,node);base.ExplicitVisit(node); }
    public override void ExplicitVisit(DeleteStatement node)
    { CheckTarget(node.DeleteSpecification.Target,node);base.ExplicitVisit(node); }
    public override void ExplicitVisit(MergeStatement node)
    { CheckTarget(node.MergeSpecification.Target,node);base.ExplicitVisit(node); }
    public override void ExplicitVisit(CreateTableStatement node)
    { if(!IsAuditTemp(node.SchemaObjectName))Writes.Add("CREATE TABLE at line " + node.StartLine);base.ExplicitVisit(node); }
    public override void ExplicitVisit(AlterTableAddTableElementStatement node)
    { Writes.Add("ALTER TABLE at line " + node.StartLine);base.ExplicitVisit(node); }
    public override void ExplicitVisit(DropTableStatement node)
    {
        foreach(SchemaObjectName name in node.Objects)
            if(!IsAuditTemp(name))Writes.Add("DROP TABLE at line " + node.StartLine);
        base.ExplicitVisit(node);
    }
    public override void ExplicitVisit(TruncateTableStatement node)
    { Writes.Add("TRUNCATE TABLE at line " + node.StartLine);base.ExplicitVisit(node); }
    public override void ExplicitVisit(SelectStatement node)
    {
        if (node.Into!=null && !IsAuditTemp(node.Into)) Writes.Add("SELECT INTO at line " + node.StartLine);
        base.ExplicitVisit(node);
    }
    public override void ExplicitVisit(NamedTableReference node)
    {
        NamedReads.Add(node.SchemaObject.BaseIdentifier.Value + " at line " + node.StartLine);
        base.ExplicitVisit(node);
    }
    public override void ExplicitVisit(ExecuteStatement node)
    {
        ExecutableStringList strings = node.ExecuteSpecification.ExecutableEntity as ExecutableStringList;
        if (strings != null)
        {
            StringBuilder sql = new StringBuilder();bool complete = true;
            foreach (ValueExpression part in strings.Strings)
            {
                StringLiteral literal = part as StringLiteral;
                if (literal == null) { complete = false;break; }
                sql.Append(literal.Value);
            }
            if (complete) Dynamic.Add(sql.ToString());else ++UnsupportedDynamic;
        }
        else ++UnsupportedDynamic; // Stored-procedure execution needs its own body review.
        base.ExplicitVisit(node);
    }
}
'@
}
$taskParser = New-Object Microsoft.SqlServer.TransactSql.ScriptDom.TSql100Parser($true)
function Get-TaskAst([string]$Text, [string]$Label) {
    $taskErrors = $null
    $taskAst = $taskParser.Parse((New-Object IO.StringReader($Text)), [ref]$taskErrors)
    if ($taskErrors.Count) {
        $taskErrors | Select-Object Line, Column, Message | Format-Table | Out-String | Write-Output
        throw "SQL Server 2008 syntax failed: $Label"
    }
    if ($null -eq $taskAst) {throw "SQL parser returned no AST: $Label"}
    return $taskAst
}
New-Item -ItemType Directory -Force -Path $Output | Out-Null
Start-Transcript -Path (Join-Path $Output 'results.log') -Force | Out-Null
try {
    $taskText = [IO.File]::ReadAllText($SqlFile)
    $taskOuter = Get-TaskAst $taskText 'outer audit'
    $taskVisitor = New-Object RanLifeAuditSqlVisitor
    $taskOuter.Accept($taskVisitor)
    if ($taskVisitor.UnsupportedDynamic) {throw 'Non-literal dynamic SQL needs separate reconstruction and review'}
    if ($taskVisitor.Writes.Count) {throw ($taskVisitor.Writes -join '; ')}
    foreach ($taskRead in $taskVisitor.NamedReads) {
        if ($taskRead -match '^(RanLifeAI|ChaInfo|UserInfo|RanLifeNamePool) at ') {
            throw "Optional user-table data reference in outer batch can fail compilation before its IF guard: $taskRead"
        }
    }
    $taskBodies = @($taskVisitor.Dynamic)
    for ($taskIndex=0; $taskIndex -lt $taskBodies.Count; ++$taskIndex) {
        $taskBodyAst = Get-TaskAst $taskBodies[$taskIndex] "dynamic body $($taskIndex+1)"
        $taskBodyVisitor = New-Object RanLifeAuditSqlVisitor
        $taskBodyAst.Accept($taskBodyVisitor)
        if ($taskBodyVisitor.Writes.Count) {throw ($taskBodyVisitor.Writes -join '; ')}
        if ($taskBodyVisitor.UnsupportedDynamic) {throw 'Nested non-literal dynamic SQL requires review'}
        if ($taskBodyVisitor.Dynamic.Count) {$taskBodies += @($taskBodyVisitor.Dynamic)}
    }
    "PASS: SQL Server 2008 ScriptDom parsed outer audit and $($taskBodies.Count) literal dynamic bodies."
    'PASS: writes target only local table variables or exact #RLAudit* local temp tables; no persistent DML/table DDL/SELECT INTO found.'
    'PASS: optional RanLifeAI/ChaInfo/UserInfo/RanLifeNamePool data references are absent from outer batch.'
    'NO live database execution, schema binding, data mutation, server/client run, or runtime AI validation performed.'
} finally {Stop-Transcript | Out-Null}
