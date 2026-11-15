$ErrorActionPreference = 'Stop'
$encoding = New-Object System.Text.UTF8Encoding($false)
$projects = @('ServerSession','ServerLogin','ServerField','ServerAgent')
$old = 'dsound.lib;dinput8.lib;d3d9.lib;dxguid.lib;dbghelp.lib;winmm.lib;imm32.lib;version.lib;%(AdditionalDependencies)'
$new = 'dsound.lib;dinput8.lib;d3d9.lib;dxguid.lib;..\=Library\x64\lzo2.lib;dbghelp.lib;winmm.lib;imm32.lib;version.lib;%(AdditionalDependencies)'
foreach ($name in $projects) {
    $path = "D:\srcuf64bit\$name\$name.vcxproj"
    $text = [System.IO.File]::ReadAllText($path)
    if ([regex]::Matches($text, [regex]::Escape($old)).Count -ne 2) { throw "Expected Debug and Release x64 link lines in $path" }
    $text = $text.Replace($old, $new)
    [System.IO.File]::WriteAllText($path, $text, $encoding)
    Write-Host "Patched $path"
}
