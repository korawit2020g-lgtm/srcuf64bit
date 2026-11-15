param(
    [string]$Workspace = 'D:\srcuf',
    [string]$PackageRoot = 'D:\srcuf\_Package\DataErrorLogging-20261012'
)
$ErrorActionPreference = 'Stop'
$legacyEncoding = [Text.Encoding]::GetEncoding(28591)
$patches = @()
function Add-ExactReplacement([string]$Relative, [string]$Old, [string]$New) {
    $script:patches += [pscustomobject]@{ Relative = $Relative; Old = $Old; New = $New }
}

Add-ExactReplacement 'Lib_Engine\DxCommon\DebugSet.h' `
    'HRESULT OneTimeSceneInit ( const char *pszFullDir, bool bLogFileFinalOpen=false );' `
    "HRESULT OneTimeSceneInit ( const char *pszFullDir, bool bLogFileFinalOpen=false );`r`n`tHRESULT OneTimeSceneInit ( const char *pszFullDir, bool bLogFileFinalOpen, const char *szLogDirectory );"
Add-ExactReplacement 'Lib_Engine\DxCommon\DebugSet.cpp' `
    "HRESULT`tOneTimeSceneInit ( const char *szAppPath, bool bLogFileFinalOpen )" `
    "HRESULT`tOneTimeSceneInit ( const char *szAppPath, bool bLogFileFinalOpen )`r`n`t{`r`n`t`treturn OneTimeSceneInit(szAppPath, bLogFileFinalOpen, NULL);`r`n`t}`r`n`r`n`tHRESULT`tOneTimeSceneInit ( const char *szAppPath, bool bLogFileFinalOpen, const char *szLogDirectory )"
$oldDebugPath = @'
		StringCchCopy( m_szFullDir, MAX_PATH, szAppPath );
		StringCchCat( m_szFullDir, MAX_PATH, SUBPATH::DEBUGINFO_ROOT );
		CreateDirectory ( m_szFullDir, NULL );
'@
$newDebugPath = @'
		if ( szLogDirectory && *szLogDirectory )
		{
			StringCchCopy( m_szFullDir, MAX_PATH, szLogDirectory );
			size_t length = strlen(m_szFullDir);
			if ( length && m_szFullDir[length-1]!='\\' && m_szFullDir[length-1]!='/' )
				StringCchCat( m_szFullDir, MAX_PATH, "\\" );
		}
		else
		{
			StringCchCopy( m_szFullDir, MAX_PATH, szAppPath );
			StringCchCat( m_szFullDir, MAX_PATH, SUBPATH::DEBUGINFO_ROOT );
		}
		CreateDirectory ( m_szFullDir, NULL );
'@
Add-ExactReplacement 'Lib_Engine\DxCommon\DebugSet.cpp' $oldDebugPath $newDebugPath
Add-ExactReplacement 'Lib_Engine\DxResponseMan.cpp' '#include "./DxCommon/DxFontMan.h"' `
    "#include `"./DxCommon/DxFontMan.h`"`r`n#include `"./DxCommon/GameErrorLogPath.h`""
$newInit = @'
	char szGameErrorPath[MAX_PATH] = {0};
	bool bGameErrorPath = GameErrorLogPath::Prepare(szAppPath, szGameErrorPath, MAX_PATH);
	DWORD dwErrorPathFailure = bGameErrorPath ? ERROR_SUCCESS : GetLastError();
	CDebugSet::OneTimeSceneInit ( szPROFILE, true, bGameErrorPath ? szGameErrorPath : NULL );
	if ( !bGameErrorPath )
		CDebugSet::ToLogFile("[ERRORLOG] Cannot create game Data\\ErrorLog (error=%lu); using existing profile log directory.", dwErrorPathFailure);
'@
Add-ExactReplacement 'Lib_Engine\DxResponseMan.cpp' "`tCDebugSet::OneTimeSceneInit ( szPROFILE, true );" $newInit
Add-ExactReplacement 'Lib_Engine\Utils\MinBugTrap.cpp' '#include "./MinBugTrap.h"' `
    "#include `"./MinBugTrap.h`"`r`n#include `"../DxCommon/GameErrorLogPath.h`""
$newCrash = @'
	BT_SetAppName( strApp.c_str() );
	// MiniA crash reports stay local; server/editor BugTrap behavior is unchanged.
	if ( strAppName == "MiniA" )
	{
		char szCrashDirectory[MAX_PATH] = {0};
		if ( GameErrorLogPath::PrepareCrash(szCrashDirectory, MAX_PATH) )
		{
			BT_SetReportFilePath(szCrashDirectory);
			BT_SetActivityType(BTA_SAVEREPORT);
		}
	}
'@
Add-ExactReplacement 'Lib_Engine\Utils\MinBugTrap.cpp' "`tBT_SetAppName( strApp.c_str() );" $newCrash

$plan = @()
foreach ($group in ($patches | Group-Object Relative)) {
    $sourcePath = Join-Path $Workspace $group.Name
    $raw = [IO.File]::ReadAllBytes($sourcePath)
    $text = $legacyEncoding.GetString($raw)
    foreach ($patch in $group.Group) {
        # Normalize only replacement block newlines. Keep all unrelated bytes.
        $old = ($patch.Old -replace '\r?\n', "`r`n")
        $new = ($patch.New -replace '\r?\n', "`r`n")
        $index = $text.IndexOf($old, [StringComparison]::Ordinal)
        if ($index -lt 0 -or $text.LastIndexOf($old, [StringComparison]::Ordinal) -ne $index) {
            throw "Source anchor missing/ambiguous: $($group.Name)"
        }
        $text = $text.Remove($index, $old.Length).Insert($index, $new)
    }
    $backup = Join-Path (Join-Path $PackageRoot 'Before') $group.Name
    if (Test-Path -LiteralPath $backup) { throw "Backup already exists: $backup" }
    $plan += [pscustomobject]@{ Source = $sourcePath; Backup = $backup; Original = $raw; Updated = $legacyEncoding.GetBytes($text) }
}
foreach ($item in $plan) {
    New-Item -ItemType Directory -Path (Split-Path -Parent $item.Backup) -Force | Out-Null
    [IO.File]::WriteAllBytes($item.Backup, $item.Original)
    [IO.File]::WriteAllBytes($item.Source, $item.Updated)
    if ($legacyEncoding.GetString([IO.File]::ReadAllBytes($item.Source)) -ne $legacyEncoding.GetString($item.Updated)) {
        throw "Source read-back mismatch: $($item.Source)"
    }
    Write-Output "Updated exact ASCII blocks; preserved legacy bytes: $($item.Source)"
}
