#requires -Version 5.1
<# Offline source regression entry point. No deployment, server or database use.
 Exit 0 = requested tests/parity pass; 1 = test/compile failure; 2 = setup error.
 All generated includes, binaries and logs stay in a fresh run directory.
#>
[CmdletBinding()]
param(
    [string]$SourceRoot = '',
    [ValidateSet('both','x86','x64')][string]$Architecture = 'both',
    [string]$OutputRoot = '',
    [string]$VcVarsAll = '',
    [string]$ToolsetVersion = '',
    [string]$GameDataRoot = ''
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$taskStarted = [DateTime]::UtcNow
$taskResults = New-Object 'System.Collections.Generic.List[object]'
$taskRun = $null
$taskSummaryFile = $null
$taskSetupError = $null
$taskToolchain = $null
$taskInputs = @{}
$taskExit = 2
$taskArmorSummaryFile = $null

function Get-InstalledCompiler {
    param([xml]$Project)
    $taskNs = New-Object Xml.XmlNamespaceManager($Project.NameTable)
    $taskNs.AddNamespace('p','http://schemas.microsoft.com/developer/msbuild/2003')
    $taskPlatforms = @($Project.SelectNodes('//p:PlatformToolset',$taskNs) | ForEach-Object { $_.InnerText } | Select-Object -Unique)
    if ($taskPlatforms.Count -ne 1) { throw 'Lib_Client must declare one consistent PlatformToolset; use the project toolchain before running tests.' }
    $taskVc = $VcVarsAll
    $taskInstall = ''
    if (-not $taskVc) {
        $taskVsWhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
        if (-not (Test-Path -LiteralPath $taskVsWhere -PathType Leaf)) {
            throw 'vswhere.exe was not found. Install Visual C++ tools or pass -VcVarsAll explicitly.'
        }
        $taskInstall = (& $taskVsWhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath | Select-Object -First 1)
        if ($LASTEXITCODE -ne 0 -or -not $taskInstall) { throw 'No installed Visual C++ x86/x64 toolchain was found.' }
        $taskVc = Join-Path $taskInstall 'VC\Auxiliary\Build\vcvarsall.bat'
    }
    $taskVc = [IO.Path]::GetFullPath($taskVc)
    if (-not (Test-Path -LiteralPath $taskVc -PathType Leaf)) { throw ('Compiler environment script not found: ' + $taskVc) }
    $taskVcRoot = [IO.Path]::GetFullPath((Join-Path (Split-Path -Parent $taskVc) '..\..'))
    if (-not $taskInstall) { $taskInstall = Split-Path -Parent $taskVcRoot }
    $taskInstalled = @(Get-ChildItem -LiteralPath (Join-Path $taskVcRoot 'Tools\MSVC') -Directory | Where-Object { $_.Name -match '^\d+\.\d+\.\d+$' })
    $taskVersion = $ToolsetVersion
    if (-not $taskVersion) {
        if ($taskPlatforms[0] -notmatch '^v(\d{2})(\d)$') { throw 'The project toolset cannot be mapped safely; pass -ToolsetVersion explicitly.' }
        $taskPrefix = $Matches[1] + '.' + $Matches[2]
        $taskCandidates = @($taskInstalled | Where-Object { $_.Name.StartsWith($taskPrefix,[StringComparison]::Ordinal) } | Sort-Object { [version]$_.Name } -Descending)
        if (-not $taskCandidates.Count) { throw ('Installed tools do not provide project toolset ' + $taskPlatforms[0] + '; use a matching installed toolchain.') }
        $taskVersion = $taskCandidates[0].Name
    }
    if ($taskVersion -notmatch '^\d+\.\d+\.\d+$') { throw 'ToolsetVersion must be an installed full MSVC version, for example 14.50.35717.' }
    $taskTools = Join-Path $taskVcRoot ('Tools\MSVC\' + $taskVersion)
    foreach ($taskArch in @('x86','x64')) {
        if (-not (Test-Path -LiteralPath (Join-Path $taskTools ('bin\Hostx64\' + $taskArch + '\cl.exe')) -PathType Leaf)) {
            throw ('Requested compiler is not installed: ' + $taskVersion + ' ' + $taskArch)
        }
    }
    return [pscustomobject]@{ installation=$taskInstall; vcvarsall=$taskVc; platformToolset=$taskPlatforms[0]; version=$taskVersion; tools=$taskTools }
}

function Get-ProjectIncludeArguments {
    param([xml]$Project)
    $taskNs = New-Object Xml.XmlNamespaceManager($Project.NameTable)
    $taskNs.AddNamespace('p','http://schemas.microsoft.com/developer/msbuild/2003')
    $taskNode = $Project.SelectNodes('//p:ItemDefinitionGroup/p:ClCompile/p:AdditionalIncludeDirectories',$taskNs)[0]
    if (-not $taskNode) { throw 'Lib_Client include-directory contract was not found.' }
    # vcvars selects the installed SDK. Put it before the legacy project SDK
    # mirrors, as in the existing reconstructed native-wire runner.
    $taskArgs = @('/I"%WindowsSdkDir%Include\%WindowsSDKVersion%shared"',
                  '/I"%WindowsSdkDir%Include\%WindowsSDKVersion%um"',
                  '/I"%WindowsSdkDir%Include\%WindowsSDKVersion%ucrt"',
                  '/I"%WindowsSdkDir%Include\%WindowsSDKVersion%winrt"')
    foreach ($taskDir in $taskNode.InnerText.Split(';')) {
        if (-not $taskDir -or $taskDir -match '^%\(') { continue }
        if ($taskDir -match '\$\(') { throw ('Unresolved project include macro: ' + $taskDir) }
        $taskPath = [IO.Path]::GetFullPath((Join-Path (Join-Path $SourceRoot 'Lib_Client') $taskDir)).TrimEnd('\')
        $taskArgs += '/I"' + $taskPath + '"'
    }
    return $taskArgs -join ' '
}

function Save-Ascii {
    param([string]$Path,[string]$Text)
    [IO.File]::WriteAllText($Path,$Text,[Text.Encoding]::ASCII)
}

function Prepare-StorageFixture {
    $taskSource = Join-Path $SourceRoot 'Lib_ClientUI\Interface\StoragePage.cpp'
    $taskHeader = Join-Path $SourceRoot 'Lib_ClientUI\Interface\StoragePage.h'
    $taskLatin1 = [Text.Encoding]::GetEncoding(28591)
    $taskRaw = $taskLatin1.GetString([IO.File]::ReadAllBytes($taskSource))
    $taskDefinitions = [IO.File]::ReadAllText((Join-Path $SourceRoot 'Lib_Client\G-Logic\GLCharDefine.h'))
    $taskHeaderText = $taskLatin1.GetString([IO.File]::ReadAllBytes($taskHeader))
    $taskX = [regex]::Match($taskDefinitions,'STORAGE_INVEN_X\s*=\s*(\d+)')
    $taskY = [regex]::Match($taskDefinitions,'STORAGE_INVEN_Y\s*=\s*(\d+)')
    $taskViews = [regex]::Matches($taskHeaderText,'nMAX_ONE_VIEW_SLOT\s*=\s*(STORAGE_INVEN_Y|\d+)')
    if (-not $taskX.Success -or -not $taskY.Success -or $taskViews.Count -ne 2 -or $taskViews[0].Groups[1].Value -cne $taskViews[1].Groups[1].Value) {
        throw 'Personal/club storage grid declarations no longer match the existing regression fixture.'
    }
    $taskMethods = @()
    foreach ($taskClass in @('CStoragePage','CClubStoragePage')) {
        foreach ($taskMethod in @('CreateControl','CreateItemSlot','CreateSubControl','ResetAllItemSlotRender','SetItemSlotRender')) {
            $taskPattern = '(?ms)^(?:void|CUIControl\*|CItemSlot\*)\s+' + $taskClass + '::' + $taskMethod + '\s*\([^\r\n]*\)\r?\n\{.*?^\}'
            $taskMatch = [regex]::Match($taskRaw,$taskPattern)
            if (-not $taskMatch.Success) { throw ('Production storage method was not found: ' + $taskClass + '::' + $taskMethod) }
            $taskMethods += $taskMatch.Value
        }
    }
    $taskFixture = Join-Path $taskRun 'storage-fixture'
    New-Item -ItemType Directory -Path $taskFixture | Out-Null
    Save-Ascii (Join-Path $taskFixture 'StorageGridConstants.inl') ('enum {STORAGE_INVEN_X=' + $taskX.Groups[1].Value + ',STORAGE_INVEN_Y=' + $taskY.Groups[1].Value + ',TEST_VIEW_ROWS=' + $taskViews[0].Groups[1].Value + '};')
    [IO.File]::WriteAllText((Join-Path $taskFixture 'StorageGridMethods.inl'),($taskMethods -join "`r`n"),[Text.UTF8Encoding]::new($false))
    return $taskFixture
}

function Invoke-OfflineCase {
    param([string]$Name,[string]$Arch,[string]$Source,[string]$Flags,[string]$LinkFlags='', [string]$RunArguments='')
    $taskTimer = [Diagnostics.Stopwatch]::StartNew()
    $taskDir = Join-Path (Join-Path $taskRun $Arch) $Name
    New-Item -ItemType Directory -Path $taskDir -Force | Out-Null
    $taskExe = Join-Path $taskDir ($Name + '.exe')
    $taskCmd = Join-Path $taskDir 'compile.cmd'
    $taskCompileLog = Join-Path $taskDir 'compile.log'
    $taskRunLog = Join-Path $taskDir 'run.log'
    $taskLines = @('@echo off',('call "' + $taskToolchain.vcvarsall + '" ' + $Arch + ' -vcvars_ver=' + $taskToolchain.version + ' >nul'),
        'if errorlevel 1 exit /b 90',
        ('cl /nologo /EHsc /O2 /D_CRT_SECURE_NO_WARNINGS ' + $Flags + ' "' + $Source + '" /Fe"' + $taskExe + '" /Fo"' + (Join-Path $taskDir 'test.obj') + '" /Fd"' + (Join-Path $taskDir 'compile.pdb') + '" /link /PDB:"' + (Join-Path $taskDir 'test.pdb') + '" ' + $LinkFlags),
        'exit /b %errorlevel%')
    Save-Ascii $taskCmd ($taskLines -join "`r`n")
    # Use a literal ProcessStartInfo argument string: PowerShell 5.1's native
    # argument rewriting otherwise drops the quotes around a .cmd path with
    # spaces. Both streams are drained asynchronously to avoid pipe deadlock.
    $taskStart = New-Object Diagnostics.ProcessStartInfo
    $taskStart.FileName = $env:ComSpec
    $taskStart.Arguments = '/d /s /c ""' + $taskCmd + '""'
    $taskStart.WorkingDirectory = $taskDir
    $taskStart.UseShellExecute = $false
    $taskStart.CreateNoWindow = $true
    $taskStart.RedirectStandardOutput = $true
    $taskStart.RedirectStandardError = $true
    $taskProcess = New-Object Diagnostics.Process
    $taskProcess.StartInfo = $taskStart
    try {
        if (-not $taskProcess.Start()) { throw 'Could not start the compiler environment.' }
        $taskStdout = $taskProcess.StandardOutput.ReadToEndAsync()
        $taskStderr = $taskProcess.StandardError.ReadToEndAsync()
        $taskProcess.WaitForExit()
        $taskCompilerOutput = $taskStdout.GetAwaiter().GetResult() + $taskStderr.GetAwaiter().GetResult()
        $taskCompileExit = $taskProcess.ExitCode
        [IO.File]::WriteAllText($taskCompileLog,$taskCompilerOutput,[Text.UTF8Encoding]::new($false))
    } finally { $taskProcess.Dispose() }
    $taskRunExit = $null
    $taskStatus = 'FAIL'
    $taskValidationError = $null
    if ($taskCompileExit -eq 0 -and (Test-Path -LiteralPath $taskExe -PathType Leaf)) {
        if ($RunArguments) { & $taskExe $RunArguments *> $taskRunLog }
        else { & $taskExe *> $taskRunLog }
        $taskRunExit = $LASTEXITCODE
        if ($taskRunExit -eq 0) {
            $taskStatus = 'PASS'
            if ($Name -eq 'EmperiumWire') {
                $taskPointerBytes = if ($Arch -eq 'x86') { 4 } else { 8 }
                if (-not ([IO.File]::ReadAllText($taskRunLog) -match ('(?m)^pointer=' + $taskPointerBytes + '\r?$'))) {
                    $taskStatus = 'FAIL'
                    $taskValidationError = 'The executable host pointer width does not match the requested compiler architecture.'
                }
            }
        }
    }
    $taskTimer.Stop()
    $taskRecord = [pscustomobject]@{name=$Name; architecture=$Arch; status=$taskStatus; compileExitCode=$taskCompileExit; runExitCode=$taskRunExit;
        compileLog=$taskCompileLog; runLog=$taskRunLog; executable=$taskExe; validationError=$taskValidationError; seconds=[math]::Round($taskTimer.Elapsed.TotalSeconds,3)}
    $taskResults.Add($taskRecord)
    Write-Output ($taskStatus + ' ' + $Name + ' ' + $Arch)
}

function Add-ParityResult {
    param([string]$Name,[bool]$Passed,[string]$Detail)
    $taskResults.Add([pscustomobject]@{name=$Name;architecture='x86+x64';status=$(if($Passed){'PASS'}else{'FAIL'});detail=$Detail})
    Write-Output ($(if($Passed){'PASS'}else{'FAIL'}) + ' ' + $Name)
}

try {
    if (-not $SourceRoot) { $SourceRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..')) }
    $SourceRoot = [IO.Path]::GetFullPath($SourceRoot).TrimEnd('\')
    if (-not (Test-Path -LiteralPath $SourceRoot -PathType Container)) { throw ('Source root not found: ' + $SourceRoot) }
    if (-not $OutputRoot) { $OutputRoot = Join-Path $SourceRoot 'build-logs\harness\tests' }
    elseif (-not [IO.Path]::IsPathRooted($OutputRoot)) { $OutputRoot = Join-Path $SourceRoot $OutputRoot }
    $OutputRoot = [IO.Path]::GetFullPath($OutputRoot).TrimEnd('\')
    if (-not $OutputRoot.StartsWith($SourceRoot + '\',[StringComparison]::OrdinalIgnoreCase)) { throw 'OutputRoot must be inside the selected source checkout.' }
    foreach ($taskPath in @($SourceRoot,$OutputRoot,$VcVarsAll)) {
        if ($taskPath -match '[%"!\r\n]') { throw 'Harness paths cannot contain command-expansion characters %, !, quotes or newlines.' }
    }
    $taskRun = Join-Path $OutputRoot ('run-' + $taskStarted.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture) + '-' + $PID)
    New-Item -ItemType Directory -Path $taskRun -Force | Out-Null
    $taskSummaryFile = Join-Path $taskRun 'summary.json'
    $taskRequired = @('Lib_Client\Lib_Client.vcxproj','Tests\CharacterWirePacketFixture.cpp','Tools\EmperiumPacketSizeCheck.cpp',
        'Tests\StorageGridSafetyTests.cpp','Tests\RanLifeSupplyPolicyTests.cpp','Lib_ClientUI\Interface\StoragePage.cpp',
        'Lib_ClientUI\Interface\StoragePage.h','Lib_Client\G-Logic\GLCharDefine.h','Lib_Client\G-Logic\GLContrlEmperiumMsg.h',
        'Lib_Client\G-Logic\GLContrlMsg.h','Lib_Client\G-Logic\RanLife\RanLifeSupplyPolicy.h',
        'Tools\Harness\Test-ArmorRewards.ps1','Tests\ArmorRewardNativeTests.cpp','Tests\NativeCraftChanceTests.cpp',
        'Tests\Fixtures\ArmorRewards\Fixture-Manifest.json')
    foreach ($taskRelative in $taskRequired) {
        $taskPath = Join-Path $SourceRoot $taskRelative
        if (-not (Test-Path -LiteralPath $taskPath -PathType Leaf)) { throw ('Required source fixture/header missing: ' + $taskRelative) }
        $taskInputs[$taskRelative] = (Get-FileHash -LiteralPath $taskPath -Algorithm SHA256).Hash
    }
    $taskProject = [xml][IO.File]::ReadAllText((Join-Path $SourceRoot 'Lib_Client\Lib_Client.vcxproj'))
    $taskToolchain = Get-InstalledCompiler $taskProject
    $taskProjectIncludes = Get-ProjectIncludeArguments $taskProject
    $taskStorage = Prepare-StorageFixture
    $taskArchs = if ($Architecture -eq 'both') { @('x86','x64') } else { @($Architecture) }
    $taskNativeFlags = '/Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS ' + $taskProjectIncludes
    $taskNativeLink = '/OPT:REF /NODEFAULTLIB:lzo2.lib /NODEFAULTLIB:ggsrvlib.lib /NODEFAULTLIB:tbb.lib /NODEFAULTLIB:lua50.lib'
    foreach ($taskArch in $taskArchs) {
        $taskFixtureFile = Join-Path (Join-Path (Join-Path $taskRun $taskArch) 'CharacterWire') 'fixture.bin'
        Invoke-OfflineCase 'CharacterWire' $taskArch (Join-Path $SourceRoot 'Tests\CharacterWirePacketFixture.cpp') $taskNativeFlags $taskNativeLink $taskFixtureFile
        Invoke-OfflineCase 'EmperiumWire' $taskArch (Join-Path $SourceRoot 'Tools\EmperiumPacketSizeCheck.cpp') $taskNativeFlags $taskNativeLink
        Invoke-OfflineCase 'StorageGridSafety' $taskArch (Join-Path $SourceRoot 'Tests\StorageGridSafetyTests.cpp') ('/MD /W4 /I"' + $taskStorage + '"')
        Invoke-OfflineCase 'RanLifeSupplyPolicy' $taskArch (Join-Path $SourceRoot 'Tests\RanLifeSupplyPolicyTests.cpp') '/MD /W4 /WX'
    }
    if ($Architecture -eq 'both') {
        $taskWire = @($taskResults | Where-Object { $_.name -eq 'CharacterWire' -and $_.status -eq 'PASS' })
        $taskIdentical = $false
        if ($taskWire.Count -eq 2) {
            $taskFixtures = @('x86','x64') | ForEach-Object { Join-Path (Join-Path (Join-Path $taskRun $_) 'CharacterWire') 'fixture.bin' }
            $taskIdentical = ((Get-Item -LiteralPath $taskFixtures[0]).Length -eq 1776 -and (Get-Item -LiteralPath $taskFixtures[1]).Length -eq 1776 -and
                (Get-FileHash -LiteralPath $taskFixtures[0] -Algorithm SHA256).Hash -eq (Get-FileHash -LiteralPath $taskFixtures[1] -Algorithm SHA256).Hash)
        }
        Add-ParityResult 'CharacterWireBytesIdentical' $taskIdentical 'The real native fixture must produce identical 1776-byte character packets across x86/x64.'
        $taskEmperium = @($taskResults | Where-Object { $_.name -eq 'EmperiumWire' -and $_.status -eq 'PASS' })
        $taskEqual = $false
        if ($taskEmperium.Count -eq 2) {
            $taskMaps = @()
            foreach ($taskArch in @('x86','x64')) {
                $taskLog = Join-Path (Join-Path (Join-Path $taskRun $taskArch) 'EmperiumWire') 'run.log'
                $taskRows = @(Get-Content -LiteralPath $taskLog | Where-Object { $_ -match '^SNET[A-Z0-9_]+=[1-9][0-9]*$' } | Sort-Object)
                $taskMaps += ,$taskRows
            }
            $taskEqual = ($taskMaps[0].Count -eq 8 -and $taskMaps[1].Count -eq 8 -and (($taskMaps[0] -join "`n") -ceq ($taskMaps[1] -join "`n")))
        }
        Add-ParityResult 'EmperiumPacketSizesIdentical' $taskEqual 'All eight native Emperium message sizes must match across x86/x64; host pointer size is excluded.'
    }
    $taskArmorOutput = Join-Path $taskRun 'armor-rewards'
    $taskArmorSummaryFile = Join-Path $taskArmorOutput 'summary.json'
    $taskArmorArguments = @('-SourceRoot',$SourceRoot,'-OutputRoot',$taskArmorOutput,'-Architecture',$Architecture,
        '-VcVarsAll',$taskToolchain.vcvarsall,'-ToolsetVersion',$taskToolchain.version)
    # Live game-data audit of the armor-reward recipes is disabled: item-mix no longer uses those tables.
    # if ($GameDataRoot) { $taskArmorArguments += @('-GameDataRoot',$GameDataRoot) }
    $taskShell = [Diagnostics.Process]::GetCurrentProcess().MainModule.FileName
    & $taskShell -NoLogo -NoProfile -ExecutionPolicy Bypass -File (Join-Path $SourceRoot 'Tools\Harness\Test-ArmorRewards.ps1') @taskArmorArguments
    $taskArmorExit = $LASTEXITCODE
    if (-not (Test-Path -LiteralPath $taskArmorSummaryFile -PathType Leaf)) { throw 'Armor reward tests did not produce their required summary.' }
    $taskArmorSummary = ConvertFrom-Json ([IO.File]::ReadAllText($taskArmorSummaryFile))
    foreach ($taskArmorResult in $taskArmorSummary.tests) { $taskResults.Add($taskArmorResult) }
    if ($taskArmorExit -ne 0 -or $taskArmorSummary.exitCode -ne 0) {
        if ($taskArmorSummary.setupError) { throw ('Armor reward setup failed: ' + $taskArmorSummary.setupError) }
        $taskResults.Add([pscustomobject]@{name='ArmorRewardsRunner';architecture=$Architecture;status='FAIL';detail=('See ' + $taskArmorSummaryFile)})
    }
    foreach ($taskRelative in $taskRequired) {
        if ((Get-FileHash -LiteralPath (Join-Path $SourceRoot $taskRelative) -Algorithm SHA256).Hash -ne $taskInputs[$taskRelative]) { throw ('Test input changed during run: ' + $taskRelative) }
    }
    $taskExit = if (@($taskResults | Where-Object { $_.status -eq 'FAIL' }).Count) { 1 } else { 0 }
} catch {
    $taskSetupError = $_.Exception.Message
    $taskExit = 2
    Write-Output ('SETUP_ERROR ' + $taskSetupError)
} finally {
    $taskSummary = [ordered]@{schemaVersion=1;startedUtc=$taskStarted.ToString('o');completedUtc=[DateTime]::UtcNow.ToString('o');
        sourceRoot=$SourceRoot;architecture=$Architecture;runDirectory=$taskRun;toolchain=$taskToolchain;exitCode=$taskExit;setupError=$taskSetupError;
        passCount=@($taskResults | Where-Object { $_.status -eq 'PASS' }).Count;failCount=@($taskResults | Where-Object { $_.status -eq 'FAIL' }).Count;
        tests=$taskResults.ToArray();sourceInputSHA256=$taskInputs;armorSummary=$taskArmorSummaryFile;gameDataRoot=$GameDataRoot;
        scope='Offline source/native armor regressions, committed drop/mix/Keep fixtures and optional read-only game data audit. No deployment, server process, network or database execution.';
        limits='Storage uses bounded UI mocks. Supply checks policy without native purchases. Packets check layout/bytes, not live interoperability. Armor uses actual native readers/inventory transactions; quest proof uses a production-template adapter, not live delivery/persistence.'}
    if ($taskSummaryFile) {
        $taskJson = $taskSummary | ConvertTo-Json -Depth 9
        [IO.File]::WriteAllText($taskSummaryFile,$taskJson,[Text.UTF8Encoding]::new($false))
        [IO.File]::WriteAllText((Join-Path $OutputRoot 'latest-summary.json'),$taskJson,[Text.UTF8Encoding]::new($false))
        Write-Output ('SUMMARY=' + $taskSummaryFile)
    }
    Write-Output ('RESULT exit=' + $taskExit + ' passed=' + $taskSummary.passCount + ' failed=' + $taskSummary.failCount)
}
exit $taskExit
