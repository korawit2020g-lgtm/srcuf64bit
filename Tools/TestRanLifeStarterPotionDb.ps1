param([string]$Output='F:\srcuf64bit\test-results\StarterPotionDb',[ValidateSet('x86','x64','both')][string]$Architecture='both')
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($root).TrimEnd('\') -ne 'F:\srcuf64bit' -or
   -not [IO.Path]::GetFullPath($Output).StartsWith('F:\srcuf64bit\',[StringComparison]::OrdinalIgnoreCase)){throw 'F-only test output required'}
$sql=[IO.File]::ReadAllText((Join-Path $root 'SQL\RanLife-StarterPotion12h-20261025.sql'))
$adapter=[IO.File]::ReadAllText((Join-Path $root 'Lib_Network\RanLifeStarterPotionDb.inl'))
$native=[IO.File]::ReadAllText((Join-Path $root 'Lib_Network\s_COdbcGameChaCreate.cpp'))
$header=[IO.File]::ReadAllText((Join-Path $root 'Lib_Network\s_COdbcManager.h'))
$checks=0
function Require([bool]$condition,[string]$message){
    $script:checks++;if(-not $condition){throw $message}
}
function Source-Block([string]$marker){
    $at=$native.IndexOf($marker,[StringComparison]::Ordinal)
    if($at -lt 0){throw "Native block missing: $marker"}
    $open=$native.IndexOf('{',$at,[StringComparison]::Ordinal);$depth=0
    for($n=$open;$n -lt $native.Length;++$n){
        if($native[$n] -eq '{'){++$depth}
        elseif($native[$n] -eq '}'){--$depth;if($depth -eq 0){return $native.Substring($at,$n-$at+1)}}
    }
    throw "Unclosed native block: $marker"
}
$leaseHelpers=(Source-Block 'static bool RanLifeSqlSuccess')+"`r`n"+(Source-Block 'static bool RanLifeLeaseTokenValid')
Require ([regex]::Matches($native,'#include "RanLifeStarterPotionDb.inl"').Count -eq 1) 'DB adapter must be included exactly once'
Require ($native.IndexOf('#include "RanLifeStarterPotionDb.inl"') -gt $native.IndexOf('static bool RanLifeLeaseTokenValid')) 'DB adapter must follow actual native helpers'
Require ($header -match 'bool ClaimRanLifeStarterPotion\( DWORD user, DWORD cha, DWORD fieldID,\s*DWORD channel, const char\* lease, int& result \);') 'Claim native declaration changed'
Require ($header -match 'bool FinishRanLifeStarterPotion\( DWORD user, DWORD cha, DWORD fieldID,\s*DWORD channel, const char\* lease, int& result \);') 'Finish native declaration changed'
Require ($adapter -match 'SQLBindParameter\(statement,1,SQL_PARAM_INPUT,SQL_C_CHAR,SQL_VARCHAR') 'GUID must be a bound parameter'
Require ($adapter -match 'CONVERT\(uniqueidentifier,\?\)') 'Bound token conversion is required'
Require ($adapter -notmatch '\b(Print|printf)\(') 'Adapter must not log bound ownership tokens or spam SQL failures'
Require ($sql -match "DB_NAME\(\)<>N'RanGame1'") 'Selected game database guard missing'
Require ($sql -match 'PRIMARY KEY CLUSTERED\(UserNum\)') 'Durable once-only key must be UserNum'
Require ($sql -match 'UserNum BETWEEN 20050 AND 20499 AND ChaNum=UserNum AND KitVersion=1') 'Journal must exclude real players and nonhunter roles'
Require ($sql -notmatch '(?im)^\s*(DELETE|TRUNCATE|DROP|ALTER)\b') 'Migration must not remove/reset/alter preexisting data'
Require ($sql -match 'State=1 AND CompletedAt IS NULL' -and $sql -match 'State=2 AND CompletedAt IS NOT NULL') 'Monotonic state consistency constraint missing'
$procedures=[regex]::Matches($sql,"(?s)EXEC\(N'((?:[^']|'')*)'\);")
Require ($procedures.Count -eq 2) 'Expected exactly two escaped CREATE PROCEDURE bodies'
foreach($entry in $procedures){
    $body=$entry.Groups[1].Value.Replace("''","'")
    Require ($body -match '^CREATE PROCEDURE dbo\.sp_(Claim|Finish)RanLifeStarterPotion') 'Unexpected procedure body'
    Require ($body -match '@LeaseToken uniqueidentifier,@Result int OUTPUT') 'Native procedure parameter contract changed'
    Require ($body -match '@@TRANCOUNT<>0' -and $body -match 'SET IMPLICIT_TRANSACTIONS OFF') 'Procedure must reject nested caller transaction and bound its own transaction'
    Require ($body -match '(?s)FROM dbo\.RanLifeAI AS R WITH\(UPDLOCK,HOLDLOCK,ROWLOCK\).*?FROM dbo\.RanLifeStarterPotionGrant WITH\(UPDLOCK,HOLDLOCK,ROWLOCK\)') 'Claim/finish lock order must be exact AI row then journal PK'
    foreach($gate in @('R.UserNum=@UserNum AND R.ChaNum=@ChaNum','R.Enabled=1 AND R.LifecycleState=2',
      'R.DesiredMode=1 AND R.DesiredActive=1 AND R.DesiredRevision>0',
      'R.DesiredFieldServerID=@FieldServerID AND R.DesiredChannel=@Channel',
      'R.LeaseFieldServerID=@FieldServerID AND R.LeaseToken=@LeaseToken AND R.LeaseUntil>=GETDATE()',
      'C.ChaNum=@ChaNum AND C.UserNum=@UserNum AND C.ChaDeleted=0')){
        Require ($body.Contains($gate)) "Required ownership/intent gate missing: $gate"
    }
    Require ($body -notmatch '(?i)(UPDATE|INSERT INTO|DELETE FROM)\s+dbo\.(RanLifeAI|ChaInfo|UserInfo|UserInven)\b') 'Starter procedures must not mutate player/AI ownership or character data'
    Require ($body -match 'BEGIN CATCH.*' -and $body -match 'SET @Result=-1') 'Errors must fail closed'
    if($body -match 'sp_Claim'){
        Require ($body -match 'CASE WHEN @State=2 THEN 0 ELSE 2 END') 'Existing pending claim must never permit another gift'
        $old=$body.Replace('CASE WHEN @State=2 THEN 0 ELSE 2 END','CASE WHEN @State=2 THEN 0 ELSE 1 END')
        Require ($old -notmatch 'CASE WHEN @State=2 THEN 0 ELSE 2 END') 'Pending-regrant negative control is invalid'
        Require ($body -match '(?s)INSERT INTO dbo\.RanLifeStarterPotionGrant.*?VALUES\(@UserNum,@ChaNum,1,1,@Revision,@LeaseToken,@FieldServerID,@Channel,GETDATE\(\),NULL\);\s*COMMIT TRANSACTION;\s*SET @Result=1;') 'Permission must be returned only after a durable new journal insert'
    }else{
        Require ($body -match 'DesiredRevision=@Revision AND LeaseToken=@LeaseToken') 'Finish must bind the exact claim revision+lease'
        Require ($body -match 'IF @State=2 BEGIN COMMIT TRANSACTION; SET @Result=1; RETURN; END;') 'Exact completed finish replay must be idempotent'
        Require ($body -match 'UPDATE dbo.RanLifeStarterPotionGrant SET State=2,CompletedAt=GETDATE\(\)') 'Finish may only advance the durable journal'
    }
}
"Starter potion SQL/source static contracts: PASS $checks (no SQL execution)"
New-Item -ItemType Directory -Force -Path $Output|Out-Null
$parserPath='C:\Windows\assembly\GAC_MSIL\Microsoft.SqlServer.Management.SqlParser\10.0.0.0__89845dcd8080cc91\Microsoft.SqlServer.Management.SqlParser.dll'
if(-not (Test-Path -LiteralPath $parserPath)){throw 'Installed SQL Server syntax parser is required for this migration test'}
[void][Reflection.Assembly]::LoadFrom($parserPath)
$parseBodies=@($sql)+@($procedures|ForEach-Object{$_.Groups[1].Value.Replace("''","'")})
$parseMessages=@()
foreach($version in @([Microsoft.SqlServer.Management.SqlParser.Common.TransactSqlVersion]::Version105,
                      [Microsoft.SqlServer.Management.SqlParser.Common.TransactSqlVersion]::Version110)){
    $options=[Microsoft.SqlServer.Management.SqlParser.Parser.ParseOptions]::new()
    $options.TransactSqlVersion=$version
    $options.CompatibilityLevel=[Microsoft.SqlServer.Management.SqlParser.Common.DatabaseCompatibilityLevel]::Version100
    for($n=0;$n -lt $parseBodies.Count;++$n){
        $parsed=[Microsoft.SqlServer.Management.SqlParser.Parser.Parser]::Parse($parseBodies[$n],$options)
        $errors=@($parsed.Errors|Where-Object{-not $_.IsWarning})
        if($errors.Count){$errors|Format-List *;throw "SQL syntax failed: $version body$n"}
        $parseMessages+="PASS installed SQL Server parser $version compatibility100 body$n (outer migration or unescaped CREATE PROCEDURE)"
    }
    $invalid=[Microsoft.SqlServer.Management.SqlParser.Parser.Parser]::Parse('SELECT * FROM WHERE;',$options)
    if(@($invalid.Errors|Where-Object{-not $_.IsWarning}).Count -eq 0){throw 'SQL parser negative control did not reject malformed SQL'}
}
$parseMessages|Tee-Object -FilePath (Join-Path $Output 'sql-parse.log')
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$project=[xml][IO.File]::ReadAllText((Join-Path $root 'Lib_Client\Lib_Client.vcxproj'))
$ns=[Xml.XmlNamespaceManager]::new($project.NameTable);$ns.AddNamespace('p','http://schemas.microsoft.com/developer/msbuild/2003')
$include=$project.SelectNodes('//p:ItemDefinitionGroup/p:ClCompile/p:AdditionalIncludeDirectories',$ns)[0].InnerText
$sdk='C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0'
$arguments=@('shared','um','ucrt','winrt')|ForEach-Object{'/I"'+(Join-Path $sdk $_)+'"'}
foreach($path in $include.Split(';')){
    if($path -and $path -notmatch '%\('){$arguments+='/I"'+[IO.Path]::GetFullPath((Join-Path (Join-Path $root 'Lib_Client') $path)).TrimEnd('\')+'"'}
}
$probe='#include "'+(Join-Path $root 'Lib_Network\stdafx.h').Replace('\','/')+'"'+"`r`n"+
    '#include "'+(Join-Path $root 'Lib_Network\s_COdbcManager.h').Replace('\','/')+'"'+"`r`n"+
    "#ifdef _WIN64`r`ntypedef SQLLEN RANLIFE_SQLLEN;`r`n#else`r`ntypedef SQLINTEGER RANLIFE_SQLLEN;`r`n#endif`r`n"+
    $leaseHelpers+"`r`n"+'#include "'+(Join-Path $root 'Lib_Network\RanLifeStarterPotionDb.inl').Replace('\','/')+'"'+"`r`n"
$targets=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
foreach($arch in $targets){
    $dir=Join-Path $Output $arch;New-Item -ItemType Directory -Force -Path $dir|Out-Null
    [IO.File]::WriteAllText((Join-Path $dir 'StarterPotionLeaseValidator.inc'),$leaseHelpers,[Text.Encoding]::UTF8)
    $test=Join-Path $root 'Tests\RanLifeStarterPotionDbTests.cpp'
    $obj=Join-Path $dir 'RanLifeStarterPotionDbTests.obj';$exe=Join-Path $dir 'RanLifeStarterPotionDbTests.exe'
    $command='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /MT /I"{2}" "{3}" /Fo"{4}" /Fe"{5}" && "{5}"' -f $vc,$arch,$dir,$test,$obj,$exe
    & $env:ComSpec /d /s /c $command 2>&1|Tee-Object -FilePath (Join-Path $dir 'adapter.log')
    if($LASTEXITCODE -ne 0){throw "Native DB adapter test failed: $arch"}
    $probeFile=Join-Path $dir 'StarterPotionNativeProbe.cpp'
    [IO.File]::WriteAllText($probeFile,$probe,[Text.Encoding]::UTF8)
    $nativeObj=Join-Path $dir 'StarterPotionNativeProbe.obj'
    $command='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /c /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS {2} "{3}" /Fo"{4}"' -f $vc,$arch,($arguments -join ' '),$probeFile,$nativeObj
    & $env:ComSpec /d /s /c $command 2>&1|Tee-Object -FilePath (Join-Path $dir 'native-compile.log')
    if($LASTEXITCODE -ne 0){throw "Actual native DB API compile failed: $arch"}
    "PASS actual native ODBC headers+adapter /c only: $arch"
}
'Scope: actual adapter and production GUID validator with mocked ODBC query/failure boundaries; actual native API/header compile only; SQL static contracts plus installed SQL Server105/110 syntax parser on outer migration and both unescaped procedure bodies. No database, server, native grant or migration was executed.'
