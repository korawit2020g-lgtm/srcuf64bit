#requires -Version 5.1
<# Read-only project/input tracking guard. Git index/worktree are never changed.
 Exit 0 = inputs exist and are tracked or permitted; 1 = missing/ignored input;
 2 = setup error. Untracked, nonignored new source is intentionally permitted.
#>
[CmdletBinding()]
param(
    [string]$SourceRoot='',
    [string]$SolutionPath='RanOnline.sln',
    [string]$ReportPath='',
    [string[]]$VendorCriticalInputs=@(
        '=DXLib\DxErr9.lib','=DXLib\d3d9.lib','=DXLib\d3dx9.lib','=DXLib\d3dxof.lib',
        '=DXLib\dinput8.lib','=DXLib\dsound.lib','=DXLib\dxguid.lib',
        '=Library\ggsrvlib.lib','=Library\lzo2.lib','=Library\ogg_static.lib','=Library\vorbisfile_static.lib',
        '=Library\x64\lzo2.lib','=Lua\lua50.lib','=Lua\x64\lua50.lib','=TbbLib\lib\tbb.lib',
        '=ZLIB\x64\Unzip64.lib','=ZLIB\x64\Zip.lib','=ZLIB\x64\zlibSTAT.lib','=ZLIB\x64\zlibstat64.lib',
        'ThirdParty\Microsoft.DXSDK.D3DX.9.29.952.3\build\native\release\lib\x64\d3dx9.lib',
        'ThirdParty\ServerX64Compat\x64\Release\ServerX64Compat.lib'
    )
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$taskUtf8=New-Object Text.UTF8Encoding($false)
$taskInputs=@{}
$taskSkipped=New-Object 'Collections.Generic.List[object]'
$taskProblems=New-Object 'Collections.Generic.List[object]'
$taskProjects=New-Object 'Collections.Generic.List[string]'
$taskExit=2
$taskSetupError=$null
$taskSafeReportPath=$null
$taskGit=$null
$taskInputReferences=0

function Invoke-ReadOnlyGit {
    param([string]$Arguments,[string]$InputText='')
    $taskStart=New-Object Diagnostics.ProcessStartInfo
    $taskStart.FileName=$taskGit
    $taskStart.Arguments='-C "'+$SourceRoot+'" '+$Arguments
    $taskStart.UseShellExecute=$false
    $taskStart.CreateNoWindow=$true
    $taskStart.RedirectStandardInput=$true
    $taskStart.RedirectStandardOutput=$true
    $taskStart.RedirectStandardError=$true
    $taskStart.StandardOutputEncoding=$taskUtf8
    $taskStart.StandardErrorEncoding=$taskUtf8
    $taskProcess=New-Object Diagnostics.Process
    $taskProcess.StartInfo=$taskStart
    try {
        # Windows PowerShell's stdin writer can emit a UTF-8 BOM during Start,
        # before BaseStream.Write. Prevent it from changing the first Git path.
        $taskPreviousInputEncoding=[Console]::InputEncoding
        try {
            [Console]::InputEncoding=$taskUtf8
            if(-not $taskProcess.Start()){throw 'Could not start read-only Git check.'}
        } finally {[Console]::InputEncoding=$taskPreviousInputEncoding}
        $taskOut=$taskProcess.StandardOutput.ReadToEndAsync()
        $taskErr=$taskProcess.StandardError.ReadToEndAsync()
        # Write UTF-8 bytes directly: Windows PowerShell's normal native stdin
        # pipeline otherwise uses ASCII and loses non-ASCII source filenames.
        $taskBytes=$taskUtf8.GetBytes($InputText)
        $taskProcess.StandardInput.BaseStream.Write($taskBytes,0,$taskBytes.Length)
        $taskProcess.StandardInput.Close()
        $taskProcess.WaitForExit()
        return [pscustomobject]@{ExitCode=$taskProcess.ExitCode;Output=$taskOut.GetAwaiter().GetResult();Error=$taskErr.GetAwaiter().GetResult()}
    } finally {$taskProcess.Dispose()}
}

function Add-RequiredInput {
    param([string]$Reference,[string]$BaseDirectory,[string]$Kind,[string]$Project)
    $script:taskInputReferences++
    if($Reference -match '\$\(|%\(|[*?]') {
        $taskSkipped.Add([pscustomobject]@{project=$Project;kind=$Kind;reference=$Reference;reason='Macro or wildcard is not a literal input'})
        return
    }
    $taskFull=if([IO.Path]::IsPathRooted($Reference)){[IO.Path]::GetFullPath($Reference)}else{[IO.Path]::GetFullPath((Join-Path $BaseDirectory $Reference))}
    if(-not $taskFull.StartsWith($SourceRoot+'\',[StringComparison]::OrdinalIgnoreCase)) {
        $taskSkipped.Add([pscustomobject]@{project=$Project;kind=$Kind;reference=$Reference;reason='Outside selected source root'})
        return
    }
    $taskRelative=$taskFull.Substring($SourceRoot.Length+1).Replace('\','/')
    if(-not $taskInputs.ContainsKey($taskRelative)) {
        $taskInputs[$taskRelative]=[pscustomobject]@{path=$taskRelative;kinds=(New-Object 'Collections.Generic.List[string]');projects=(New-Object 'Collections.Generic.List[string]')}
    }
    $taskRow=$taskInputs[$taskRelative]
    if(-not $taskRow.kinds.Contains($Kind)){$taskRow.kinds.Add($Kind)}
    if(-not $taskRow.projects.Contains($Project)){$taskRow.projects.Add($Project)}
}

try {
    if(-not $SourceRoot){$SourceRoot=Join-Path $PSScriptRoot '..\..'}
    $SourceRoot=[IO.Path]::GetFullPath($SourceRoot).TrimEnd('\')
    if(-not(Test-Path -LiteralPath $SourceRoot -PathType Container)){throw 'SourceRoot does not exist.'}
    if($SourceRoot.Contains('"') -or $SourceRoot -match '[\r\n]'){throw 'Invalid source root path.'}
    $taskGit=(Get-Command git.exe -ErrorAction Stop).Source
    $taskRepo=Invoke-ReadOnlyGit -Arguments 'rev-parse --show-toplevel'
    if($taskRepo.ExitCode -ne 0 -or $taskRepo.Output.Trim().Replace('/','\').TrimEnd('\') -ne $SourceRoot){throw 'SourceRoot must be its own Git repository root.'}
    if(-not $ReportPath){$ReportPath=Join-Path $SourceRoot 'build-logs\harness\repository-inputs\latest.json'}
    elseif(-not[IO.Path]::IsPathRooted($ReportPath)){$ReportPath=Join-Path $SourceRoot $ReportPath}
    $ReportPath=[IO.Path]::GetFullPath($ReportPath)
    if(-not $ReportPath.StartsWith((Join-Path $SourceRoot 'build-logs')+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'ReportPath must stay inside selected source build-logs directory.'}
    $taskSafeReportPath=$ReportPath
    Add-RequiredInput $SolutionPath $SourceRoot 'Solution' ''
    $taskSolution=if([IO.Path]::IsPathRooted($SolutionPath)){[IO.Path]::GetFullPath($SolutionPath)}else{[IO.Path]::GetFullPath((Join-Path $SourceRoot $SolutionPath))}
    if(-not $taskSolution.StartsWith($SourceRoot+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Solution must stay inside selected source root.'}
    if(-not(Test-Path -LiteralPath $taskSolution -PathType Leaf)){throw 'Selected solution file is missing.'}
    $taskSolutionText=[IO.File]::ReadAllText($taskSolution)
    $taskMatches=[regex]::Matches($taskSolutionText,'(?m)^Project\([^\r\n]+?=\s*"[^"]+",\s*"([^"]+\.(?:vcxproj|vcproj))"')
    if(-not $taskMatches.Count){throw 'No Visual C++ projects were found in selected solution.'}
    foreach($taskMatch in $taskMatches) {
        $taskReference=$taskMatch.Groups[1].Value
        Add-RequiredInput $taskReference (Split-Path -Parent $taskSolution) 'Project' ''
        if($taskReference -match '\$\(|%\(|[*?]'){continue}
        $taskProject=[IO.Path]::GetFullPath((Join-Path (Split-Path -Parent $taskSolution) $taskReference))
        if(-not $taskProject.StartsWith($SourceRoot+'\',[StringComparison]::OrdinalIgnoreCase)){continue}
        $taskProjectRelative=$taskProject.Substring($SourceRoot.Length+1).Replace('\','/')
        $taskProjects.Add($taskProjectRelative)
        if(-not(Test-Path -LiteralPath $taskProject -PathType Leaf)){continue}
        $taskXml=New-Object Xml.XmlDocument
        $taskXml.XmlResolver=$null
        $taskXml.Load($taskProject)
        # Read only explicit MSBuild items; no project evaluation, import, build,
        # command execution or recursive source-tree enumeration occurs here.
        foreach($taskNode in $taskXml.SelectNodes('//*[local-name()="ClCompile" or local-name()="ClInclude" or local-name()="ResourceCompile" or local-name()="ProjectReference"][@Include]')) {
            Add-RequiredInput $taskNode.GetAttribute('Include') (Split-Path -Parent $taskProject) $taskNode.LocalName $taskProjectRelative
        }
        # Legacy VC7 project file items have a single RelativePath attribute.
        foreach($taskNode in $taskXml.SelectNodes('//*[local-name()="File"][@RelativePath]')) {
            Add-RequiredInput $taskNode.GetAttribute('RelativePath') (Split-Path -Parent $taskProject) 'LegacyFile' $taskProjectRelative
        }
    }
    foreach($taskVendor in $VendorCriticalInputs){if($taskVendor){Add-RequiredInput $taskVendor $SourceRoot 'CriticalVendor' ''}}
    $taskPaths=@($taskInputs.Keys | Sort-Object)
    foreach($taskPath in $taskPaths) {
        if(-not(Test-Path -LiteralPath (Join-Path $SourceRoot $taskPath) -PathType Leaf)) {
            $taskProblems.Add([pscustomobject]@{path=$taskPath;problem='Required input is missing';kinds=@($taskInputs[$taskPath].kinds.ToArray());projects=@($taskInputs[$taskPath].projects.ToArray())})
        }
    }
    # Check the index explicitly. Ignore rules must never reject tracked inputs.
    $taskIndex=Invoke-ReadOnlyGit -Arguments 'ls-files --cached -z'
    if($taskIndex.ExitCode -ne 0){throw ('git ls-files failed with exit '+$taskIndex.ExitCode)}
    $taskTracked=@{}
    foreach($taskPath in $taskIndex.Output.Split([char]0)) {
        if($taskPath){$taskTracked[$taskPath]=$true}
    }
    $taskUntrackedPaths=@($taskPaths | Where-Object {-not $taskTracked.ContainsKey($_)})
    if($taskUntrackedPaths.Count) {
        $taskIgnore=Invoke-ReadOnlyGit -Arguments 'check-ignore --stdin -z' -InputText (($taskUntrackedPaths -join [char]0)+[char]0)
        if($taskIgnore.ExitCode -notin @(0,1)){throw ('git check-ignore failed with exit '+$taskIgnore.ExitCode)}
        foreach($taskPath in $taskIgnore.Output.Split([char]0)) {
            if(-not $taskPath){continue}
            if(-not $taskInputs.ContainsKey($taskPath) -or $taskTracked.ContainsKey($taskPath)){throw 'git check-ignore returned an unexpected input path.'}
            $taskRow=$taskInputs[$taskPath]
            $taskProblems.Add([pscustomobject]@{path=$taskPath;problem='Required input is ignored and untracked';kinds=@($taskRow.kinds.ToArray());projects=@($taskRow.projects.ToArray())})
        }
    }
    $taskExit=if($taskProblems.Count){1}else{0}
} catch {
    $taskSetupError=$_.Exception.Message
    $taskExit=2
} finally {
    $taskSummary=[ordered]@{schemaVersion=1;sourceRoot=$SourceRoot;solution=$SolutionPath;exitCode=$taskExit;setupError=$taskSetupError;
        projectCount=$taskProjects.Count;inputReferences=$taskInputReferences;uniqueRootContainedInputs=$taskInputs.Count;
        vendorInputs=@($VendorCriticalInputs | Where-Object {$_}).Count;skippedCount=$taskSkipped.Count;
        skippedInputs=@($taskSkipped.ToArray());problems=@($taskProblems.ToArray());
        scope='Explicit project/source items and configured critical vendor files only; no recursive source scan or MSBuild evaluation. Existing tracked inputs and untracked permitted source both pass.';
        gitAndSourceModified=$false}
    if($taskSafeReportPath) {
        try {
            $taskReportDirectory=Split-Path -Parent $taskSafeReportPath
            New-Item -ItemType Directory -Path $taskReportDirectory -Force | Out-Null
            [IO.File]::WriteAllText($taskSafeReportPath,(ConvertTo-Json -InputObject $taskSummary -Depth 8),$taskUtf8)
            Write-Output ('REPORT='+$taskSafeReportPath)
        } catch {Write-Output 'REPORT_ERROR: Could not write repository input report.';$taskExit=2}
    }
    foreach($taskProblem in $taskProblems){Write-Output ('FAIL '+$taskProblem.problem+': '+$taskProblem.path)}
    if($taskSetupError){Write-Output ('SETUP_ERROR '+$taskSetupError)}
    Write-Output ('REPOSITORY_INPUTS exit='+$taskExit+' projects='+$taskProjects.Count+' inputs='+$taskInputs.Count+' skipped='+$taskSkipped.Count+' problems='+$taskProblems.Count)
}
exit $taskExit
