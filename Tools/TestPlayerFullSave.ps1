param(
    [string]$Output='D:\srcuf\_Build\Player-FullSave-Tests',
    [ValidateSet('x86','x64','both')][string]$Architecture='both',
    [string]$Before='D:\srcuf\_Package\OfflinePlayer\P1-SaveReconnect-20261020\Before'
)
$ErrorActionPreference='Stop'
$saveRoot=Split-Path -Parent $PSScriptRoot
$saveLatin=[Text.Encoding]::GetEncoding(28591)
function Read-SaveSource([string]$Path) {
    $saveText=$saveLatin.GetString([IO.File]::ReadAllBytes($Path))
    return [regex]::Replace([regex]::Replace($saveText,'(?s)/\*.*?\*/',''),'(?m)//[^\r\n]*','')
}
function Get-SaveMethod([string]$Source,[string]$Pattern,[int]$Occurrence=0) {
    $saveMatches=[regex]::Matches($Source,$Pattern)
    if($saveMatches.Count -le $Occurrence){throw "Actual method not found: $Pattern [$Occurrence]"}
    $saveStart=$saveMatches[$Occurrence].Index
    $saveBrace=$Source.IndexOf('{',$saveStart)
    $saveDepth=0
    for($saveAt=$saveBrace;$saveAt -lt $Source.Length;++$saveAt){
        if($Source[$saveAt] -eq '{'){++$saveDepth}
        elseif($Source[$saveAt] -eq '}'){
            --$saveDepth
            if($saveDepth -eq 0){return $Source.Substring($saveStart,$saveAt-$saveStart+1)}
        }
    }
    throw "Unbalanced method: $Pattern"
}
function Get-SaveMethods([string]$Root) {
    $saveSupervisor=Read-SaveSource (Join-Path $Root 'Lib_Network\s_COdbcSupervisor.cpp')
    $saveCharacter=Read-SaveSource (Join-Path $Root 'Lib_Network\s_COdbcGameChaSave.cpp')
    $saveInventory=Read-SaveSource (Join-Path $Root 'Lib_Network\s_COdbcGameInven.cpp')
    return @(
        (Get-SaveMethod $saveSupervisor 'int\s+COdbcSupervisor::ExecuteSQLChecked\('),
        (Get-SaveMethod $saveSupervisor 'int\s+COdbcSupervisor::WriteImage\(' 0),
        (Get-SaveMethod $saveSupervisor 'int\s+COdbcSupervisor::WriteImage\(' 1),
        (Get-SaveMethod $saveInventory 'int\s+COdbcManager::WriteUserInven\('),
        (Get-SaveMethod $saveCharacter 'int\s+COdbcManager::SaveCharacter\(')
    ) -join "`n`n"
}
$savePrimary=Get-SaveMethods $saveRoot
$saveMirror=Get-SaveMethods 'D:\srcuf64bit'
# Preserve existing Win32/Win64 indicator-width differences, never copy root over mirror.
$savePrimaryNormalized=$savePrimary.Replace('SQLINTEGER cbBinaryParam','SQLLEN cbBinaryParam').Replace('SQLINTEGER  lSize=0, lTotalSize=0;','SQLLEN lSize=0; SQLINTEGER lTotalSize=0;')
if($savePrimaryNormalized -cne $saveMirror){throw 'Actual full-save root/mirror methods unexpectedly differ'}
$saveLegacy=Get-SaveMethod (Read-SaveSource (Join-Path $Before 'srcuf\Lib_Network\s_COdbcGameChaSave.cpp')) 'int\s+COdbcManager::SaveCharacter\('
$saveLegacy=$saveLegacy.Replace('COdbcManager::SaveCharacter(','COdbcManager::SaveCharacterLegacy(')
$saveRelativeFiles=@('Lib_Network\s_COdbcGameChaSave.cpp','Lib_Network\s_COdbcGameInven.cpp','Lib_Network\s_COdbcSupervisor.cpp','Lib_Network\s_COdbcSupervisor.h')
foreach($saveSourceRoot in @($saveRoot,'D:\srcuf64bit')) {
    foreach($saveRelative in $saveRelativeFiles) {
        $savePath=Join-Path $saveSourceRoot $saveRelative
        $saveBeforePath=Join-Path (Join-Path $Before (Split-Path -Leaf $saveSourceRoot)) $saveRelative
        $saveBeforeBytes=[IO.File]::ReadAllBytes($saveBeforePath)
        $saveAfterBytes=[IO.File]::ReadAllBytes($savePath)
        $saveBeforeHigh=[byte[]]@($saveBeforeBytes|Where-Object {$_ -ge 128})
        $saveAfterHigh=[byte[]]@($saveAfterBytes|Where-Object {$_ -ge 128})
        if([Convert]::ToBase64String($saveBeforeHigh) -cne [Convert]::ToBase64String($saveAfterHigh)) {
            throw "Original non-ASCII bytes changed: $savePath"
        }
        $saveAfterText=$saveLatin.GetString($saveAfterBytes)
        if($saveAfterText -match '(?<!\r)\n|\r(?!\n)'){throw "Original CRLF convention changed: $savePath"}
        $saveCheck=@(& git -c core.autocrlf=false -c core.whitespace=blank-at-eol,blank-at-eof,space-before-tab,cr-at-eol diff --no-index --check -- $saveBeforePath $savePath 2>&1)
        if($LASTEXITCODE -gt 1 -or $saveCheck.Count -gt 0){throw "Diff whitespace check failed: $savePath $saveCheck"}
        $saveDiff=@(& git -c core.autocrlf=false diff --no-index --no-color --unified=0 -- $saveBeforePath $savePath 2>&1)
        if($LASTEXITCODE -gt 1){throw "Cannot inspect diff: $savePath"}
        foreach($saveLine in $saveDiff){
            if($saveLine -match '^[+-](?![+-]{2})' -and $saveLine -match '[^\x00-\x7f]'){
                throw "Non-ASCII changed line: $savePath $saveLine"
            }
        }
    }
}
'All 8 source targets: ASCII-only changed lines; original high-byte sequences/CRLF retained; root/mirror method contract matches.'
$saveVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
if(!(Test-Path -LiteralPath $saveVC)){throw "Compiler environment not found: $saveVC"}
$saveArchitectures=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
$saveConfigurations=@(
    @{Name='Normal';Defines=''},
    @{Name='VN';Defines='/DVN_PARAM'},
    @{Name='TW';Defines='/DTW_PARAM'},
    @{Name='VN-TW';Defines='/DVN_PARAM /DTW_PARAM'}
)
foreach($saveArchitecture in $saveArchitectures){
    $saveMethods=if($saveArchitecture -eq 'x64'){$saveMirror}else{$savePrimary}
    foreach($saveConfiguration in $saveConfigurations){
        $saveDirectory=Join-Path (Join-Path $Output $saveArchitecture) $saveConfiguration.Name
        New-Item -ItemType Directory -Force -Path $saveDirectory|Out-Null
        [IO.File]::WriteAllText((Join-Path $saveDirectory 'PlayerFullSaveUnderTest.inc'),$saveMethods+"`n`n"+$saveLegacy,(New-Object Text.UTF8Encoding($false)))
        $saveExe=Join-Path $saveDirectory 'PlayerFullSaveTests.exe'
        $saveTest=Join-Path $saveRoot 'Tests\PlayerFullSaveTests.cpp'
        # C4100/C4189 are pre-existing unused parameters/locals in extracted legacy methods.
        # C4996 is the intentionally retained legacy std::strstream overload.
        $saveCommand='call "{0}" {1} >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /wd4100 /wd4189 /wd4996 {2} /I"{3}" "{4}" /Fo"{3}\PlayerFullSaveTests.obj" /Fe"{5}" && "{5}"' -f $saveVC,$saveArchitecture,$saveConfiguration.Defines,$saveDirectory,$saveTest,$saveExe
        & cmd /d /s /c $saveCommand
        if($LASTEXITCODE -ne 0){throw "Actual full-save injection $saveArchitecture $($saveConfiguration.Name) failed"}
    }
}
'Scope: exact SaveCharacter/WriteUserInven/WriteImage (both overloads)/ExecuteSQLChecked bodies, fake serializers and ODBC failures. No live DB, full server build, deployment or multi-statement atomicity claim.'
