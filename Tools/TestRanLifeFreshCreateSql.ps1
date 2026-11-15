param([string]$SqlRoot='D:\srcuf\SQL\RanLifeAI-FreshCreate-20261023',
      [string]$ExportSql='')
$ErrorActionPreference='Stop'
if($PSVersionTable.PSEdition -eq 'Core'){
 & "$env:WINDIR\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File $PSCommandPath -SqlRoot $SqlRoot -ExportSql $ExportSql
 if($LASTEXITCODE -ne 0){throw 'Fresh AI SQL validation failed'}
 return
}
$taskDom='C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\Extensions\Microsoft\SQLCommon\Microsoft.SqlServer.TransactSql.ScriptDom.dll'
Add-Type -Path $taskDom
Add-Type -ReferencedAssemblies $taskDom -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Text;
using Microsoft.SqlServer.TransactSql.ScriptDom;
public class RLFreshSqlVisitor : TSqlFragmentVisitor {
 public List<string> Errors=new List<string>();
 public List<ScalarExpression> Templates=new List<ScalarExpression>();
 public List<string> LiteralBodies=new List<string>();
 public int CharacterInserts,StorageInserts;
 bool Temp(SchemaObjectName n){return n!=null && n.Identifiers.Count==1 &&
  (n.BaseIdentifier.Value.StartsWith("#RLFresh",StringComparison.Ordinal) || n.BaseIdentifier.Value=="#RLRepairFresh");}
 public override void ExplicitVisit(SetVariableStatement n){
  if(n.Variable.Name.Equals("@SQL",StringComparison.OrdinalIgnoreCase))Templates.Add(n.Expression);
  base.ExplicitVisit(n);
 }
 public override void ExplicitVisit(ExecuteStatement n){
  var s=n.ExecuteSpecification.ExecutableEntity as ExecutableStringList;
  if(s!=null){var b=new StringBuilder();foreach(var v in s.Strings){var l=v as StringLiteral;if(l==null){Errors.Add("Nonliteral EXEC");return;}b.Append(l.Value);}LiteralBodies.Add(b.ToString());}
  else {var p=n.ExecuteSpecification.ExecutableEntity as ExecutableProcedureReference;
   if(p==null || p.ProcedureReference==null || p.ProcedureReference.ProcedureReference==null ||
    !p.ProcedureReference.ProcedureReference.Name.BaseIdentifier.Value.Equals("sp_executesql",StringComparison.OrdinalIgnoreCase))Errors.Add("Unexpected stored procedure EXEC");
   else if(p.Parameters.Count>0){var l=p.Parameters[0].ParameterValue as StringLiteral;if(l!=null)LiteralBodies.Add(l.Value);}
  }base.ExplicitVisit(n);
 }
 public override void ExplicitVisit(InsertStatement n){
  var t=n.InsertSpecification.Target as NamedTableReference;
  if(t==null || !Temp(t.SchemaObject)){
   if(t!=null && t.SchemaObject.Identifiers.Count==2 && t.SchemaObject.SchemaIdentifier.Value=="dbo" && t.SchemaObject.BaseIdentifier.Value=="ChaInfo")++CharacterInserts;
   else if(t!=null && t.SchemaObject.Identifiers.Count==2 && t.SchemaObject.SchemaIdentifier.Value=="dbo" && t.SchemaObject.BaseIdentifier.Value=="UserInven")++StorageInserts;
   else Errors.Add("Unexpected INSERT target at "+n.StartLine);
  }base.ExplicitVisit(n);
 }
 public override void ExplicitVisit(UpdateStatement n){Errors.Add("UPDATE is forbidden");}
 public override void ExplicitVisit(DeleteStatement n){Errors.Add("DELETE is forbidden");}
 public override void ExplicitVisit(MergeStatement n){Errors.Add("MERGE is forbidden");}
 public override void ExplicitVisit(TruncateTableStatement n){Errors.Add("TRUNCATE is forbidden");}
 public override void ExplicitVisit(DbccStatement n){Errors.Add("DBCC is forbidden");}
 public override void ExplicitVisit(CreateTableStatement n){if(!Temp(n.SchemaObjectName))Errors.Add("Persistent CREATE TABLE");base.ExplicitVisit(n);}
 public override void ExplicitVisit(AlterTableAddTableElementStatement n){Errors.Add("ALTER TABLE is forbidden");}
 public override void ExplicitVisit(DropTableStatement n){foreach(var t in n.Objects)if(!Temp(t))Errors.Add("Persistent DROP TABLE");}
 public override void ExplicitVisit(SelectStatement n){if(n.Into!=null && !Temp(n.Into))Errors.Add("Persistent SELECT INTO");base.ExplicitVisit(n);}
}
'@
$taskParser=New-Object Microsoft.SqlServer.TransactSql.ScriptDom.TSql100Parser($true)
function Get-RLTree([string]$Text,[string]$Label){
 $taskErrors=$null
 $taskTree=$taskParser.Parse((New-Object IO.StringReader($Text)),[ref]$taskErrors)
 if($taskErrors.Count){throw ("Syntax: $Label`n"+($taskErrors | Format-Table Line,Column,Message | Out-String)+"`n"+$Text)}
 return $taskTree
}
function Get-RLValue($Expression,$Values){
 if($Expression -is [Microsoft.SqlServer.TransactSql.ScriptDom.StringLiteral]){return $Expression.Value}
 if($Expression -is [Microsoft.SqlServer.TransactSql.ScriptDom.VariableReference]){
  if(-not $Values.ContainsKey($Expression.Name)){throw "Unknown SQL template variable $($Expression.Name)"}
  return $Values[$Expression.Name]
 }
 if($Expression -is [Microsoft.SqlServer.TransactSql.ScriptDom.BinaryExpression]){
  return (Get-RLValue $Expression.FirstExpression $Values)+(Get-RLValue $Expression.SecondExpression $Values)
 }
 if($Expression -is [Microsoft.SqlServer.TransactSql.ScriptDom.FunctionCall] -and $Expression.FunctionName.Value -eq 'REPLACE'){
  return (Get-RLValue $Expression.Parameters[0] $Values).Replace((Get-RLValue $Expression.Parameters[1] $Values),(Get-RLValue $Expression.Parameters[2] $Values))
 }
 throw "Unsupported SQL template expression $($Expression.GetType().Name)"
}
$taskText=[IO.File]::ReadAllText((Join-Path $SqlRoot '02-Create-FreshAI-PreviewApply.sql'))
$taskTree=Get-RLTree $taskText 'outer create script'
$taskVisitor=New-Object RLFreshSqlVisitor
$taskTree.Accept($taskVisitor)
if($taskVisitor.Errors.Count){throw ($taskVisitor.Errors -join '; ')}
$taskParsed=0
foreach($taskAccount in @('[RanUser]',"[Ran]]Us'er]")){
 $taskValues=@{'@Accounts'=$taskAccount;'@ColumnList'='[ChaNum],[ChaName],[UserNum]';
  '@SelectList'='R.UserNum,R.AIName,S.UserNum';'@NullPredicate'='S.[ChaHP] IS NULL';
  '@BlobPredicate'='ISNULL(DATALENGTH(S.[ChaSkills]),0)=0'}
 $taskBodies=@($taskVisitor.LiteralBodies)
 foreach($taskExpression in $taskVisitor.Templates){$taskBodies+=Get-RLValue $taskExpression $taskValues}
 $taskChar=0;$taskStorage=0
 foreach($taskBody in $taskBodies){
  $taskBodyTree=Get-RLTree $taskBody 'complete generated/literal query'
  $taskBodyVisitor=New-Object RLFreshSqlVisitor
  $taskBodyTree.Accept($taskBodyVisitor)
  if($taskBodyVisitor.Errors.Count){throw ($taskBodyVisitor.Errors -join '; ')}
  $taskChar+=$taskBodyVisitor.CharacterInserts;$taskStorage+=$taskBodyVisitor.StorageInserts
  ++$taskParsed
 }
 if($taskChar -ne 1 -or $taskStorage -ne 1){throw "Expected exactly one AI character/storage INSERT template: $taskChar/$taskStorage"}
}
foreach($taskGuard in @('SET @Apply=0','SET @ExpectedCreateCount=500',
 'SET @ConfirmFreshLevelOne=0','SET @ConfirmMaintenanceAndBackups=0','SET @AllowIdentityAdvance=0',
 'TARGET_CHARACTER_ID_EXISTS','TARGET_CHARACTER_OWNER_EXISTS','TARGET_NAME_EXISTS','TARGET_STORAGE_EXISTS',
 'REAL_ACCOUNT_ID_COLLISION','FULL_ACCOUNT_ID_COLLISION','ENABLED_TRIGGER_REQUIRES_REVIEW',
 'INCOMING_FOREIGN_KEY_REQUIRES_REVIEW','OMITTED_REQUIRED_COLUMN_NO_DEFAULT',
 'ROLLBACK TRANSACTION','COMMIT TRANSACTION','PASS_FRESH_AI_CREATED_500')){
 if(-not $taskText.Contains($taskGuard)){throw "Missing safety guard $taskGuard"}
}
$taskVerify=Join-Path $SqlRoot '03-Verify-FreshAI-ReadOnly.sql'
if(Test-Path -LiteralPath $taskVerify){
 $taskVerifyTree=Get-RLTree ([IO.File]::ReadAllText($taskVerify)) 'read-only verification'
 $taskVerifyVisitor=New-Object RLFreshSqlVisitor
 $taskVerifyTree.Accept($taskVerifyVisitor)
 if($taskVerifyVisitor.Errors.Count -or $taskVerifyVisitor.CharacterInserts -or $taskVerifyVisitor.StorageInserts){throw 'Verification script writes persistent data'}
 foreach($taskBody in $taskVerifyVisitor.LiteralBodies){
  $taskChildTree=Get-RLTree $taskBody 'verification literal query'
  $taskChild=New-Object RLFreshSqlVisitor;$taskChildTree.Accept($taskChild)
  if($taskChild.Errors.Count -or $taskChild.CharacterInserts -or $taskChild.StorageInserts){throw 'Verification dynamic query writes persistent data'}
 }
}
if($ExportSql){
 $taskExportTree=Get-RLTree ([IO.File]::ReadAllText($ExportSql)) 'native-export SQL (mock data fixture)'
 $taskExportVisitor=New-Object RLFreshSqlVisitor;$taskExportTree.Accept($taskExportVisitor)
 if($taskExportVisitor.Errors.Count -or $taskExportVisitor.CharacterInserts -or $taskExportVisitor.StorageInserts){throw 'Export staging SQL writes persistent data'}
 'PASS generated exporter SQL: SQL2008 parser and temp-table-only AST.'
}
"PASS SQL2008 parser: outer creation + $taskParsed complete literal/generated queries (normal and quoted account DB)."
'PASS AST: only local temp writes plus exact dbo.ChaInfo and dbo.UserInven INSERT templates; no UPDATE/DELETE/MERGE/DBCC/persistent DDL.'
'PASS source contracts: preview defaults, exact500, maintenance/collision/schema gates, rollback and commit present.'
'NO live SQL execution, target-schema binding, real Glogic, gameplay, trigger or transaction integration test was performed.'
