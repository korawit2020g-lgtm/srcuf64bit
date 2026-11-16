#requires -Version 5.1
[CmdletBinding()]
param(
    [ValidateSet('Menu','Check','Build','Test','All','Status','Save','Branch')][string]$Task='Menu',
    [ValidateSet('Both','Server','Client')][string]$Target='Both',
    [switch]$ForceCompile,
    [string]$Message='',
    [string]$BranchName='',
    [string]$GameDataRoot=''
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
if(Get-Variable PSNativeCommandUseErrorActionPreference -ErrorAction SilentlyContinue){$PSNativeCommandUseErrorActionPreference=$false}
# Keep the console and native-command pipes on the same encoding in both hosts.
$utf8=New-Object Text.UTF8Encoding($false)
[Console]::InputEncoding=$utf8
[Console]::OutputEncoding=$utf8
$OutputEncoding=$utf8
$root=[IO.Path]::GetFullPath($PSScriptRoot).TrimEnd('\')
$settings=Import-PowerShellDataFile -LiteralPath (Join-Path $root 'Tools\Harness\Settings.psd1')
if(-not $GameDataRoot){$GameDataRoot=$settings.GameDataRoot}
if($root -ne $settings.SourceRoot){throw 'Use the primary source checkout F:\srcuf64bit. The existing build has an F: output fence.'}
$git=(Get-Command git.exe -ErrorAction Stop).Source
$shell=[Diagnostics.Process]::GetCurrentProcess().MainModule.FileName
$script:steps=$null
$script:runFolder=$null

function Invoke-Git {
    param([string[]]$Arguments)
    & $git -C $root @Arguments | ForEach-Object {Write-Host $_}
    if($LASTEXITCODE -ne 0){throw ('Git failed with exit '+$LASTEXITCODE)}
}
function Get-RepoInfo {
    $commit=(& $git -C $root rev-parse --verify HEAD 2>$null | Out-String).Trim()
    $branch=(& $git -C $root branch --show-current | Out-String).Trim()
    $changed=@(& $git -C $root status --porcelain=v1 --untracked-files=normal)
    return [ordered]@{Commit=$commit;Branch=$branch;Dirty=($changed.Count -gt 0)}
}
function Invoke-Check {
    $repo=(& $git -C $root rev-parse --show-toplevel | Out-String).Trim().Replace('/','\')
    if($LASTEXITCODE -ne 0 -or $repo.TrimEnd('\') -ne $root){throw 'This folder is not the primary Git repository.'}
    $required=@('RanOnline-Server-x64.sln','GameClient\GameClient.vcxproj','Build-Reconstructed.ps1',
        'Directory.Build.targets','ReconstructionImportSerial.targets','Tools\Harness\Test-Source.ps1','Tools\Harness\Test-RepositoryInputs.ps1',
        'Tools\Harness\Test-ArmorRewards.ps1','Tests\Fixtures\ArmorRewards\Fixture-Manifest.json',
        '=ZLIB\x64\zlibstat64.lib','=ZLIB\x64\Unzip64.lib','=Library\x64\lzo2.lib','=Lua\x64\lua50.lib',
        'ThirdParty\ServerX64Compat\x64\Release\ServerX64Compat.lib',
        'ThirdParty\Microsoft.DXSDK.D3DX.9.29.952.3\build\native\release\lib\x64\d3dx9.lib',
        'ThirdParty\Microsoft.DXSDK.D3DX.9.29.952.3\build\native\release\lib\x86\d3dx9.lib')
    foreach($relative in $required){
        if(-not(Test-Path -LiteralPath (Join-Path $root $relative) -PathType Leaf)){throw ('Required input missing: '+$relative)}
    }
    foreach($path in @($settings.MSBuild,$settings.VcVarsAll,$settings.Compiler)){
        if(-not(Test-Path -LiteralPath $path -PathType Leaf)){throw ('Required tool missing: '+$path)}
    }
    foreach($relative in @('Dev.ps1','Tools\Harness\Test-Source.ps1','Tools\Harness\Test-ArmorRewards.ps1','Build-Reconstructed.ps1')){
        $tokens=$null;$errors=$null
        [void][Management.Automation.Language.Parser]::ParseFile((Join-Path $root $relative),[ref]$tokens,[ref]$errors)
        if(@($errors).Count){throw ('PowerShell syntax errors: '+$relative)}
    }
    $author=(& $git -C $root config --get user.name | Out-String).Trim()
    $email=(& $git -C $root config --get user.email | Out-String).Trim()
    if(-not $author -or -not $email){throw 'Set repository-local Git user.name and user.email before saving versions.'}
    Invoke-ChildScript -Name 'RepositoryInputs' -Path (Join-Path $root 'Tools\Harness\Test-RepositoryInputs.ps1') -Arguments @('-SourceRoot',$root,'-ReportPath',(Join-Path $script:runFolder 'repository-inputs.json'))
    $script:steps.Add([ordered]@{Step='Check';Status='PASS';SourceRoot=$root;Toolset=$settings.ToolsetVersion;GitAuthor=$author})
    Write-Host ('PASS Check - '+$root)
}
function Invoke-ChildScript {
    param([string]$Name,[string]$Path,[string[]]$Arguments)
    $log=Join-Path $script:runFolder ($Name+'.log')
    & $shell -NoLogo -NoProfile -ExecutionPolicy Bypass -File $Path @Arguments 2>&1 | Tee-Object -FilePath $log | ForEach-Object {Write-Host $_}
    $code=$LASTEXITCODE
    $script:steps.Add([ordered]@{Step=$Name;Status=$(if($code -eq 0){'PASS'}else{'FAIL'});ExitCode=$code;Log=$log})
    if($code -ne 0){throw ($Name+' failed with exit '+$code+'; see '+$log)}
}
function Get-PERecord {
    param([string]$Relative,[int]$Expected)
    $path=Join-Path $root $Relative
    $stream=[IO.File]::OpenRead($path);$reader=New-Object IO.BinaryReader($stream)
    try{
        if($reader.ReadUInt16() -ne 0x5a4d){throw ('Not a PE executable: '+$Relative)}
        $stream.Position=60;$pe=$reader.ReadInt32()
        if($pe -lt 64 -or $pe+6 -gt $stream.Length){throw ('Invalid PE offset: '+$Relative)}
        $stream.Position=$pe
        if($reader.ReadUInt32() -ne 0x4550){throw ('Invalid PE signature: '+$Relative)}
        $machine=$reader.ReadUInt16()
        if($machine -ne $Expected){throw ('Unexpected binary architecture: '+$Relative)}
    }finally{$reader.Dispose();$stream.Dispose()}
    return [ordered]@{File=$path;Machine=('0x{0:X4}' -f $machine);Bytes=(Get-Item -LiteralPath $path).Length;SHA256=(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash}
}
function Invoke-Build {
    # Do not contend with another build writing to the same existing IntDir.
    $busy=@(Get-CimInstance Win32_Process -Filter "Name='MSBuild.exe'" | Where-Object {$_.CommandLine -like ('*'+$root+'*')})
    if($busy.Count){throw 'Another MSBuild is using this source tree. Wait for it to finish, then run again.'}
    $active=@(Get-CimInstance Win32_Process -Filter "Name='MiniA.exe' OR Name='ServerField.exe' OR Name='ServerAgent.exe' OR Name='ServerLogin.exe' OR Name='ServerSession.exe'" | Where-Object {$_.ExecutablePath -and $_.ExecutablePath.StartsWith($root+'\_Bin\',[StringComparison]::OrdinalIgnoreCase)})
    if($active.Count){throw 'A game/server is running directly from _Bin. Close that copy before rebuilding its files.'}
    $arguments=@('-Target',$Target)
    if($ForceCompile){$arguments+='-ForceCompile'}
    Invoke-ChildScript -Name 'Build' -Path (Join-Path $root 'Build-Reconstructed.ps1') -Arguments $arguments
    $artifacts=New-Object 'Collections.Generic.List[object]'
    if($Target -in @('Both','Server')){
        foreach($name in @('ServerAgent.exe','ServerField.exe','ServerLogin.exe','ServerSession.exe','BugTrap.dll')){
            $artifacts.Add((Get-PERecord -Relative ('_Bin\x64\Release\'+$name) -Expected 0x8664))
        }
    }
    if($Target -in @('Both','Client')){
        foreach($name in @('MiniA.exe','BugTrap.dll')){$artifacts.Add((Get-PERecord -Relative ('_Bin\Release\'+$name) -Expected 0x14c))}
    }
    [IO.File]::WriteAllText((Join-Path $script:runFolder 'artifacts.json'),(ConvertTo-Json -InputObject @($artifacts.ToArray()) -Depth 6),$utf8)
    $script:steps.Add([ordered]@{Step='ArtifactArchitectures';Status='PASS';Files=$artifacts.Count;Manifest=(Join-Path $script:runFolder 'artifacts.json')})
}
function Invoke-Tests {
    Invoke-ChildScript -Name 'Tests' -Path (Join-Path $root 'Tools\Harness\Test-Source.ps1') -Arguments @('-SourceRoot',$root,'-Architecture','both','-OutputRoot',(Join-Path $script:runFolder 'tests'),'-VcVarsAll',$settings.VcVarsAll,'-ToolsetVersion',$settings.ToolsetVersion,'-GameDataRoot',$GameDataRoot)
}
function Invoke-Status {
    Invoke-Git -Arguments @('status','--short','--branch')
    Invoke-Git -Arguments @('log','-5','--oneline')
    Invoke-Git -Arguments @('diff','--stat')
    Invoke-Git -Arguments @('diff','--cached','--stat')
    $script:steps.Add([ordered]@{Step='GitStatus';Status='PASS'})
}
function Invoke-Save {
    if([string]::IsNullOrWhiteSpace($Message)){throw 'Provide a version description with -Message.'}
    $before=@(& $git -C $root status --porcelain=v1 --untracked-files=normal)
    if(-not $before.Count){Write-Host 'No changes to save.';return}
    Invoke-Git -Arguments @('status','--short')
    Invoke-Git -Arguments @('add','--all','--','.')
    & $git -C $root diff --cached --quiet
    if($LASTEXITCODE -eq 0){Write-Host 'No tracked source changes to save.';return}
    if($LASTEXITCODE -ne 1){throw 'Cannot inspect staged source changes.'}
    Invoke-Git -Arguments @('commit','-m',$Message)
    $script:steps.Add([ordered]@{Step='GitSave';Status='PASS';Commit=(& $git -C $root rev-parse HEAD | Out-String).Trim()})
}
function Invoke-Branch {
    if($BranchName -notmatch '^[A-Za-z0-9][A-Za-z0-9/_.-]{0,127}$'){throw 'Use a branch name such as fix/monster-wave.'}
    Invoke-Git -Arguments @('check-ref-format','--branch',$BranchName)
    Invoke-Git -Arguments @('switch','-c',$BranchName)
    $script:steps.Add([ordered]@{Step='GitBranch';Status='PASS';Branch=$BranchName})
}
function Invoke-Operation {
    param([string]$Operation)
    $script:steps=New-Object 'Collections.Generic.List[object]'
    $stamp=[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture)
    $script:runFolder=Join-Path $root ('build-logs\harness\runs\'+$stamp+'-'+$Operation)
    New-Item -ItemType Directory -Path $script:runFolder -Force | Out-Null
    $summary=[ordered]@{Task=$Operation;Target=$Target;SourceRoot=$root;StartedUTC=[DateTime]::UtcNow.ToString('o');Source=(Get-RepoInfo);Status='RUNNING';Steps=@();LiveGameTested=$false;DeploymentPerformed=$false;SummaryPath=(Join-Path $script:runFolder 'summary.json')}
    $startedJson=ConvertTo-Json -InputObject $summary -Depth 10
    [IO.File]::WriteAllText($summary.SummaryPath,$startedJson,$utf8)
    [IO.File]::WriteAllText((Join-Path $root 'build-logs\harness\latest.json'),$startedJson,$utf8)
    $success=$false
    try{
        switch($Operation){
            'Check' {Invoke-Check}
            'Build' {Invoke-Check;Invoke-Build}
            'Test' {Invoke-Check;Invoke-Tests}
            'All' {Invoke-Check;Invoke-Build;Invoke-Tests}
            'Status' {Invoke-Status}
            'Save' {Invoke-Save}
            'Branch' {Invoke-Branch}
        }
        $summary.Status='PASS';$success=$true
    }catch{
        $summary.Status='FAIL';$summary['Error']=$_.Exception.Message
        Write-Host ('FAIL: '+$_.Exception.Message) -ForegroundColor Red
    }finally{
        $summary.Steps=@($script:steps.ToArray());$summary['FinishedUTC']=[DateTime]::UtcNow.ToString('o')
        $summary['SummaryPath']=Join-Path $script:runFolder 'summary.json'
        $json=ConvertTo-Json -InputObject $summary -Depth 10
        [IO.File]::WriteAllText($summary.SummaryPath,$json,$utf8)
        [IO.File]::WriteAllText((Join-Path $root 'build-logs\harness\latest.json'),$json,$utf8)
        if($Operation -in @('Build','Test','All')){[IO.File]::WriteAllText((Join-Path $root 'build-logs\harness\latest-validation.json'),$json,$utf8)}
        Write-Host ('Result: '+$summary.Status+' | '+$summary.SummaryPath)
    }
    return $success
}

if($Task -eq 'Menu'){
    do{
        Write-Host ''
        Write-Host 'RAN - F:\srcuf64bit' -ForegroundColor Cyan
        Write-Host '1  Check tools and required files'
        Write-Host '2  Build Server x64 + MiniA x86'
        Write-Host '3  Test source + armor drop / craft / Keep'
        Write-Host '4  Build Server + MiniA, then run ALL tests'
        Write-Host '5  Git status and changed files'
        Write-Host '6  Save ALL source changes to Git'
        Write-Host '7  Create a new Git branch'
        Write-Host '0  Exit'
        $choice=Read-Host 'Select number'
        $operation=switch($choice){'1'{'Check'}'2'{'Build'}'3'{'Test'}'4'{'All'}'5'{'Status'}'6'{'Save'}'7'{'Branch'}default{''}}
        if($operation){
            if($operation -eq 'Save'){$Message=Read-Host 'Commit message (describe your changes)'}
            if($operation -eq 'Branch'){$BranchName=Read-Host 'Branch name (example: fix/monster-wave)'}
            [void](Invoke-Operation -Operation $operation)
        }
    }while($choice -ne '0')
}else{
    if(Invoke-Operation -Operation $Task){exit 0}else{exit 1}
}
