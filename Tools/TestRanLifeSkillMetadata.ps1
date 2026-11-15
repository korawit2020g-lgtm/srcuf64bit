param(
    [string]$Output='F:\srcuf64bit\test-results\SkillMetadata',
    [ValidateSet('x64','x86','both')][string]$Architecture='both',
    [string]$MirrorRoot='F:\srcuf64bit\no-independent-mirror'
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($root).TrimEnd('\') -ne 'F:\srcuf64bit' -or -not [IO.Path]::GetFullPath($Output).StartsWith('F:\srcuf64bit\',[StringComparison]::OrdinalIgnoreCase)){throw 'F-only reconstruction test'}
$relative='Lib_Client\G-Logic\RanLife\RanLifeSkillMetadata.h'
$mirrorPath=Join-Path $MirrorRoot $relative
$mirrorAvailable=Test-Path -LiteralPath $mirrorPath
if($mirrorAvailable){
    if((Get-FileHash -LiteralPath (Join-Path $root $relative)).Hash -ne
       (Get-FileHash -LiteralPath $mirrorPath).Hash){
        throw "Skill metadata mirror differs: $relative"
    }
}
function Read-Source([string]$relativePath){
    $source=[IO.File]::ReadAllText((Join-Path $root $relativePath))
    $source=[regex]::Replace($source,'(?s)/\*.*?\*/','')
    return [regex]::Replace($source,'(?m)//.*$','')
}
function Find-Enum([string]$source,[string]$name){
    $matches=[regex]::Matches($source,('\benum\s+'+[regex]::Escape($name)+'\s*\{[^}]*\}\s*;'))
    if($matches.Count -ne 1){throw "Expected exactly one production enum $name; found $($matches.Count)"}
    return $matches[0].Value
}
$charSource=Read-Source 'Lib_Client\G-Logic\GLCharDefine.h'
$basicSource=Read-Source 'Lib_Client\G-Logic\GLSkillBasic.h'
$applySource=Read-Source 'Lib_Client\G-Logic\GLSkillApply.h'
$specialSource=Read-Source 'Lib_Client\G-Logic\GLSkillSpecial.h'
$defineSource=Read-Source 'Lib_Client\G-Logic\GLSkillDefine.h'
$constants=[regex]::Match($defineSource,'(?s)namespace\s+SKILL\s*\{\s*(enum\s*\{.*?\}\s*;)')
if(!$constants.Success){throw 'Production SKILL metadata constants not found'}
$definitions=@(
    (Find-Enum $charSource 'EMIMPACT_TAR'),
    (Find-Enum $charSource 'EMIMPACT_REALM'),
    (Find-Enum $charSource 'EMIMPACT_SIDE'),
    (Find-Enum $charSource 'EMSTATE_BLOW'),
    (Find-Enum $charSource 'EMDISORDER'),
    (Find-Enum $charSource 'EMIMPACT_ADDON'),
    (Find-Enum $charSource 'EMSPEC_ADDON'),
    'namespace SKILL {',
    $constants.Groups[1].Value,
    (Find-Enum $basicSource 'EMROLE'),
    (Find-Enum $basicSource 'EMACTION'),
    (Find-Enum $applySource 'EMTYPES'),
    (Find-Enum $specialSource 'EMSPECIALSKILLTYPE'),
    '}'
) -join "`r`n"
if($definitions -match '[^\x00-\x7f]'){throw 'Unexpected non-ASCII text in extracted enum fixture'}
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
if(!(Test-Path -LiteralPath $vc)){throw "Compiler environment not found: $vc"}
$test=Join-Path $root 'Tests\RanLifeSkillMetadataTests.cpp'
$architectures=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
foreach($target in $architectures){
    $targetOutput=Join-Path $Output $target
    New-Item -ItemType Directory -Force -Path $targetOutput | Out-Null
    # Generated build fixture only, never a production header rewrite.
    [IO.File]::WriteAllText((Join-Path $targetOutput 'RanLifeSkillMetadataEnums.inc'),$definitions,[Text.Encoding]::ASCII)
    $exe=Join-Path $targetOutput 'RanLifeSkillMetadataTests.exe'
    $obj=Join-Path $targetOutput 'RanLifeSkillMetadataTests.obj'
    $command='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{2}" "{3}" /Fo"{4}" /Fe"{5}" && "{5}"' -f $vc,$target,$targetOutput,$test,$obj,$exe
    & cmd /d /s /c $command
    if($LASTEXITCODE -ne 0){throw "Skill metadata regression ($target) failed: $LASTEXITCODE"}
    "Skill metadata $target /W4 /WX: PASS"
}
if($mirrorAvailable){'Skill metadata production header mirror: PASS'}
else{"Skill metadata production header mirror: NOT CHECKED (missing $mirrorPath)"}
'Scope: exact production classification header, production enum declarations, mocked metadata field schema; no live casts or skill-data files.'
