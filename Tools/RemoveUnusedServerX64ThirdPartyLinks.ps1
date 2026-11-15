$ErrorActionPreference = 'Stop'
$encoding = New-Object System.Text.UTF8Encoding($false)
$projects = @('ServerSession','ServerLogin','ServerField','ServerAgent')
$debugOld = 'dsound.lib;dinput8.lib;..\=DXLib\x64\dxerr9.lib;..\=DXLib\x64\d3dx9d.lib;d3d9.lib;..\=DXLib\x64\d3dxof.lib;dxguid.lib;..\=Library\x64\ggsrvlib.lib;..\=Library\x64\lzo2.lib;..\=Library\x64\vorbisfile_static.lib;..\=Library\x64\ogg_static.lib;..\=TbbLib\lib\x64\tbb_debug.lib;..\=Lua\x64\lua50.lib;dbghelp.lib;winmm.lib;imm32.lib;version.lib;%(AdditionalDependencies)'
$releaseOld = 'dsound.lib;dinput8.lib;..\=DXLib\x64\dxerr9.lib;..\=DXLib\x64\d3dx9.lib;d3d9.lib;..\=DXLib\x64\d3dxof.lib;dxguid.lib;..\=Library\x64\ggsrvlib.lib;..\=Library\x64\lzo2.lib;..\=Library\x64\vorbisfile_static.lib;..\=Library\x64\ogg_static.lib;..\=TbbLib\lib\x64\tbb.lib;..\=Lua\x64\lua50.lib;dbghelp.lib;winmm.lib;imm32.lib;version.lib;%(AdditionalDependencies)'
$new = 'dsound.lib;dinput8.lib;d3d9.lib;dxguid.lib;dbghelp.lib;winmm.lib;imm32.lib;version.lib;%(AdditionalDependencies)'
foreach ($name in $projects) {
    $path = "D:\srcuf64bit\$name\$name.vcxproj"
    $text = [System.IO.File]::ReadAllText($path)
    if ([regex]::Matches($text, [regex]::Escape($debugOld)).Count -ne 1) { throw "Unexpected Debug x64 dependencies in $path" }
    if ([regex]::Matches($text, [regex]::Escape($releaseOld)).Count -ne 1) { throw "Unexpected Release x64 dependencies in $path" }
    $text = $text.Replace($debugOld, $new).Replace($releaseOld, $new)
    [System.IO.File]::WriteAllText($path, $text, $encoding)
    Write-Host "Patched $path"
}
