param([ValidateSet('both','x86','x64')][string]$Architecture='both')
$ErrorActionPreference='Stop';Set-StrictMode -Version Latest
$taskRoot=Split-Path -Parent $PSScriptRoot;if([IO.Path]::GetFullPath($taskRoot).TrimEnd('\') -ne 'F:\srcuf64bit'){throw 'F-only tests'}
$taskOutput=Join-Path $taskRoot ('test-results\MobTargets-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
function Extract([string]$Source,[string]$Marker){$taskAt=$Source.IndexOf($Marker,[StringComparison]::Ordinal);if($taskAt -lt 0){throw ('Missing '+$Marker)};$taskOpen=$Source.IndexOf('{',$taskAt);$taskDepth=0;for($taskN=$taskOpen;$taskN -lt $Source.Length;++$taskN){if($Source[$taskN] -eq '{'){++$taskDepth}elseif($Source[$taskN] -eq '}'){--$taskDepth;if(!$taskDepth){return $Source.Substring($taskAt,$taskN-$taskAt+1)}}};throw 'Unclosed function'}
function Enum([string]$Source,[string]$Name){$taskM=[regex]::Match($Source,('\benum\s+'+$Name+'\s*\{[^}]*\}\s*;'));if(!$taskM.Success){throw ('Missing enum '+$Name)};return [regex]::Replace($taskM.Value,'//[^\r\n]*','')}
$taskChars=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLCharDefine.h'))
$taskEngine=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Engine\G-Logic\GLDefine.h'))
$taskCap=[regex]::Match($taskEngine,'\bEMTARGET_NET\s*=\s*(\d+)');if(!$taskCap.Success){throw 'Missing native wire cap'}
$taskEnums=(Enum $taskChars 'EMIMPACT_TAR')+"`r`n"+(Enum $taskChars 'EMIMPACT_REALM')+"`r`n"+(Enum $taskChars 'EMIMPACT_SIDE')+"`r`n"+(Enum $taskEngine 'EMCROW')+"`r`nconst unsigned short EMTARGET_NET="+$taskCap.Groups[1].Value+";`r`n"
$taskSkill=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeSkillField.inl'))
$taskHunt=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeHuntField.cpp'))
$taskNativeRange=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLCharSkillMsg.cpp'))
$taskAdapterPath=Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeMobTargetsField.inl';$taskAdapter=[IO.File]::ReadAllText($taskAdapterPath)
$taskAdapter=[regex]::Replace($taskAdapter,'(?m)^#include[^\r\n]*\r?\n','')
$taskProject=[xml][IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\Lib_Client.vcxproj'));$taskNs=[Xml.XmlNamespaceManager]::new($taskProject.NameTable);$taskNs.AddNamespace('p','http://schemas.microsoft.com/developer/msbuild/2003')
$taskIncludes=$taskProject.SelectNodes('//p:ItemDefinitionGroup/p:ClCompile/p:AdditionalIncludeDirectories',$taskNs)[0].InnerText
$taskSdk='C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0';$taskArguments=@('shared','um','ucrt','winrt')|ForEach-Object{'/I"'+(Join-Path $taskSdk $_)+'"'}
foreach($taskInclude in $taskIncludes.Split(';')){if($taskInclude -and $taskInclude -notmatch '%\('){$taskArguments+='/I"'+[IO.Path]::GetFullPath((Join-Path (Join-Path $taskRoot 'Lib_Client') $taskInclude)).TrimEnd('\')+'"'}}
$taskNative='#include "'+(Join-Path $taskRoot 'Lib_Client\stdafx.h').Replace('\','/')+'"'+"`r`n"+'#include "'+(Join-Path $taskRoot 'Lib_Client\G-Logic\GLGaeaServer.h').Replace('\','/')+'"'+"`r`n"+
    '#include "'+(Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeHunterBuildField.h').Replace('\','/')+'"'+"`r`n"+
    '#include "'+(Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeSkillMetadata.h').Replace('\','/')+'"'+"`r`n"+
    '#include "'+(Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeSkillField.inl').Replace('\','/')+'"'+"`r`n"+
    '#include "'+$taskAdapterPath.Replace('\','/')+'"'+"`r`n"
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat';$taskTargets=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
foreach($taskArch in $taskTargets){
 $taskDir=Join-Path $taskOutput $taskArch;New-Item -ItemType Directory -Path $taskDir|Out-Null
 [IO.File]::WriteAllText((Join-Path $taskDir 'MobNativeEnums.inc'),$taskEnums,[Text.Encoding]::UTF8)
 [IO.File]::WriteAllText((Join-Path $taskDir 'MobNativeRangeUnderTest.inc'),(Extract $taskNativeRange 'bool GLChar::IsSkillTargetInRange ('),[Text.Encoding]::UTF8)
 [IO.File]::WriteAllText((Join-Path $taskDir 'MobRangeBridgeUnderTest.inc'),(Extract $taskHunt 'bool GLChar::IsRanLifeSupportTargetInRange('),[Text.Encoding]::UTF8)
 [IO.File]::WriteAllText((Join-Path $taskDir 'MobPreparePrimaryUnderTest.inc'),(Extract $taskSkill 'inline bool PrepareSkillRequest('),[Text.Encoding]::UTF8)
 [IO.File]::WriteAllText((Join-Path $taskDir 'MobTargetsUnderTest.inc'),$taskAdapter,[Text.Encoding]::UTF8)
 $taskExe=Join-Path $taskDir 'MobTargetsTests.exe';$taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /wd4238 /MT /I"{2}" "{3}" /Fo"{4}" /Fe"{5}"' -f $taskVc,$taskArch,$taskDir,(Join-Path $taskRoot 'Tests\RanLifeMobTargetsTests.cpp'),(Join-Path $taskDir 'tests.obj'),$taskExe
 $taskCompile=& $env:ComSpec /d /s /c $taskCommand 2>&1;$taskExit=$LASTEXITCODE;$taskCompile|Set-Content -LiteralPath (Join-Path $taskDir 'compile.log') -Encoding utf8;$taskCompile|ForEach-Object{Write-Output $_};if($taskExit -ne 0){throw ('Mob target fixture compile failed '+$taskArch)}
 $taskResult=& $taskExe 2>&1;$taskExit=$LASTEXITCODE;$taskResult|Set-Content -LiteralPath (Join-Path $taskDir 'tests.log') -Encoding utf8;$taskResult|ForEach-Object{Write-Output $_};if($taskExit -ne 0){throw ('Mob target tests failed '+$taskArch)}
 $taskNativePath=Join-Path $taskDir 'MobTargetsNativeProbe.cpp';[IO.File]::WriteAllText($taskNativePath,$taskNative,[Text.Encoding]::UTF8)
 $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /c /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS {2} "{3}" /Fo"{4}"' -f $taskVc,$taskArch,($taskArguments -join ' '),$taskNativePath,(Join-Path $taskDir 'NativeProbe.obj')
 $taskCompile=& $env:ComSpec /d /s /c $taskCommand 2>&1;$taskExit=$LASTEXITCODE;$taskCompile|Set-Content -LiteralPath (Join-Path $taskDir 'native-compile.log') -Encoding utf8;$taskCompile|ForEach-Object{Write-Output $_};if($taskExit -ne 0){throw ('Native mob target compile failed '+$taskArch)}
 'PASS actual native mob target builder /c '+$taskArch
}
'Source SHA256='+(Get-FileHash -LiteralPath $taskAdapterPath).Hash
'Scope: actual builder/native range/request bridge with fake world; actual full native header compile; no game/server/SQL execution.'
'Output='+$taskOutput
