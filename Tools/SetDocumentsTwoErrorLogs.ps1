param([string]$Workspace='D:\srcuf', [string]$PackageRoot='D:\srcuf\_Package\DocumentsTwoLogs-20261012')
$ErrorActionPreference='Stop'
$enc=[Text.Encoding]::GetEncoding(28591)
$nl=[Environment]::NewLine
$plan=@()
function Edit-LegacyFile([string]$Relative, [scriptblock]$Transform) {
    $source=Join-Path $Workspace $Relative
    $bytes=[IO.File]::ReadAllBytes($source)
    $text=$enc.GetString($bytes)
    $updated=& $Transform $text
    $backup=Join-Path $PackageRoot "Before\$Relative"
    if(Test-Path -LiteralPath $backup){throw "Backup exists: $backup"}
    $script:plan += [pscustomobject]@{Source=$source;Backup=$backup;Bytes=$bytes;Updated=$enc.GetBytes($updated)}
}
function Exact([string]$Text,[string]$Old,[string]$New) {
    $Old=$Old -replace '\r?\n',$nl
    $New=$New -replace '\r?\n',$nl
    $index=$Text.IndexOf($Old,[StringComparison]::Ordinal)
    if($index -lt 0 -or $index -ne $Text.LastIndexOf($Old,[StringComparison]::Ordinal)){throw "Missing/ambiguous source anchor: $($Old.Substring(0,[Math]::Min(70,$Old.Length)))"}
    return $Text.Remove($index,$Old.Length).Insert($index,$New)
}
Edit-LegacyFile 'Lib_Engine\DxResponseMan.cpp' {
    param($text)
    $text=Exact $text '#include "./DxCommon/GameErrorLogPath.h"' '#include "./DxCommon/ClientTwoLogPolicy.h"'
    $old=@'
	char szGameErrorPath[MAX_PATH] = {0};
	bool bGameErrorPath = GameErrorLogPath::Prepare(szAppPath, szGameErrorPath, MAX_PATH);
	DWORD dwErrorPathFailure = bGameErrorPath ? ERROR_SUCCESS : GetLastError();
	CDebugSet::OneTimeSceneInit ( szPROFILE, true, bGameErrorPath ? szGameErrorPath : NULL );
	if ( !bGameErrorPath )
		CDebugSet::ToLogFile("[ERRORLOG] Cannot create game Data\\ErrorLog (error=%lu); using existing profile log directory.", dwErrorPathFailure);
'@
    $new=@'
	// Only two client log files under the existing Documents profile.
	CDebugSet::OneTimeSceneInit ( szPROFILE, true );
'@
    Exact $text $old $new
}
Edit-LegacyFile 'Lib_Engine\Utils\MinBugTrap.cpp' {
    param($text)
    $text=Exact $text '#include "../DxCommon/GameErrorLogPath.h"' '#include "../DxCommon/ClientTwoLogPolicy.h"'
    $old=@'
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
    $new=@'
	// Stop automatic crash archives; retain original crash handler/dialog.
	if ( strAppName == "MiniA" ) ClientTwoLogPolicy::EnableClient();
'@
    Exact $text $old $new
}
Edit-LegacyFile 'Lib_Engine\DxCommon\DebugSet.cpp' {
    param($text)
    $text=Exact $text '#include "DiagnosticLogOnce.h"' ('#include "DiagnosticLogOnce.h"'+$nl+'#include "ClientTwoLogPolicy.h"')
    $tab=[string][char]9
    $old=$tab+'void ToFile ( const char *szFileName, const char *szFormat, ... )'+$nl+$tab+'{'
    $new=@'
	void ToFile ( const char *szFileName, const char *szFormat, ... )
	{
		if ( ClientTwoLogPolicy::Limited() )
		{
			szFileName = ClientTwoLogPolicy::Canonical(szFileName);
			if ( !szFileName ) return;
		}
'@
    $text=Exact $text $old $new
    foreach($signature in @(
        'void ToTracingFile ( const char *szAccountName, const char *szFormat, ... )',
        'void ToHackingFile( const char *szFormat, ... )',
        'void ToBillionUpdateFile( const char *szFormat, ... )',
        'void ClearFile ( const char *szFileName )',
        'void TempOnOff( bool bOn, const char* szFileName )'
    )){
        $old=$tab+$signature+$nl+$tab+'{'
        $text=Exact $text $old ($old+$nl+$tab+$tab+'if ( ClientTwoLogPolicy::Limited() ) return;')
    }
    $old=$tab+'void ToFileWithTime ( const char* szFileName, const char* szFormat, ... )'+$nl+$tab+'{'
    $new=@'
	void ToFileWithTime ( const char* szFileName, const char* szFormat, ... )
	{
		if ( ClientTwoLogPolicy::Limited() )
		{
			szFileName = ClientTwoLogPolicy::Canonical(szFileName);
			if ( !szFileName ) return;
		}
'@
    $text=Exact $text $old $new
    $text=Exact $text 'strFileName = "log.txt";' 'strFileName = ClientTwoLogPolicy::Limited() ? "ErrorCode.txt" : "log.txt";'
    foreach($kind in @('Version','File','Code')){
        $variable="m_bError$($kind)_WriteLog"
        $text=[regex]::Replace($text,"($variable\s*=\s*)bWriteLog;",'$1(ClientTwoLogPolicy::Limited() || bWriteLog);')
        $target=if($kind -eq 'File'){'ErrorFile.txt'}else{'ErrorCode.txt'}
        $oldCall='ToFile( strError'+$kind+'_LogFileName.c_str(), "%s", szTempChar );'
        $newCall='ToFile( ClientTwoLogPolicy::Limited() ? "'+$target+'" : strError'+$kind+'_LogFileName.c_str(), "%s", szTempChar );'
        $count=([regex]::Matches($text,[regex]::Escape($oldCall))).Count
        $expected=if($kind -eq 'Version'){2}else{1}
        if($count -ne $expected){throw "Error writer call count differs: $kind"}
        $text=$text.Replace($oldCall,$newCall)
    }
    $text
}
foreach($item in $plan){
    New-Item -ItemType Directory -Path (Split-Path -Parent $item.Backup) -Force | Out-Null
    [IO.File]::WriteAllBytes($item.Backup,$item.Bytes)
    [IO.File]::WriteAllBytes($item.Source,$item.Updated)
    if($enc.GetString([IO.File]::ReadAllBytes($item.Source)) -cne $enc.GetString($item.Updated)){throw 'Source read-back mismatch'}
    Write-Output "Updated inspected blocks; retained legacy encoding: $($item.Source)"
}
