param([string]$Workspace = 'D:\srcuf')
$ErrorActionPreference = 'Stop'
$sourcePath = Join-Path $Workspace 'Lib_Engine\DxCommon\DebugSet.cpp'
$source = [IO.File]::ReadAllText($sourcePath, [Text.Encoding]::GetEncoding(28591))
$begin = $source.IndexOf('void ToLogFile (', [StringComparison]::Ordinal)
$end = $source.IndexOf('void ClearFile (', $begin, [StringComparison]::Ordinal)
if ($begin -lt 0 -or $end -le $begin) { throw 'Cannot locate ToLogFile.' }
$function = $source.Substring($begin, $end - $begin)
$classification = $function.IndexOf('const bool repeatDiagnostic =', [StringComparison]::Ordinal)
if ($classification -lt 0) { throw 'Repeated diagnostic classification is missing.' }
if ($function.Substring(0, $classification) -match '\breturn\s*;') {
    throw 'A diagnostic category is still muted before repeat classification.'
}
foreach ($category in @('[INTERFACE] ', 'ERROR : SGENITEM::LOADFILE()',
    'ERROR : SaleInvenLoadFile()', 'File Open GenerateSetBonus.ini',
    'DxSkinMesh9::RenderDefault()', 'TextureManager::LoadTexture()', 'apply num')) {
    if (-not $function.Contains($category)) { throw "Repeat classification missing: $category" }
}
if (-not $function.Contains('if(repeatDiagnostic && !DiagnosticLogOnce::First(szBuffer)) return;')) {
    throw 'Existing diagnostic deduplication changed.'
}
if (-not $function.Contains('fprintf ( fp, "[%s] %s\n", strTIME.c_str(), szBuffer );')) {
    throw 'Timestamped log writer changed.'
}
$pathSource = [IO.File]::ReadAllText((Join-Path $Workspace 'Lib_Engine\DxResponseMan.cpp'),
    [Text.Encoding]::GetEncoding(28591))
if (-not $pathSource.Contains('CDebugSet::OneTimeSceneInit ( szPROFILE, true );') -or
    $pathSource.Contains('GameErrorLogPath::Prepare(') -or -not $pathSource.Contains('CSIDL_PERSONAL')) {
    throw 'Documents ErrorLog routing is missing.'
}
$diagnostic = [IO.File]::ReadAllText((Join-Path $Workspace 'Lib_Engine\DxCommon\DiagnosticLogOnce.h'))
if ($diagnostic.Contains('fopen(path,"wt")') -or -not $diagnostic.Contains('fopen(path,"at")')) {
    throw 'Diagnostic initialization still truncates previous errors.'
}
$crash = [IO.File]::ReadAllText((Join-Path $Workspace 'Lib_Engine\Utils\MinBugTrap.cpp'),
    [Text.Encoding]::GetEncoding(28591))
if (-not $crash.Contains('ClientTwoLogPolicy::EnableClient()') -or $crash.Contains('BTA_SAVEREPORT')) {
    throw 'MiniA two-file policy is missing or automatic crash archives still enabled.'
}
Write-Output 'PASS: categories/deduplication/timestamps retained; Documents routing, history preservation and two-file MiniA policy present.'
