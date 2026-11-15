param()
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
if($root -ne 'F:\srcuf64bit'){throw 'F-only test'}
$source=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\GLChar.cpp'),[Text.Encoding]::GetEncoding(28591))
$start=$source.IndexOf('const bool ranLifeHunterPotionOwner=');$tail='RanLife::FrameHunterPartySupport(*m_pGLGaeaServer,*this,GetTickCount());'
$end=$source.IndexOf($tail,$start)
if($start -lt 0 -or $end -lt $start){throw 'Missing actual per-actor frame services'}
$actual=$source.Substring($start,$end-$start+$tail.Length)
if($actual -notmatch '!RanLife::IsCommerceBusy\(\*this\)'){throw 'Missing committed transfer fence'}
if($actual -notmatch '!RanLife::HasHunterMobSkillPendingEffects\(\*m_pGLGaeaServer,\*this\)'){throw 'Missing delayed offense support fence'}
$output=Join-Path $root ('test-results\ActorFrameServices-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
foreach($arch in @('x86','x64')){$dir=Join-Path $output $arch;New-Item -ItemType Directory -Path $dir|Out-Null
 [IO.File]::WriteAllText((Join-Path $dir 'ActorFrameServicesActual.inc'),$actual,[Text.UTF8Encoding]::new($false))
 $cmd='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /MD /I"{2}" "{3}" /Fo"{2}\test.obj" /Fe"{2}\test.exe"' -f $vc,$arch,$dir,(Join-Path $root 'Tests\RanLifeActorFrameServicesTests.cpp')
 & cmd /d /s /c $cmd 2>&1|Tee-Object -FilePath (Join-Path $dir 'compile.log');if($LASTEXITCODE -ne 0){throw 'Frame ownership compile failed'}
 & (Join-Path $dir 'test.exe') 2>&1|Tee-Object -FilePath (Join-Path $dir 'tests.log');if($LASTEXITCODE -ne 0){throw 'Frame ownership regression failed'}
}
'Output='+$output
