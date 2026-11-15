param([string]$SqlFile='D:\srcuf\SQL\RanLifeAI-CharacterRepair-20261023\02-Restore-MissingAI-FromBackup.sql')
$ErrorActionPreference='Stop'
if($PSVersionTable.PSEdition -eq 'Core'){
 & "$env:WINDIR\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File $PSCommandPath -SqlFile $SqlFile
 if($LASTEXITCODE -ne 0){throw 'Repair SQL validation failed'}
 return
}
$taskDom='C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\Extensions\Microsoft\SQLCommon\Microsoft.SqlServer.TransactSql.ScriptDom.dll'
Add-Type -Path $taskDom
Add-Type -ReferencedAssemblies $taskDom -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Text;
using Microsoft.SqlServer.TransactSql.ScriptDom;
public class RLRepairSqlVisitor : TSqlFragmentVisitor {
 public List<string> Errors=new List<string>();
 public List<ScalarExpression> Templates=new List<ScalarExpression>();
 public List<string> LiteralBodies=new List<string>();
 public int CharacterInserts,StorageInserts;
 bool Temp(SchemaObjectName n){return n!=null && n.Identifiers.Count==1 && n.BaseIdentifier.Value.StartsWith("#RLRepair",StringComparison.Ordinal);}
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
 if($taskErrors.Count){$taskErrors | Format-Table Line,Column,Message | Out-String | Write-Output;throw "Syntax: $Label"}
 return $taskTree
}
function Get-RLValue($Expression,$Values){
 if($Expression -is [Microsoft.SqlServer.TransactSql.ScriptDom.StringLiteral]){return $Expression.Value}
 if($Expression -is [Microsoft.SqlServer.TransactSql.ScriptDom.VariableReference]){
  if(-not $Values.ContainsKey($Expression.Name)){throw "Unknown template variable $($Expression.Name)"}
  return $Values[$Expression.Name]
 }
 if($Expression -is [Microsoft.SqlServer.TransactSql.ScriptDom.BinaryExpression]){
  return (Get-RLValue $Expression.FirstExpression $Values)+(Get-RLValue $Expression.SecondExpression $Values)
 }
 if($Expression -is [Microsoft.SqlServer.TransactSql.ScriptDom.FunctionCall] -and $Expression.FunctionName.Value -eq 'REPLACE'){
  return (Get-RLValue $Expression.Parameters[0] $Values).Replace((Get-RLValue $Expression.Parameters[1] $Values),(Get-RLValue $Expression.Parameters[2] $Values))
 }
 throw "Unsupported template expression $($Expression.GetType().Name)"
}
$taskText=[IO.File]::ReadAllText($SqlFile)
$taskOuter=Get-RLTree $taskText 'outer repair'
$taskVisitor=New-Object RLRepairSqlVisitor
$taskOuter.Accept($taskVisitor)
if($taskVisitor.Errors.Count){throw ($taskVisitor.Errors -join '; ')}
$taskFixtures=@(
 @{'@Source'='[AI_Backup]';'@Accounts'='[RanUser]'},
 @{'@Source'="[AI]]Back'up]";'@Accounts'="[Ran]]Us'er]"}
)
$taskParsed=0
foreach($taskValues in $taskFixtures){
 $taskValues['@CharColumns']='[ChaNum],[UserNum],[ChaName]'
 $taskValues['@CharSelect']='C.[ChaNum],C.[UserNum],C.[ChaName]'
 $taskValues['@StorageColumns']='[UserNum],[SGNum],[UserInven]'
 $taskValues['@StorageSelect']='U.[UserNum],U.[SGNum],U.[UserInven]'
 $taskChar=0;$taskStorage=0
 $taskBodies=@($taskVisitor.LiteralBodies)
 foreach($taskExpression in $taskVisitor.Templates){$taskBodies+=Get-RLValue $taskExpression $taskValues}
 foreach($taskBody in $taskBodies){
  $taskBodyTree=Get-RLTree $taskBody 'complete literal/generated template'
  $taskBodyVisitor=New-Object RLRepairSqlVisitor
  $taskBodyTree.Accept($taskBodyVisitor)
  if($taskBodyVisitor.Errors.Count){throw ($taskBodyVisitor.Errors -join '; ')}
  $taskChar+=$taskBodyVisitor.CharacterInserts;$taskStorage+=$taskBodyVisitor.StorageInserts
  ++$taskParsed
 }
 if($taskChar -ne 1 -or $taskStorage -ne 1){throw "Expected exactly one AI character/storage INSERT template: $taskChar / $taskStorage"}
}
foreach($taskGuard in @('SET @Apply=0','SET @ExpectedRestoreCount=NULL','SET @ConfirmTrustedBackup=0',
 'SET @ConfirmMaintenanceAndBackups=0','SET @AllowIdentityAdvance=0','SOURCE_AI_NOT_PROVEN',
 'EXISTING_CHARACTER_CONFLICT','REAL_ACCOUNT_ID_COLLISION','REAL_FULL_ACCOUNT_ID_COLLISION',
 'TARGET_STORAGE_EXISTS','ENABLED_TRIGGER_REQUIRES_REVIEW','INCOMING_FOREIGN_KEY_REQUIRES_REVIEW',
 'PLAN_COUNT_CHANGED','ROLLBACK TRANSACTION','COMMIT TRANSACTION')){
 if(-not $taskText.Contains($taskGuard)){throw "Missing safety guard $taskGuard"}
}
"PASS SQL2008 parser: outer repair + $taskParsed complete literal/generated queries across normal/quoted DB-name fixtures."
'PASS AST: only local temp writes plus the two planned INSERT targets (dbo.ChaInfo/dbo.UserInven); no UPDATE/DELETE/MERGE/DBCC/persistent DDL.'
'PASS source contracts: preview defaults and critical collision/maintenance/source/count/rollback gates present.'
'NO live DB execution, schema binding, transaction/trigger behavior or gameplay verification was performed.'
