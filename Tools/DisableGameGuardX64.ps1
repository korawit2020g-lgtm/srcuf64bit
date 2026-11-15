$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
if ([IO.Path]::GetFullPath($root).TrimEnd('\') -ne 'F:\srcuf64bit') { throw 'Reconstruction F tree only' }
$encoding = [System.Text.Encoding]::GetEncoding(28591)

function Read-LegacyFile([string]$relativePath) {
    $path = [IO.Path]::GetFullPath((Join-Path $root $relativePath))
    if (-not $path.StartsWith($root+'\', [StringComparison]::OrdinalIgnoreCase)) { throw 'Outside F tree' }
    if ((Get-Item -LiteralPath $path).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Reparse point' }
    $encoding.GetString([IO.File]::ReadAllBytes($path)).Replace("`r`n", "`n")
}

function Write-LegacyFile([string]$relativePath, [string]$text) {
    $path = [IO.Path]::GetFullPath((Join-Path $root $relativePath))
    if (-not $path.StartsWith($root+'\', [StringComparison]::OrdinalIgnoreCase)) { throw 'Outside F tree' }
    if ((Get-Item -LiteralPath $path).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Reparse point' }
    [System.IO.File]::WriteAllBytes($path, $encoding.GetBytes($text.Replace("`r`n", "`n").Replace("`n", "`r`n")))
}

function Replace-Required([string]$text, [string]$old, [string]$new, [string]$label) {
    if ($text.Contains($new)) { return $text }
    if (-not $text.Contains($old)) { throw "Expected text was not found: $label" }
    return $text.Replace($old, $new)
}

$globalPath = 'Lib_Network\s_NetGlobal.h'
$text = Read-LegacyFile $globalPath
$old = "// nProtect GameGuard Server module`n#include `"ggsrv.h`""
$new = @"
// nProtect GameGuard Server module
#include "ggsrv.h"

// The available GameGuard SDK is Win32-only. Keep Win32 behavior unchanged,
// and disable the server authentication module for x64 until an x64 SDK is supplied.
#if defined(_WIN64) && !defined(RAN_ENABLE_GAMEGUARD_X64)
#define RAN_SERVER_NO_GAMEGUARD
#endif
"@
$text = Replace-Required $text $old $new 's_NetGlobal.h x64 switch'
$old = '#pragma comment (lib, "ggsrvlib.lib") // nProtect GameGuard server library'
$new = "#if !defined(RAN_SERVER_NO_GAMEGUARD)`n$old`n#endif"
$text = Replace-Required $text $old $new 's_NetGlobal.h GameGuard library guard'
Write-LegacyFile $globalPath $text

$userPath = 'Lib_Network\s_CNetUser.h'
$text = Read-LegacyFile $userPath
if (-not $text.Contains('class CDisabledGameGuardAuth')) {
    $old = "protected:`n`tCCSAuth2            m_csa;"
    $new = @"
#if defined(RAN_SERVER_NO_GAMEGUARD)
    class CDisabledGameGuardAuth
    {
    public:
        GG_AUTH_DATA m_AuthQuery;
        GG_AUTH_DATA m_AuthAnswer;

        CDisabledGameGuardAuth()
        {
            ::ZeroMemory(&m_AuthQuery, sizeof(m_AuthQuery));
            ::ZeroMemory(&m_AuthAnswer, sizeof(m_AuthAnswer));
        }

        void Init() {}
        void Close() {}
        DWORD GetAuthQuery() { return ERROR_SUCCESS; }
        DWORD CheckAuthAnswer() { return ERROR_SUCCESS; }
    };
#endif

protected:
#if defined(RAN_SERVER_NO_GAMEGUARD)
    CDisabledGameGuardAuth m_csa;
#else
	CCSAuth2            m_csa;
#endif
"@
    $text = Replace-Required $text $old $new 's_CNetUser.h disabled auth class'
}
$text = $text.Replace('#endif ///< nProtect GameGuard', '#endif // RAN_SERVER_NO_GAMEGUARD')
Write-LegacyFile $userPath $text

function Disable-ServerGameGuard {
    param(
        [Parameter(Mandatory = $true)][string]$RelativePath,
        [Parameter(Mandatory = $true)][string]$DisabledLogCall,
        [Parameter(Mandatory = $true)][string]$AuthOffTail
    )

    $text = (Read-LegacyFile $RelativePath).Replace("`r`n", "`n")

    # Repair the exact malformed tokens produced by the first mixed-newline draft.
    $text = $text.Replace("`tDW#if defined(RAN_SERVER_NO_GAMEGUARD)", '#if defined(RAN_SERVER_NO_GAMEGUARD)')
    $text = $text.Replace("#else`nORD dwGGErrCode = ERROR_SUCCESS;", "#else`n`tDWORD dwGGErrCode = ERROR_SUCCESS;")
    $text = $text.Replace("`tdwGGErrCode = InitGameguardAuth (`"`", 1000, FALSE, 0x03);`n#endif`n`tif", "`tdwGGErrCode = InitGameguardAuth (`"`", 1000, FALSE, 0x03);`n`tif")

    if (-not $text.Contains('GameGuard disabled for x64 server build')) {
        $initLine = "`tDWORD dwGGErrCode = ERROR_SUCCESS;"
        if (-not $text.Contains($initLine)) { throw "GameGuard init line was not found: $RelativePath" }
        $preamble = "#if defined(RAN_SERVER_NO_GAMEGUARD)`n`t" + $DisabledLogCall.Replace("`r`n", "`n") + "`n#else`n$initLine"
        $text = $text.Replace($initLine, $preamble)
    }

    if (-not $text.Contains("$AuthOffTail`n`t}`n#endif")) {
        $oldTail = "$AuthOffTail`n`t}"
        if (-not $text.Contains($oldTail)) { throw "GameGuard init tail was not found: $RelativePath" }
        $text = $text.Replace($oldTail, "$oldTail`n#endif")
    }

    $malformedCleanup = "`t#if !defined(RAN_SERVER_NO_GAMEGUARD)`nif (`n#endifm_bGameGuardInit == true)"
    $text = $text.Replace($malformedCleanup, "#if !defined(RAN_SERVER_NO_GAMEGUARD)`n`tif (m_bGameGuardInit == true)")

    $cleanupCore = "`tif (m_bGameGuardInit == true)`n`t{`n`t`tCleanupGameguardAuth();"
    if (-not $text.Contains("#if !defined(RAN_SERVER_NO_GAMEGUARD)`n$cleanupCore")) {
        if (-not $text.Contains($cleanupCore)) { throw "GameGuard cleanup block was not found: $RelativePath" }
        $text = $text.Replace($cleanupCore, "#if !defined(RAN_SERVER_NO_GAMEGUARD)`n$cleanupCore")
    }

    $cleanupEnd = if ($RelativePath.Contains('Field')) {
        "`t`tCleanupGameguardAuth();`t`t`n`t}"
    }
    else {
        "`t`tCleanupGameguardAuth();`n`t}"
    }
    if (-not $text.Contains("$cleanupEnd`n#endif")) {
        if (-not $text.Contains($cleanupEnd)) { throw "GameGuard cleanup end was not found: $RelativePath" }
        $text = $text.Replace($cleanupEnd, "$cleanupEnd`n#endif")
    }

    Write-LegacyFile $RelativePath $text.Replace("`n", "`r`n")
}

$agentDisabled = @"
m_bGameGuardInit = false;
	m_bGameGuardAuth = false;
	CConsoleMessage::GetInstance()->WriteFile(
		_T("INFO:GameGuard disabled for x64 server build") );
"@
$agentTail = @"
			CConsoleMessage::GetInstance()->WriteFile(
				_T("INFO:nProtect GameGuard Auth OFF") );
		}
"@
Disable-ServerGameGuard 'Lib_Network\s_CAgentServer.cpp' $agentDisabled $agentTail

$fieldDisabled = @"
m_bGameGuardInit = false;
	m_bGameGuardAuth = false;
	CConsoleMessage::GetInstance()->Write(
		_T("GameGuard disabled for x64 server build"));
"@
$fieldTail = @"
			CConsoleMessage::GetInstance()->Write(
		                                          _T("nProtect GameGuard Auth OFF"));
		}
"@
Disable-ServerGameGuard 'Lib_Network\s_CFieldServer.cpp' $fieldDisabled $fieldTail

Write-Host 'GameGuard is disabled for x64 server builds. Win32 behavior is unchanged.'
