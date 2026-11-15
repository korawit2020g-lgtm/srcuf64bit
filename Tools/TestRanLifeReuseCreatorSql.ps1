$ErrorActionPreference='Stop'
if($PSVersionTable.PSEdition -eq 'Core') {
 & "$env:WINDIR\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File $PSCommandPath
 if($LASTEXITCODE -ne 0) { throw 'Reuse creator SQL validation failed' }
 return
}
$taskRoot=Split-Path -Parent $PSScriptRoot
$taskDom='C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\Extensions\Microsoft\SQLCommon\Microsoft.SqlServer.TransactSql.ScriptDom.dll'
Add-Type -Path $taskDom
Add-Type -ReferencedAssemblies $taskDom -TypeDefinition @'
using System;
using System.Collections.Generic;
using Microsoft.SqlServer.TransactSql.ScriptDom;
public class RLReuseVisitor : TSqlFragmentVisitor {
 public int Updates, Inserts, SelectInto, Dbcc;
 public List<string> Errors=new List<string>();
 public override void ExplicitVisit(UpdateStatement n){ Updates++; var t=n.UpdateSpecification.Target as NamedTableReference; if(t==null || !(t.SchemaObject.BaseIdentifier.Value=="RanLifeAI" || t.SchemaObject.BaseIdentifier.Value=="R"))Errors.Add("Unexpected UPDATE target");base.ExplicitVisit(n); }
 public override void ExplicitVisit(InsertStatement n){ Inserts++; var t=n.InsertSpecification.Target as NamedTableReference;if(t==null || t.SchemaObject.BaseIdentifier.Value!="#RLReuseNames")Errors.Add("Unexpected INSERT target");base.ExplicitVisit(n); }
 public override void ExplicitVisit(SelectStatement n){ if(n.Into!=null){SelectInto++;if(n.Into.BaseIdentifier.Value!="RanLifeAI_ReuseCreator_Backup_20261023")Errors.Add("Unexpected SELECT INTO");}base.ExplicitVisit(n); }
 public override void ExplicitVisit(DbccStatement n){ Dbcc++;base.ExplicitVisit(n); }
 public override void ExplicitVisit(DeleteStatement n){ Errors.Add("DELETE forbidden"); }
 public override void ExplicitVisit(MergeStatement n){ Errors.Add("MERGE forbidden"); }
 public override void ExplicitVisit(TruncateTableStatement n){ Errors.Add("TRUNCATE forbidden"); }
 public override void ExplicitVisit(DropTableStatement n){ foreach(var t in n.Objects)if(t.BaseIdentifier.Value!="#RLReuseNames")Errors.Add("Persistent DROP forbidden"); }
 public override void ExplicitVisit(ExecuteStatement n){ Errors.Add("Unexpected EXEC"); }
}
'@
$taskParser=New-Object Microsoft.SqlServer.TransactSql.ScriptDom.TSql100Parser($true)
$taskFolder=Join-Path $taskRoot 'SQL\RanLifeAI-ReuseCreator-20261023'
foreach($taskFile in (Get-ChildItem -LiteralPath $taskFolder -Filter '*.sql')) {
 $taskText=[IO.File]::ReadAllText($taskFile.FullName)
 $taskErrors=$null
 $taskTree=$taskParser.Parse((New-Object IO.StringReader($taskText)),[ref]$taskErrors)
 if($taskErrors.Count) { $taskErrors | Format-Table Line,Column,Message; throw ('SQL syntax failed: '+$taskFile.Name) }
 $taskVisitor=New-Object RLReuseVisitor
 $taskTree.Accept($taskVisitor)
 if($taskVisitor.Errors.Count) { throw ($taskVisitor.Errors -join '; ') }
 if($taskFile.Name.StartsWith('01-') -and ($taskVisitor.Updates -ne 1 -or $taskVisitor.Inserts -ne 1 -or $taskVisitor.SelectInto -ne 1 -or $taskVisitor.Dbcc -ne 1)) { throw 'Prepare mutation shape changed' }
 if($taskFile.Name.StartsWith('02-') -and ($taskVisitor.Updates -ne 1 -or $taskVisitor.Inserts -ne 0 -or $taskVisitor.SelectInto -ne 0 -or $taskVisitor.Dbcc -ne 0)) { throw 'Restore mutation shape changed' }
 if($taskFile.Name.StartsWith('03-') -and ($taskVisitor.Updates+$taskVisitor.Inserts+$taskVisitor.SelectInto+$taskVisitor.Dbcc -ne 0)) { throw 'Verify must be read-only' }
 if(-not $taskFile.Name.StartsWith('03-') -and $taskText -notmatch 'SET @Apply=0') { throw 'Preview must be the default' }
 Write-Output ('PASS SQL2008_SYNTAX_AND_MUTATION_TARGETS '+$taskFile.Name)
}
$taskNames=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeNames.h'))
$taskNameRows=@([regex]::Matches($taskNames,'(?m)^\s*"((?:\\[0-7]{3})+)",?\s*$'))
$taskPrepare=[IO.File]::ReadAllText((Join-Path $taskFolder '01-Prepare-OrphanRegistry.sql'))
$taskSqlRows=@([regex]::Matches($taskPrepare,'\((20\d{3}),0x([A-F0-9]+)\)'))
if($taskNameRows.Count -ne 500 -or $taskSqlRows.Count -ne 500) { throw 'Expected exact 500 native names' }
for($taskIndex=0;$taskIndex -lt 500;++$taskIndex) {
 $taskHex=([regex]::Matches($taskNameRows[$taskIndex].Groups[1].Value,'\\([0-7]{3})') | ForEach-Object { [Convert]::ToByte($_.Groups[1].Value,8).ToString('X2') }) -join ''
 if([int]$taskSqlRows[$taskIndex].Groups[1].Value -ne 20000+$taskIndex -or $taskSqlRows[$taskIndex].Groups[2].Value -cne $taskHex) { throw "Native name/order mismatch at $taskIndex" }
}
Write-Output 'PASS EXACT_NATIVE_500_NAME_AND_ID_ORDER'
$taskPopulation=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifePopulationField.cpp'))
$taskDb=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Network\s_COdbcGameChaCreate.cpp'))
if($taskPopulation -notmatch 'identities.size\(\) >= dwTargetCount' -or
 $taskPopulation -notmatch 'ProvisionRanLifePersistentAI\(dwTemplateChaNum, name, userNum, charNum, FALSE\)' -or
 $taskDb -notmatch 'WHERE Enabled=1 AND ChaNum IS NOT NULL AND LifecycleState IN\(1,2\)' -or
 $taskDb -notmatch '@ExistingTemplate<>%u OR @ExistingState<>0 OR @ExistingCha IS NOT NULL') { throw 'Existing creator contract changed; review before using SQL' }
Write-Output 'PASS EXISTING_CREATOR_SOURCE_CONTRACT_ONLY'
& (Join-Path $PSScriptRoot 'TestRanLifeNames.ps1')
Write-Output 'NOT_RUN: SQL Server execution, native creation, game/runtime tests'
