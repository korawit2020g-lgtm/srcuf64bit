param(
    [string]$Stage='D:\srcuf\_Package\ชีวิตของแรน\M5.9-ModeDispatch-20261020',
    [switch]$ClientOnly
)
$ErrorActionPreference='Stop'
$taskSource='D:\srcuf64bit'
$taskBaseline='D:\srcuf\_Package\ชีวิตของแรน\M5.8.1-PlazaLayout-20261020'
$taskMSBuild='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskOverrides=Join-Path $PSScriptRoot 'RanLifeModeBuild.targets'
if(-not [IO.Path]::GetFullPath($Stage).StartsWith('D:\srcuf\_Package\ชีวิตของแรน\',[StringComparison]::OrdinalIgnoreCase) -or
    -not (Test-Path -LiteralPath "$Stage\Before")){throw 'Use a versioned, backed-up stage'}
if((Get-FileHash -LiteralPath "$taskBaseline\Server\ServerField_1.exe").Hash -ne
    '632C5313683C389D02C813EA184C27A10D0F04FA5CD83504EB39199D8776CEAD'){throw 'Expected M5.8.1 baseline'}
$taskGuardPaths=@("$taskBaseline\Server\ServerField_1.exe","$taskBaseline\Build\Lib_Client\Lib_Client.lib","$taskBaseline\Build\Lib_Network\Lib_Network.lib")
foreach($taskBin in @("$taskSource\_Bin\x64\Release","$taskSource\_Bin\Release")){
    $taskGuardPaths+=@(Get-ChildItem -LiteralPath $taskBin -File | Where-Object {$_.Extension -in '.exe','.dll'} | Select-Object -ExpandProperty FullName)
}
$taskGuards=@($taskGuardPaths | ForEach-Object {[pscustomobject]@{Path=$_;Hash=(Get-FileHash -LiteralPath $_).Hash}})
$taskGuards | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath "$Stage\QA\original-output-hashes-$(if($ClientOnly){'client'}else{'server'}).json" -Encoding UTF8
$env:_CL_='/Gm-'
try {
    if($ClientOnly){
        $taskArgs=@('/t:Build','/p:Configuration=Release','/p:Platform=Win32',"/p:SolutionDir=$taskSource\",
            "/p:RanLifeOutputRoot=$Stage\Win32","/p:ForceImportAfterCppTargets=$taskOverrides",
            '/p:PostBuildEventUseInBuild=false','/m:2','/v:quiet','/nologo','/clp:ErrorsOnly;Summary',
            "/flp:LogFile=$Stage\QA\client-build.log;Verbosity=normal")
        & $taskMSBuild "$taskSource\GameClient\GameClient.vcxproj" @taskArgs
        if($LASTEXITCODE -ne 0){throw 'Win32 client build failed'}
        # Re-confirm the task TUs after the complete dependency build. This
        # also prevents packaging a source file edited during a prior build.
        $taskClientCommon=@('/p:Configuration=Release','/p:Platform=Win32',"/p:SolutionDir=$taskSource\",
            '/p:BuildProjectReferences=false',"/p:RanLifeOutputRoot=$Stage\Win32",
            "/p:ForceImportAfterCppTargets=$taskOverrides",'/p:PostBuildEventUseInBuild=false',
            '/v:quiet','/nologo','/clp:ErrorsOnly;Summary')
        foreach($taskProject in @('Lib_Client','Lib_Network')){
            $taskFiles=if($taskProject -eq 'Lib_Client'){@('G-Logic\GLGaeaServer.cpp','G-Logic\GLCharMsg.cpp',
                'G-Logic\RanLife\RanLifePopulationField.cpp','G-Logic\RanLife\RanLifeIntegratedField.cpp','dxincommand.cpp')}
                else{@('s_CAgentServer.cpp','s_CAgentServerMsg.cpp','s_CFieldServerMsg.cpp')}
            foreach($taskFile in $taskFiles){
                $taskName=[IO.Path]::GetFileNameWithoutExtension($taskFile)
                $taskSelect=$taskClientCommon+@('/t:ClCompile',"/p:SelectedFiles=$taskFile",'/p:SelectedFilesBuildPCH=false',
                    "/flp:LogFile=$Stage\QA\client-final-$taskName.log;Verbosity=normal")
                & $taskMSBuild "$taskSource\$taskProject\$taskProject.vcxproj" @taskSelect
                if($LASTEXITCODE -ne 0){throw "Final client TU failed: $taskFile"}
            }
            $taskObjects=@(Get-ChildItem -LiteralPath "$Stage\Win32\Build\$taskProject\obj" -Filter '*.obj' -File)
            $taskInspect='call "{0}" x86 >nul && lib.exe /nologo /LIST "{1}\Win32\Build\{2}\{2}.lib"' -f $taskVC,$Stage,$taskProject
            $taskMembers=@(& cmd /d /s /c $taskInspect)
            $taskNames=@($taskMembers | Where-Object {$_ -match '\.obj$'} | ForEach-Object {[IO.Path]::GetFileName($_.Trim())})
            if($LASTEXITCODE -ne 0 -or $taskNames.Count -ne $taskObjects.Count){throw 'Client archive/object mismatch'}
            foreach($taskName in $taskNames){if(-not (Test-Path -LiteralPath "$Stage\Win32\Build\$taskProject\obj\$taskName")){throw "Missing client object: $taskName"}}
            $taskResponse="$Stage\QA\client-$taskProject-objects.rsp"
            [IO.File]::WriteAllLines($taskResponse,[string[]]@($taskObjects | ForEach-Object {'"'+$_.FullName+'"'}),[Text.Encoding]::Unicode)
            $taskArchive='call "{0}" x86 >nul && lib.exe /nologo /OUT:"{1}\Win32\Build\{2}\{2}.lib" @"{3}"' -f $taskVC,$Stage,$taskProject,$taskResponse
            & cmd /d /s /c $taskArchive 2>&1 | Tee-Object -FilePath "$Stage\QA\client-archive-$taskProject.log"
            if($LASTEXITCODE -ne 0){throw 'Final client archive failed'}
        }
        $taskRelink=$taskClientCommon+@('/t:Build',"/flp:LogFile=$Stage\QA\client-final-link.log;Verbosity=normal")
        & $taskMSBuild "$taskSource\GameClient\GameClient.vcxproj" @taskRelink
        if($LASTEXITCODE -ne 0){throw 'Final client relink failed'}
        exit 0
    }
    if(-not (Test-Path -LiteralPath "$Stage\Build\Lib_Client\Lib_Client.lib")){
        & robocopy "$taskBaseline\Build" "$Stage\Build" /E /COPY:DAT /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
        if($LASTEXITCODE -ge 8){throw 'Baseline copy failed'}
    }
    $taskCommon=@('/p:Configuration=Release','/p:Platform=x64',"/p:SolutionDir=$taskSource\",
        '/p:BuildProjectReferences=false',"/p:RanLifeOutputRoot=$Stage",
        "/p:ForceImportAfterCppTargets=$taskOverrides",'/p:PostBuildEventUseInBuild=false',
        '/v:quiet','/nologo','/clp:ErrorsOnly;Summary')
    $taskProjects=@{
        Lib_Client=@('G-Logic\GLGaeaServer.cpp','G-Logic\GLCharMsg.cpp','G-Logic\RanLife\RanLifePopulationField.cpp',
            'G-Logic\RanLife\RanLifeIntegratedField.cpp','dxincommand.cpp')
        Lib_Network=@('s_CAgentServer.cpp','s_CAgentServerMsg.cpp','s_CFieldServerMsg.cpp')
    }
    foreach($taskProject in @('Lib_Client','Lib_Network')){
        foreach($taskFile in $taskProjects[$taskProject]){
            $taskName=[IO.Path]::GetFileNameWithoutExtension($taskFile)
            $taskArgs=$taskCommon+@('/t:ClCompile',"/p:SelectedFiles=$taskFile",'/p:SelectedFilesBuildPCH=false',
                "/flp:LogFile=$Stage\QA\compile-$taskName.log;Verbosity=normal")
            & $taskMSBuild "$taskSource\$taskProject\$taskProject.vcxproj" @taskArgs
            if($LASTEXITCODE -ne 0){throw "Compile failed: $taskProject/$taskFile"}
        }
        $taskList='call "{0}" x64 >nul && lib.exe /nologo /LIST "{1}\Build\{2}\{2}.lib"' -f $taskVC,$taskBaseline,$taskProject
        $taskMembers=@(& cmd /d /s /c $taskList)
        if($LASTEXITCODE -ne 0){throw 'Archive inspect failed'}
        $taskNames=@($taskMembers | Where-Object {$_ -match '\.obj$'} | ForEach-Object {[IO.Path]::GetFileName($_.Trim())})
        $taskObjects=@(Get-ChildItem -LiteralPath "$Stage\Build\$taskProject\obj" -File -Filter '*.obj')
        if($taskNames.Count -ne $taskObjects.Count){throw "Archive object count differs: $taskProject"}
        foreach($taskName in $taskNames){if(-not (Test-Path -LiteralPath "$Stage\Build\$taskProject\obj\$taskName")){throw "Missing $taskName"}}
        $taskResponse="$Stage\QA\$taskProject-objects.rsp"
        [IO.File]::WriteAllLines($taskResponse,[string[]]@($taskObjects | ForEach-Object {'"'+$_.FullName+'"'}),[Text.Encoding]::Unicode)
        $taskArchive='call "{0}" x64 >nul && lib.exe /nologo /OUT:"{1}\Build\{2}\{2}.lib" @"{3}"' -f $taskVC,$Stage,$taskProject,$taskResponse
        & cmd /d /s /c $taskArchive 2>&1 | Tee-Object -FilePath "$Stage\QA\archive-$taskProject.log"
        if($LASTEXITCODE -ne 0){throw "Archive failed: $taskProject"}
    }
    foreach($taskProject in @('ServerAgent','ServerField')){
        $taskArgs=$taskCommon+@('/t:Build',"/flp:LogFile=$Stage\QA\$taskProject-build.log;Verbosity=normal")
        & $taskMSBuild "$taskSource\$taskProject\$taskProject.vcxproj" @taskArgs
        if($LASTEXITCODE -ne 0){throw "Link/build failed: $taskProject"}
    }
} finally {
    foreach($taskOld in $taskGuards){if((Get-FileHash -LiteralPath $taskOld.Path).Hash -ne $taskOld.Hash){throw "Original output changed: $($taskOld.Path)"}}
}
