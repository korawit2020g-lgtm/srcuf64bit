param([string]$GameGuiPath = '')
$ErrorActionPreference = 'Stop'
$taskRoot = Split-Path -Parent $PSScriptRoot
$encoding = [Text.Encoding]::GetEncoding(28591)
function Read-Code([string]$relative) {
    $text = [IO.File]::ReadAllText((Join-Path $taskRoot $relative), $encoding)
    $text = [regex]::Replace($text, '(?s)/\*.*?\*/', '')
    return [regex]::Replace($text, '(?m)//[^\r\n]*', '')
}
function Require([bool]$condition, [string]$label) {
    if (-not $condition) { throw "FAIL: $label" }
}
$type = Read-Code 'Lib_ClientUI/Interface/PKComboType.cpp'
$header = Read-Code 'Lib_ClientUI/Interface/PKComboType.h'
$display = Read-Code 'Lib_ClientUI/Interface/PKComboDisplay.cpp'
Require ([regex]::Matches($type, 'new CUIControl\b').Count -eq 1) 'one image per announcement'
Require ($type.Contains('SetUseRender ( FALSE )')) 'anchor does not draw a second image'
Require ($type.Contains('SetTransparentOption ( FALSE )')) 'automatic fade disabled'
Require (-not [regex]::IsMatch($type, 'SetFadeOut|SetFadeIn|SetBeginAlpha|XCONTROL_SIZE|fRATIO_ARRAY')) 'no translucent ghost/zoom/fade layers'
Require (-not $header.Contains('m_pXControl')) 'old fifteen-layer state removed'
Require ($type.Contains('m_pImage->SetDiffuseAlpha ( 255 )')) 'reset restores full opacity'
Require ($type.Contains('PKComboMotion::Alpha ( m_fPlayedTime )')) 'live alpha uses tested policy'
Require ($type.Contains('PKComboMotion::SlideOffset ( m_fPlayedTime )')) 'position uses tested slide policy'
Require ($type.Contains('SetLocalPos ( D3DXVECTOR2 ( 0.0f, offset ) )')) 'parent reanchoring preserves motion'
Require ($type.Contains('SetGlobalPos ( D3DXVECTOR2 ( anchor.left, anchor.top + offset ) )')) 'absolute offset prevents accumulated drift'
Require ($type.Contains('if ( fElapsedTime > 0.0f )')) 'negative delta does not reverse animation'
$reset = [regex]::Match($type, '(?ms)^void\s+CPKComboType::RESET\(\).*?^\}')
Require ($reset.Value.Contains('m_fPlayedTime = 0.0f;') -and $reset.Value.Contains('m_bPLAY = false;')) 'replay clears lifetime and playing state'
Require ($reset.Value.Contains('SetVisibleSingle ( FALSE )')) 'stop hides the image immediately'
$stop = [regex]::Match($type, '(?ms)^void CPKComboType::STOP\(\).*?^\}')
Require ($stop.Value.Contains('RESET ();')) 'stop uses the full reset path'
Require ([regex]::IsMatch($display, 'int nIndex = cID - FIRST_BLOOD;\s*STOP \(\);')) 'new announcement replaces previous one'
Require ($display.Contains('for ( int i = 0; i < MAX_KILL; ++i )')) 'all fourteen announcements can be stopped'
$update = [regex]::Match($display, '(?ms)^void CPKComboDisplay::Update\s*\(.*?^\}')
Require (-not $update.Value.Contains('STOP ();')) 'an idle sibling never cancels the active announcement'
$keywords = [regex]::Matches($display, '"(PK_[A-Z_]+)"') | ForEach-Object {$_.Groups[1].Value}
Require ($keywords.Count -eq 14) 'all original announcement bindings retained'
if ($GameGuiPath) {
    $bytes = [IO.File]::ReadAllBytes((Join-Path $GameGuiPath '_inner_playerkilldisplay.xml'))
    $gui = $encoding.GetString($bytes)
    if (-not $gui.Contains('<INTERFACE>')) {
        # Same default Release CCrypt decryption; installed file is read-only.
        for ($index = 0; $index -lt $bytes.Length; ++$index) {
            $bytes[$index] = ((([int]$bytes[$index] - (4561237 -bxor 12656634)) -band 255) -bxor (4561237 -band 255))
        }
        $gui = $encoding.GetString($bytes)
    }
    Require ($gui.Contains('<INTERFACE>')) 'installed GUI readable'
    foreach ($keyword in $keywords) {
        $controls = [regex]::Matches($gui, "(?s)<CONTROL\b[^>]*Id=`"$keyword`"[^>]*>.*?</CONTROL>")
        Require ($controls.Count -eq 1) "installed unique binding $keyword"
        $geometry = [regex]::Match($controls[0].Value, '<WINDOW_POS\b[^>]*W="([0-9.]+)"[^>]*H="([0-9.]+)"')
        Require ($geometry.Success -and [float]$geometry.Groups[1].Value -gt 0 -and [float]$geometry.Groups[2].Value -gt 0) "installed geometry $keyword"
        Require ([regex]::IsMatch($controls[0].Value, '<TEXTURE\b[^>]*>[^<]+\.dds</TEXTURE>')) "original texture $keyword"
    }
}
Write-Output 'PK combo integration: one opaque image, no fades, restart/stop/reanchor, 14 original bindings: PASS (static checks, not a live render test)'
