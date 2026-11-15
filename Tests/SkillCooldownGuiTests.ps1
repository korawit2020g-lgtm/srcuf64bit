param([string]$GameGuiPath = '')
$ErrorActionPreference = 'Stop'
$taskRoot = Split-Path -Parent $PSScriptRoot
$sourceEncoding = [Text.Encoding]::GetEncoding(28591)
function Require([bool]$condition, [string]$label) {
    if (-not $condition) { throw "FAIL: $label" }
}
function Check-Controls([string]$guiText, [string]$label) {
    foreach ($suffix in @('', '33')) {
        $sourcePath = Join-Path $taskRoot "Lib_ClientUI/Interface/SkillImage$suffix.cpp"
        $source = [IO.File]::ReadAllText($sourcePath, $sourceEncoding)
        $baseId = "RNSKILL_IMAGE_PROGRESS$suffix"
        Require ($source.Contains("CreateSub ( this, `"$baseId`" )")) "$label base binding $baseId"
        Require ($source.Contains("CreateOverImage ( `"${baseId}_OVER`" )")) "$label overlay binding $baseId"
        Require ($source.Contains('SetOverImageUseRender ( TRUE )')) "$label textureless overlay enabled"
        foreach ($id in @($baseId, "${baseId}_OVER")) {
            $controls = [regex]::Matches($guiText, "(?s)<CONTROL\b[^>]*Id=`"$id`"[^>]*>.*?</CONTROL>")
            Require ($controls.Count -eq 1) "$label unique GUI control $id"
            $window = [regex]::Match($controls[0].Value, '<WINDOW_POS\b[^>]*W="([0-9.]+)"[^>]*H="([0-9.]+)"')
            Require $window.Success "$label geometry $id"
            Require ([float]$window.Groups[1].Value -gt 0 -and [float]$window.Groups[2].Value -gt 0) "$label nonzero geometry $id"
        }
    }
}
$repoGui = [IO.File]::ReadAllText((Join-Path $taskRoot '=Document/GUI/uiinnercfg01.xml'), $sourceEncoding)
Check-Controls $repoGui 'repository'
if ($GameGuiPath) {
    $bytes = [IO.File]::ReadAllBytes((Join-Path $GameGuiPath 'uiinnercfg01.xml'))
    # Same default Release CCrypt::Decryption as Lib_Engine/Crypt.h/.cpp.
    for ($index = 0; $index -lt $bytes.Length; ++$index) {
        $bytes[$index] = ((([int]$bytes[$index] - (4561237 -bxor 12656634)) -band 255) -bxor (4561237 -band 255))
    }
    $gameGui = $sourceEncoding.GetString($bytes)
    Require ($gameGui.Contains('<INTERFACE>')) 'game GUI default Release decryption'
    Check-Controls $gameGui 'installed game (read-only)'
}
Write-Output 'Skill cooldown GUI bindings and nonzero overlay geometry: PASS (static checks, not a render test)'
