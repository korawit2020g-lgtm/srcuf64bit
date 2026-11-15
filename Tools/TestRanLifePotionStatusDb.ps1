param([string]$Output='F:\srcuf64bit\test-results\PotionStatusDb',[ValidateSet('x86','x64','both')][string]$Architecture='both')
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($root).TrimEnd('\') -ne 'F:\srcuf64bit' -or -not [IO.Path]::GetFullPath($Output).StartsWith('F:\srcuf64bit\',[StringComparison]::OrdinalIgnoreCase)){throw 'F-only output required'}
$native=[IO.File]::ReadAllText((Join-Path $root 'Lib_Network\s_COdbcGameChaCreate.cpp'))
$starter=[IO.File]::ReadAllText((Join-Path $root 'Lib_Network\RanLifeStarterPotionDb.inl'))
$status=[IO.File]::ReadAllText((Join-Path $root 'Lib_Network\RanLifePotionStatusDb.inl'))
$header=[IO.File]::ReadAllText((Join-Path $root 'Lib_Network\s_COdbcManager.h'))
function Block([string]$text,[string]$marker){
 $start=$text.IndexOf($marker,[StringComparison]::Ordinal);if($start -lt 0){throw "Missing $marker"};$open=$text.IndexOf('{',$start);$depth=0
 for($i=$open;$i -lt $text.Length;++$i){if($text[$i] -eq '{'){++$depth}elseif($text[$i] -eq '}'){--$depth;if(!$depth){return $text.Substring($start,$i-$start+1)}}}
 throw "Unclosed $marker"
}
$leaseHelpers=(Block $native 'static bool RanLifeSqlSuccess')+"`r`n"+(Block $native 'static bool RanLifeLeaseTokenValid')
$argumentsHelper='namespace {'+(Block $starter 'bool RanLifeStarterPotionArguments')+'}'
if([regex]::Matches($native,'#include "RanLifePotionStatusDb.inl"').Count -ne 1 -or
 $native.IndexOf('#include "RanLifePotionStatusDb.inl"') -lt $native.IndexOf('#include "RanLifeStarterPotionDb.inl"')){throw 'Status include must follow actual StarterDb arguments exactly once'}
if($header -notmatch 'bool QueryRanLifeStarterPotionState\( DWORD user, DWORD cha, DWORD fieldID,\s*DWORD channel, const char\* lease, int& result \);'){throw 'Native declaration missing'}
if($status -match '\b(INSERT|UPDATE|DELETE|MERGE|EXEC|NOLOCK)\b'){throw 'Status may only read rows with normal isolation'}
foreach($gate in @('R.Enabled=1 AND R.LifecycleState=2','R.DesiredMode=1 AND R.DesiredActive=1 AND R.DesiredRevision>0',
 'R.DesiredFieldServerID=%u AND R.DesiredChannel=%u','R.LeaseFieldServerID=%u AND R.LeaseToken=CONVERT(uniqueidentifier,?)',
 'C.UserNum=R.UserNum AND C.ChaNum=R.ChaNum AND C.ChaDeleted=0','KitVersion=1 AND State=2','KitVersion=1 AND State=1',
 'SQL_ATTR_QUERY_TIMEOUT,(SQLPOINTER)15,0','SQLBindParameter(statement,1,SQL_PARAM_INPUT,SQL_C_CHAR,SQL_VARCHAR')){if(!$status.Contains($gate)){throw "Missing read-only ownership/ODBC contract $gate"}}
New-Item -ItemType Directory -Force -Path $Output|Out-Null
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$project=[xml][IO.File]::ReadAllText((Join-Path $root 'Lib_Client\Lib_Client.vcxproj'))
$ns=[Xml.XmlNamespaceManager]::new($project.NameTable);$ns.AddNamespace('p','http://schemas.microsoft.com/developer/msbuild/2003')
$includes=$project.SelectNodes('//p:ItemDefinitionGroup/p:ClCompile/p:AdditionalIncludeDirectories',$ns)[0].InnerText
$sdk='C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0'
$arguments=@('shared','um','ucrt','winrt')|ForEach-Object{'/I"'+(Join-Path $sdk $_)+'"'}
foreach($include in $includes.Split(';')){if($include -and $include -notmatch '%\('){$arguments+='/I"'+[IO.Path]::GetFullPath((Join-Path (Join-Path $root 'Lib_Client') $include)).TrimEnd('\')+'"'}}
$probe='#include "'+(Join-Path $root 'Lib_Network\stdafx.h').Replace('\','/')+'"'+"`r`n"+
 '#include "'+(Join-Path $root 'Lib_Network\s_COdbcManager.h').Replace('\','/')+'"'+"`r`n"+
 "#ifdef _WIN64`r`ntypedef SQLLEN RANLIFE_SQLLEN;`r`n#else`r`ntypedef SQLINTEGER RANLIFE_SQLLEN;`r`n#endif`r`n"+
 $leaseHelpers+"`r`n"+$argumentsHelper+"`r`n"+'#include "'+(Join-Path $root 'Lib_Network\RanLifePotionStatusDb.inl').Replace('\','/')+'"'+"`r`n"
$parserPath='C:\Windows\assembly\GAC_MSIL\Microsoft.SqlServer.Management.SqlParser\10.0.0.0__89845dcd8080cc91\Microsoft.SqlServer.Management.SqlParser.dll'
[void][Reflection.Assembly]::LoadFrom($parserPath)
$targets=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
foreach($arch in $targets){
 $dir=Join-Path $Output $arch;New-Item -ItemType Directory -Force -Path $dir|Out-Null
 [IO.File]::WriteAllText((Join-Path $dir 'PotionStatusLeaseValidator.inc'),$leaseHelpers,[Text.UTF8Encoding]::new($false))
 [IO.File]::WriteAllText((Join-Path $dir 'PotionStatusArguments.inc'),$argumentsHelper,[Text.UTF8Encoding]::new($false))
 $test=Join-Path $root 'Tests\RanLifePotionStatusDbTests.cpp';$exe=Join-Path $dir 'test.exe';$obj=Join-Path $dir 'test.obj';$query=Join-Path $dir 'query.sql'
 $command='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /MT /I"{2}" "{3}" /Fo"{4}" /Fe"{5}" && "{5}" "{6}"' -f $vc,$arch,$dir,$test,$obj,$exe,$query
 & cmd /d /s /c $command 2>&1|Tee-Object -FilePath (Join-Path $dir 'adapter.log');if($LASTEXITCODE){throw "Adapter failed $arch"}
 $sql=[IO.File]::ReadAllText($query).Replace('CONVERT(uniqueidentifier,?)',"CONVERT(uniqueidentifier,'12345678-1234-abcd-9876-1234567890AB')")
 foreach($version in @([Microsoft.SqlServer.Management.SqlParser.Common.TransactSqlVersion]::Version105,[Microsoft.SqlServer.Management.SqlParser.Common.TransactSqlVersion]::Version110)){
  $options=[Microsoft.SqlServer.Management.SqlParser.Parser.ParseOptions]::new();$options.TransactSqlVersion=$version;$options.CompatibilityLevel=[Microsoft.SqlServer.Management.SqlParser.Common.DatabaseCompatibilityLevel]::Version100
  $parsed=[Microsoft.SqlServer.Management.SqlParser.Parser.Parser]::Parse($sql,$options)
  if(@($parsed.Errors|Where-Object{-not $_.IsWarning}).Count){$parsed.Errors|Format-List *;throw "SQL syntax failed $version"}
  $bad=[Microsoft.SqlServer.Management.SqlParser.Parser.Parser]::Parse('SELECT * FROM WHERE;',$options)
  if(!@($bad.Errors|Where-Object{-not $_.IsWarning}).Count){throw 'Parser negative control failed'}
  "PASS SQL parser $version / compatibility100 / actual formatted read-only query: $arch"
 }
 $probeFile=Join-Path $dir 'PotionStatusNativeProbe.cpp';[IO.File]::WriteAllText($probeFile,$probe,[Text.UTF8Encoding]::new($false));$nativeObj=Join-Path $dir 'native.obj'
 $command='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /c /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS {2} "{3}" /Fo"{4}"' -f $vc,$arch,($arguments -join ' '),$probeFile,$nativeObj
 & cmd /d /s /c $command 2>&1|Tee-Object -FilePath (Join-Path $dir 'native.log');if($LASTEXITCODE){throw "Native compile failed $arch"}
 "PASS native ODBC header/status adapter /c only: $arch"
}
'PASS readonly source/bound GUID/15s timeout/include-order contracts. No database/server/migration or native EXE execution.'
'Output: '+$Output
