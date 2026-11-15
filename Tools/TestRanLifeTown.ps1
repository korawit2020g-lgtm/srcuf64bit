param([string]$Output='D:\srcuf\_Build\RanLife-Town-Tests')
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$source=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp'))
$start=$source.IndexOf('    bool ResolveTownSpawn(')
$finish=$source.IndexOf('    void StatusTown(',$start)
if($start -lt 0 -or $finish -le $start){throw 'Production town resolver not found'}
New-Item -ItemType Directory -Force -Path $Output | Out-Null
[IO.File]::WriteAllText((Join-Path $Output 'RanLifeTownSpawnUnderTest.inc'),
    "namespace RanLife {`n"+$source.Substring($start,$finish-$start)+"`n}",[Text.Encoding]::UTF8)
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$test=Join-Path $root 'Tests\RanLifeTownTests.cpp'
$exe=Join-Path $Output 'RanLifeTownTests.exe'
$command='call "{0}" x64 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{1}" "{2}" /Fo"{1}\RanLifeTownTests.obj" /Fe"{3}" && "{3}"' -f $vc,$Output,$test,$exe
& cmd /d /s /c $command
if($LASTEXITCODE -ne 0){throw "Town regression failed: $LASTEXITCODE"}
$functions=$source.Substring($source.IndexOf('    void MaintainActor ('),
    $source.IndexOf('BOOL RanLifePrepareStarterEquipment')-$source.IndexOf('    void MaintainActor ('))
$role=$functions.IndexOf('if (townRole != RanLife::TOWN_HUNTER)')
$market=$functions.IndexOf('if (MaintainPrivateMarket(field, actor, state, now))')
if($role -lt 0 -or $market -lt $role){throw 'Town roles must branch before generic market/economy'}
if($functions.IndexOf('townRole == RanLife::TOWN_AFK',$role) -lt $role -or
   $functions.IndexOf('actor.MsgReqStartAFK((NET_MSG_GENERIC*)&start)',$role) -lt $role){
    throw 'Town AFK actors must start the canonical AFK state in their role branch'
}
$server=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\GLGaeaServer.cpp'))
$create=$server.IndexOf('BOOL GLGaeaServer::CreateRanLifePersistentAI (')
$drop=$server.IndexOf('BOOL GLGaeaServer::DespawnServerAI (',$create)
$resolver=$server.IndexOf('RanLife::ResolveTownSpawn(')
if($resolver -lt $create -or $resolver -gt $drop){throw 'Town placement must remain inside persistent AI creation'}
foreach($file in @('GLGaeaServer.cpp','RanLife\RanLifeField.cpp','RanLife\RanLifeHuntField.cpp',
    'RanLife\RanLifePopulationField.cpp','RanLife\RanLifeIntegratedField.cpp',
    'RanLife\RanLifeTown.h','RanLife\RanLifeTownField.h')){
    $relative='Lib_Client\G-Logic\'+$file
    if((Get-FileHash -LiteralPath (Join-Path $root $relative)).Hash -ne
       (Get-FileHash -LiteralPath (Join-Path 'D:\srcuf64bit' $relative)).Hash){throw "Mirror differs: $relative"}
}
'Town ownership/mode-order and seven production mirror checks: PASS'
