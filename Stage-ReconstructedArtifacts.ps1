#requires -Version 7.0
[CmdletBinding()]
param([switch]$PlanOnly,[switch]$SelfTest,
    [ValidatePattern('^[A-Za-z0-9][A-Za-z0-9-]{0,63}$')][string]$CandidateName='Candidate')
# Candidate staging only. No server/client process, configuration, SQL or D: access.
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
$parent='F:\srcuf64bit'
$tree=$parent
$candidate=Join-Path $parent $CandidateName
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.50.35717'
$redist='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Redist\MSVC\14.50.35710'
$dx=Join-Path $tree 'ThirdParty\Microsoft.DXSDK.D3DX.9.29.952.3\build\native\release\bin'
$dumpbin=Join-Path $vc 'bin\Hostx64\x64\dumpbin.exe'

function Assert-CanonicalChild([string]$Path,[string]$Root){
    if($Path -match '(?:^|[\\/])\.\.?([\\/]|$)' -or $Path -notmatch '^[A-Za-z]:\\' -or
        $Path.Substring(3) -match '[:*?"<>|]') {throw 'Noncanonical path rejected'}
    $full=[IO.Path]::GetFullPath($Path).TrimEnd('\')
    if(-not $full.StartsWith($Root.TrimEnd('\')+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Path escapes approved root'}
    return $full
}
function Read-PEBytes([byte[]]$Bytes){
    if($Bytes.Length -lt 64 -or $Bytes[0] -ne 77 -or $Bytes[1] -ne 90){throw 'Not an MZ image'}
    $offset=[BitConverter]::ToInt32($Bytes,60)
    if($offset -lt 64 -or $offset -gt $Bytes.Length-26 -or
        [BitConverter]::ToUInt32($Bytes,$offset) -ne 17744){throw 'Invalid PE header'}
    $machine=[BitConverter]::ToUInt16($Bytes,$offset+4)
    $magic=[BitConverter]::ToUInt16($Bytes,$offset+24)
    if(($machine -eq 34404 -and $magic -eq 523)){$arch='x64';$hex='8664'}
    elseif(($machine -eq 332 -and $magic -eq 267)){$arch='x86';$hex='14C'}
    else {throw 'Unsupported or inconsistent PE machine/optional-header type'}
    return [pscustomobject]@{Architecture=$arch;Machine=$hex;IsDLL=(([BitConverter]::ToUInt16($Bytes,$offset+22) -band 8192) -ne 0)}
}
function Get-PE([string]$Path){
    # Read only a bounded header. Hashing/copying is performed separately.
    $stream=[IO.File]::Open($Path,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::Read)
    try {
        $reader=[IO.BinaryReader]::new($stream)
        $header=$reader.ReadBytes(64)
        if($header.Length -ne 64){throw 'Truncated PE DOS header'}
        $offset=[BitConverter]::ToInt32($header,60)
        if($offset -lt 64 -or $offset -gt 1048576 -or [long]$offset+26 -gt $stream.Length){throw 'Invalid PE header offset'}
        $stream.Position=0
        return Read-PEBytes ($reader.ReadBytes($offset+26))
    } finally {$stream.Dispose()}
}
function Assert-NoReparseAncestors([string]$Path){
    $at=$Path
    while($at){
        if((Test-Path -LiteralPath $at) -and ((Get-Item -LiteralPath $at).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Reparse path rejected'}
        $at=Split-Path -Parent $at
    }
}
if($SelfTest){
    $checks=0
    foreach($arch in @('x86','x64')){
        foreach($isDLL in @($false,$true)){
            $bytes=[byte[]]::new(256);$bytes[0]=77;$bytes[1]=90
            [Array]::Copy([BitConverter]::GetBytes([int]128),0,$bytes,60,4)
            [Array]::Copy([BitConverter]::GetBytes([uint32]17744),0,$bytes,128,4)
            $machine=if($arch -eq 'x64'){[uint16]34404}else{[uint16]332}
            $magic=if($arch -eq 'x64'){[uint16]523}else{[uint16]267}
            [Array]::Copy([BitConverter]::GetBytes($machine),0,$bytes,132,2)
            [Array]::Copy([BitConverter]::GetBytes($magic),0,$bytes,152,2)
            if($isDLL){[Array]::Copy([BitConverter]::GetBytes([uint16]8192),0,$bytes,150,2)}
            $actual=Read-PEBytes $bytes
            if($actual.Architecture -ne $arch -or $actual.IsDLL -ne $isDLL){throw 'PE fixture assertion failed'}
            ++$checks
        }
    }
    foreach($bad in @('D:\srcuf\x.exe','F:\srcuf64bit-other\x.exe',
        'F:\srcuf64bit\..\x.exe','F:\srcuf64bit\a:stream')){
        $denied=$false
        try{$null=Assert-CanonicalChild $bad $parent}catch{$denied=$true}
        if(-not $denied){throw 'Path guard assertion failed'}
        ++$checks
    }
    "PASS_IN_MEMORY_SELFTEST checks=$checks NoStagingStarted"
    return
}
if([IO.Path]::GetFullPath($PSScriptRoot).TrimEnd('\') -ine $parent){throw 'Helper must remain in the fixed F rebuild parent'}
if(-not [Environment]::Is64BitProcess){throw 'Use 64-bit PowerShell to avoid System32 redirection'}
$candidate=Assert-CanonicalChild $candidate $parent
Assert-NoReparseAncestors $parent
Assert-NoReparseAncestors $tree
if(Test-Path -LiteralPath $candidate){throw 'Candidate already exists; no overwrite, merge or deletion is permitted'}
foreach($requiredTool in @($dumpbin,$redist)){if(-not(Test-Path -LiteralPath $requiredTool)){throw 'Pinned tool/runtime location missing'}}
$serverOutput=Join-Path $tree '_Bin\x64\Release'
$clientOutput=Join-Path $tree '_Bin\Release'
$groups=@(
    @{Name='Server-x64';Arch='x64';Directory=$serverOutput;Files=@('ServerAgent.exe','ServerField.exe','ServerLogin.exe','ServerSession.exe','BugTrap.dll')},
    @{Name='Client-x86';Arch='x86';Directory=$clientOutput;Files=@('MiniA.exe','BugTrap.dll')}
)
$records=[Collections.Generic.List[object]]::new()
$graphs=[Collections.Generic.List[object]]::new()
$unresolved=[Collections.Generic.List[object]]::new()
$rejected=[Collections.Generic.List[object]]::new()
$rawReports=@{}
function Get-Imports([string]$Path){
    $info=[Diagnostics.ProcessStartInfo]::new()
    $info.FileName=$dumpbin;$info.WorkingDirectory=$parent
    $info.UseShellExecute=$false;$info.CreateNoWindow=$true
    $info.RedirectStandardOutput=$true;$info.RedirectStandardError=$true
    $info.ArgumentList.Add('/dependents');$info.ArgumentList.Add($Path)
    $info.Environment['TEMP']='C:\Users\admin\AppData\Local\Temp'
    $info.Environment['TMP']='C:\Users\admin\AppData\Local\Temp'
    $info.Environment['PATH']=(Split-Path -Parent $dumpbin)+';C:\Windows\System32;C:\Windows'
    $process=[Diagnostics.Process]::Start($info)
    $stdoutTask=$process.StandardOutput.ReadToEndAsync();$stderrTask=$process.StandardError.ReadToEndAsync()
    if(-not $process.WaitForExit(30000)){$process.Kill();throw 'dumpbin timeout'}
    $stdout=$stdoutTask.GetAwaiter().GetResult();$stderr=$stderrTask.GetAwaiter().GetResult()
    if($process.ExitCode -ne 0 -or $stderr.Trim()){throw 'dumpbin dependency inspection failed'}
    $names=@([regex]::Matches($stdout,'(?im)^\s*([A-Za-z0-9_.-]+\.dll)\s*$') | ForEach-Object{$_.Groups[1].Value} | Select-Object -Unique)
    if(-not $names.Count -or $stdout -notmatch '(?i)File Type:'){throw 'Unrecognized/empty dumpbin dependency report; refusing incomplete dependency proof'}
    $rawReports[$Path]=$stdout
    return $names
}
function Add-Record([string]$Source,[string]$Group,[string]$Arch,[string]$Kind){
    $extension=[IO.Path]::GetExtension($Source)
    if($extension -notin @('.exe','.dll')){throw 'Only EXE/DLL staging is allowed'}
    $pe=Get-PE $Source
    if($pe.Architecture -ne $Arch -or ($extension -ieq '.dll') -ne $pe.IsDLL){throw 'Required artifact PE architecture/type mismatch'}
    $key=$Group+'|'+[IO.Path]::GetFileName($Source).ToLowerInvariant()
    foreach($existing in $records){
        if($existing.Key -eq $key){
            if($existing.Source -ine $Source){throw 'Ambiguous same-name dependency sources'}
            return $existing
        }
    }
    $signature=$null
    if($Kind -in @('PinnedMicrosoftRuntime','ReviewedD3DXPackage','LegacyMicrosoftRuntime')){
        $auth=Get-AuthenticodeSignature -LiteralPath $Source
        if($auth.Status -ne 'Valid' -or -not $auth.SignerCertificate -or $auth.SignerCertificate.Subject -notmatch 'O=Microsoft Corporation(?:,|$)'){
            throw 'Microsoft runtime signature is not Valid/Microsoft; no staging'
        }
        $signature=[ordered]@{Status=[string]$auth.Status;Subject=$auth.SignerCertificate.Subject;Thumbprint=$auth.SignerCertificate.Thumbprint}
    }
    $record=[pscustomobject][ordered]@{Key=$key;Group=$Group;Architecture=$Arch;Machine=$pe.Machine;
        PEType=$(if($pe.IsDLL){'DLL'}else{'EXE'});Kind=$Kind;Source=$Source;
        Name=[IO.Path]::GetFileName($Source);Bytes=(Get-Item -LiteralPath $Source).Length;
        SHA256=(Get-FileHash -LiteralPath $Source -Algorithm SHA256).Hash;Signature=$signature}
    $records.Add($record)
    return $record
}
function Resolve-Import([string]$Name,[hashtable]$Group){
    if($Name -notmatch '^[A-Za-z0-9_.-]+\.dll$'){throw 'Unsafe dependency basename'}
    if($Name -match '^(?i:api-ms-|ext-ms-)'){return [pscustomobject]@{Kind='WindowsAPISetContract';Path=$null}}
    $arch=$Group.Arch
    $choices=[Collections.Generic.List[object]]::new()
    foreach($leaf in @('Microsoft.VC145.CRT','Microsoft.VC145.MFC','Microsoft.VC145.OpenMP','Microsoft.VC145.CXXAMP')){
        $choices.Add(@{Path=(Join-Path $redist ($arch+'\'+$leaf+'\'+$Name));Kind='PinnedMicrosoftRuntime'})
    }
    $choices.Add(@{Path=(Join-Path (Join-Path $dx $arch) $Name);Kind='ReviewedD3DXPackage'})
    # Known scoped vendor locations only; do not recursively search disks/repositories.
    $vendorDirectories=if($arch -eq 'x64'){@((Join-Path $tree '=Library\x64'),(Join-Path $tree '=TbbLib\bin\x64'))}
        else {@((Join-Path $tree '=Library'),(Join-Path $tree '=Library\x86'),(Join-Path $tree '=TbbLib\bin'))}
    foreach($directory in $vendorDirectories){$choices.Add(@{Path=(Join-Path $directory $Name);Kind='ExistingVendorDependency'})}
    # MiniA retains its original x86 Intel JPEG import. Use only this exact
    # existing client DLL, not arbitrary binaries/configuration from the installation.
    if($arch -eq 'x86' -and $Name -ieq 'ijl15.dll'){
        $choices.Add(@{Path='F:\Ran Refresh\Refresh Ran 150\ijl15.dll';Kind='ExistingClientIntelJPEG'})
    }
    foreach($filename in $Group.Files){if($filename -ieq $Name){$choices.Insert(0,@{Path=(Join-Path $Group.Directory $Name);Kind='NewBuildArtifact'})}}
    $windowsDirectory=if($arch -eq 'x64'){'C:\Windows\System32'}else{'C:\Windows\SysWOW64'}
    $systemPath=Join-Path $windowsDirectory $Name
    $legacyRedistributable=$Name -match '^(?i:d3dx(?:9|10|11)_\d+|d3dcompiler_\d+|xinput1_3|x3daudio1_\d+|xactengine3_\d+|xaudio2_7|msvc[pr]\d+)\.dll$'
    if($legacyRedistributable){$choices.Add(@{Path=$systemPath;Kind='LegacyMicrosoftRuntime'})}
    foreach($choice in $choices){
        if(-not(Test-Path -LiteralPath $choice.Path -PathType Leaf)){continue}
        Assert-NoReparseAncestors $choice.Path
        try {$pe=Get-PE $choice.Path}
        catch {$rejected.Add([ordered]@{Group=$Group.Name;Name=$Name;Path=$choice.Path;Reason='INVALID_PE_NOT_USED';Actual=$null});continue}
        if($pe.Architecture -ne $arch -or -not $pe.IsDLL){
            $rejected.Add([ordered]@{Group=$Group.Name;Name=$Name;Path=$choice.Path;Reason='PE_ARCHITECTURE_OR_TYPE_MISMATCH';Actual=$pe.Architecture})
            continue
        }
        return [pscustomobject]@{Kind=$choice.Kind;Path=$choice.Path}
    }
    if(-not $legacyRedistributable -and (Test-Path -LiteralPath $systemPath -PathType Leaf)){
        $pe=Get-PE $systemPath
        if($pe.Architecture -ne $arch -or -not $pe.IsDLL){throw 'Windows system dependency architecture mismatch'}
        return [pscustomobject]@{Kind='WindowsSystemProvided';Path=$systemPath}
    }
    return [pscustomobject]@{Kind='MISSING';Path=$null}
}
foreach($group in $groups){
    foreach($filename in $group.Files){
        $source=Assert-CanonicalChild (Join-Path $group.Directory $filename) $tree
        if(-not(Test-Path -LiteralPath $source -PathType Leaf)){
            $unresolved.Add([ordered]@{Group=$group.Name;Consumer=$null;Name=$filename;Reason='BUILD_ARTIFACT_MISSING';Path=$source})
            continue
        }
        Assert-NoReparseAncestors $source
        $null=Add-Record $source $group.Name $group.Arch 'NewBuildArtifact'
    }
    $visited=@{}
    $queue=[Collections.Generic.Queue[object]]::new()
    foreach($record in @($records | Where-Object{$_.Group -eq $group.Name})){$queue.Enqueue(@{Record=$record;Depth=0})}
    while($queue.Count){
        $next=$queue.Dequeue();$record=$next.Record
        if($visited.ContainsKey($record.Key)){continue}
        $visited[$record.Key]=$true
        if($visited.Count -gt 128 -or $next.Depth -gt 16){throw 'Bounded app-local dependency graph exceeded'}
        foreach($name in @(Get-Imports $record.Source)){
            $resolution=Resolve-Import $name $group
            $graphs.Add([ordered]@{Group=$group.Name;Consumer=$record.Name;ConsumerSource=$record.Source;Depth=$next.Depth;
                Import=$name;Resolution=$resolution.Kind;Source=$resolution.Path})
            if($resolution.Kind -eq 'MISSING'){
                $unresolved.Add([ordered]@{Group=$group.Name;Consumer=$record.Name;Name=$name;Reason='IMPORT_NOT_FOUND_IN_REVIEWED_LOCATIONS';Path=$null})
            } elseif($resolution.Kind -notin @('WindowsSystemProvided','WindowsAPISetContract')){
                $dependency=Add-Record $resolution.Path $group.Name $group.Arch $resolution.Kind
                $queue.Enqueue(@{Record=$dependency;Depth=$next.Depth+1})
            }
        }
    }
}
$manifest=[ordered]@{
    Status=$(if($unresolved.Count){'BLOCKED_MISSING_ARTIFACT_OR_DEPENDENCY'}elseif($PlanOnly){'PLAN_ONLY_NOT_COPIED'}else{'CANDIDATE_STATIC_IMPORTS_ONLY'})
    CreatedUTC=[DateTime]::UtcNow.ToString('o',[Globalization.CultureInfo]::InvariantCulture)
    SourceTree=$tree;Candidate=$candidate;Dumpbin=$dumpbin;CompilerVersion='14.50.35717';PinnedRedistVersion='14.50.35710'
    Files=@($records.ToArray());DependencyEdges=@($graphs.ToArray());Missing=@($unresolved.ToArray());RejectedWrongArchitecture=@($rejected.ToArray())
    GraphScope='Direct imports including dumpbin-reported delay imports; recursively inspect app-local/non-system dependencies. Windows system DLLs/API sets are platform leaves, not copied.'
    Limitations=@('Static PE/import inspection only, not a launch or functional compatibility test','Does not discover arbitrary LoadLibrary, side-by-side assembly manifests, spawned processes or external data requirements',
        'No INI/config/XML/SQL/data/login secrets copied; existing matching installation and separate runtime testing required',
        'Legacy vendor DLL provenance/licensing and any OS-baseline requirements still need review','Reconstruction candidate, not proof of original/latest source completeness')
    ServersRun=$false;ClientRun=$false;SQLRun=$false;SourceDRead=$false;SourceDChanged=$false;WinFRChanged=$false
}
if($PlanOnly -or $unresolved.Count){
    $manifest | ConvertTo-Json -Depth 10
    if($unresolved.Count){throw 'Candidate NOT created: missing build artifacts/imports; see read-only report above'}
    return
}
# All input collection and import checks complete before the first staging write.
Assert-NoReparseAncestors $parent
if(Test-Path -LiteralPath $candidate){throw 'Candidate appeared during inspection; refusing to merge'}
[IO.Directory]::CreateDirectory($candidate)|Out-Null
foreach($group in $groups){[IO.Directory]::CreateDirectory((Join-Path $candidate $group.Name))|Out-Null}
try {
    foreach($record in $records){
        if((Get-FileHash -LiteralPath $record.Source -Algorithm SHA256).Hash -cne $record.SHA256){throw 'Build/runtime source changed during inspection; candidate retained for review'}
        $destination=Assert-CanonicalChild (Join-Path (Join-Path $candidate $record.Group) $record.Name) $candidate
        Assert-NoReparseAncestors (Split-Path -Parent $destination)
        $inputStream=[IO.File]::Open($record.Source,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::Read)
        try {
            $outputStream=[IO.File]::Open($destination,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
            try{$inputStream.CopyTo($outputStream)}finally{$outputStream.Dispose()}
        } finally {$inputStream.Dispose()}
        if((Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash -cne $record.SHA256 -or
            (Get-FileHash -LiteralPath $record.Source -Algorithm SHA256).Hash -cne $record.SHA256){throw 'Staged/source hash mismatch; candidate retained for review'}
        $stagedPE=Get-PE $destination
        if($stagedPE.Architecture -ne $record.Architecture){throw 'Staged PE architecture mismatch'}
    }
    $reports=Join-Path $candidate 'DependencyReports'
    [IO.Directory]::CreateDirectory($reports)|Out-Null
    foreach($record in $records){
        $name=$record.Group+'--'+$record.Name+'.dependents.txt'
        $path=Join-Path $reports $name
        $stream=[IO.File]::Open($path,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
        try{$bytes=[Text.UTF8Encoding]::new($false).GetBytes($rawReports[$record.Source]);$stream.Write($bytes,0,$bytes.Length)}finally{$stream.Dispose()}
    }
} catch {$manifest.Status='FAILED_PARTIAL_CANDIDATE_RETAINED';$manifest['Failure']=$_.Exception.Message;throw}
finally {
    $path=Join-Path $candidate 'candidate-manifest.json'
    $stream=[IO.File]::Open($path,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    try{$bytes=[Text.UTF8Encoding]::new($false).GetBytes(($manifest | ConvertTo-Json -Depth 10));$stream.Write($bytes,0,$bytes.Length)}finally{$stream.Dispose()}
}
'CANDIDATE_STAGED_STATIC_IMPORTS_ONLY_NO_LAUNCH'
(Join-Path $candidate 'candidate-manifest.json')
