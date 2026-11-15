param([string]$Output='D:\srcuf\_Build\RanLifeFreshProfileExport-Tests',[string]$SourceRoot='D:\srcuf')
$ErrorActionPreference='Stop'
$taskTestRoot=Split-Path -Parent $PSScriptRoot
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
Add-Type -Path 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\Extensions\Microsoft\SQLCommon\Microsoft.SqlServer.TransactSql.ScriptDom.dll'
$taskParser=New-Object Microsoft.SqlServer.TransactSql.ScriptDom.TSql100Parser($true)
$taskSource=Join-Path $SourceRoot 'Lib_Network\RanLifeFreshProfileSqlExport.inl'
$taskText=[IO.File]::ReadAllText($taskSource)
foreach($taskRequired in @('RanLifeBuildAutoProfile(user,name,profile)','CREATE_NEW','MoveFileExA(temporary.c_str(),path,MOVEFILE_WRITE_THROUGH)',
 'std::locale::classic()','CONVERT(varbinary(max),0x','GLCONST_CHAR::VAID_CHAR_DATA2','MAX_BLOB_BYTES','MAX_PROFILE_BYTES')){
 if(-not $taskText.Contains($taskRequired)){throw "Missing native/export contract: $taskRequired"}
}
if($taskText -match '\b(SQLExecDirect|SQLExecute|WriteImage|CreateNewCharacter|CreateCharacterWithExpectedIdentity|GetCharacterInfo|DBCC)\s*\('){
 throw 'Export may not query, create or mutate persistent characters'
}
New-Item -ItemType Directory -Force -Path $Output | Out-Null
$taskDefinitions=[IO.File]::ReadAllText((Join-Path $SourceRoot 'Lib_Client\G-Logic\GLCharDefine.h'),[Text.Encoding]::GetEncoding(28591))
$taskMappings=[IO.File]::ReadAllText((Join-Path $SourceRoot 'Lib_Client\G-Logic\GLCharDefine.cpp'),[Text.Encoding]::GetEncoding(28591))
$taskDeclarations=@('#pragma once')
foreach($taskEnum in @('EMCHARCLASS','EMCHARINDEX','EMCHARGENDER')){
 $taskMatch=[regex]::Match($taskDefinitions,'(?s)\benum\s+'+$taskEnum+'\s*\{.*?\}\s*;')
 if(-not $taskMatch.Success){throw "Actual character enum not found: $taskEnum"}
 $taskDeclarations+=[regex]::Replace($taskMatch.Value,'(?m)//[^\r\n]*','')
}
foreach($taskMapping in @('CharClassToIndex','CharIndexToClass','CharIndexToGender')){
 $taskMatch=[regex]::Match($taskMappings,'(?sm)^EM(?:CHARINDEX|CHARCLASS|CHARGENDER)\s+'+$taskMapping+'\b[^\{]*\{.*?^\}')
 if(-not $taskMatch.Success){throw "Actual character mapper not found: $taskMapping"}
 $taskBody=[regex]::Replace($taskMatch.Value,'(?m)^\s*GASSERT[^\r\n]*;','    assert(false);')
 $taskDeclarations+=$taskBody
}
[IO.File]::WriteAllText((Join-Path $Output 'FreshExportCharacterEnums.h'),($taskDeclarations -join "`r`n"),[Text.Encoding]::ASCII)
Start-Transcript -Path (Join-Path $Output 'results.log') -Force | Out-Null
try{
 foreach($taskArch in @('x86','x64')){
  $taskDirectory=Join-Path $Output $taskArch
  New-Item -ItemType Directory -Force -Path $taskDirectory | Out-Null
  $taskRunDirectory=Join-Path $taskDirectory ([Guid]::NewGuid().ToString('N'))
  New-Item -ItemType Directory -Path $taskRunDirectory | Out-Null
  $taskExe=Join-Path $taskDirectory 'RanLifeFreshProfileSqlExportTests.exe'
  $taskTest=Join-Path $taskTestRoot 'Tests\RanLifeFreshProfileSqlExportTests.cpp'
  $taskNetwork=Join-Path $SourceRoot 'Lib_Network'
  $taskCommand='call "{0}" {1} >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /D_CRT_SECURE_NO_WARNINGS /I"{2}" /I"{7}" "{3}" /Fo"{4}\RanLifeFreshProfileSqlExportTests.obj" /Fe"{5}" && "{5}" "{6}"' -f $taskVC,$taskArch,$taskNetwork,$taskTest,$taskDirectory,$taskExe,$taskRunDirectory,$Output
  & cmd /d /s /c $taskCommand
  if($LASTEXITCODE -ne 0){throw "$taskArch actual exporter behavior tests failed: $LASTEXITCODE"}
  $taskArtifact=Join-Path $taskRunDirectory 'fresh-success.sql'
  $taskSql=[IO.File]::ReadAllText($taskArtifact)
  $taskErrors=$null
  $taskAst=$taskParser.Parse((New-Object IO.StringReader($taskSql)),[ref]$taskErrors)
  if($taskErrors.Count){$taskErrors | Select-Object Line,Column,Message;throw "$taskArch generated SQL2008 syntax failed"}
  $taskCreate=@($taskAst.Batches[0].Statements | Where-Object {$_ -is [Microsoft.SqlServer.TransactSql.ScriptDom.CreateTableStatement]})
  $taskInserts=@($taskAst.Batches[0].Statements | Where-Object {$_ -is [Microsoft.SqlServer.TransactSql.ScriptDom.InsertStatement]})
  if($taskCreate.Count -ne 1 -or $taskCreate[0].Definition.ColumnDefinitions.Count -ne 52 -or $taskInserts.Count -ne 500){
   throw "$taskArch generated staging schema or row count mismatch"
  }
  foreach($taskInsert in $taskInserts){
   if($taskInsert.InsertSpecification.InsertSource.RowValues[0].ColumnValues.Count -ne 52){throw "$taskArch staged row value count mismatch"}
   $taskValues=$taskInsert.InsertSpecification.InsertSource.RowValues[0].ColumnValues
   $taskUser=[int]$taskValues[0].Value
   $taskOrdinal=$taskUser-20000
   $taskJob=[int][Math]::Floor($taskOrdinal/3)%8
   $taskExpectedMasks=@(1,64,2,128,256,4,512,8)
   if([int]$taskValues[3].Value -ne $taskExpectedMasks[$taskJob] -or
      [int]$taskValues[34].Value -ne $(if($taskJob%2 -eq 0){1}else{0}) -or
      [int]$taskValues[4].Value -ne $taskOrdinal%3 -or
      [int]$taskValues[28].Value -ne @(2,5,8)[$taskOrdinal%3]){
    throw "$taskArch actual-mask/gender/school/start-map mismatch at $taskUser"
   }
  }
  "PASS SQL2008 generated staging: 52 columns + 500 rows x52 values; $taskArtifact"
 }
 'PASS: actual production export include compiled/executed x86+x64 with fake canonical data source. No live Glogic/engine initializer or database tested.'
}finally{Stop-Transcript | Out-Null}
