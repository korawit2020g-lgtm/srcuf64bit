Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$root='F:\srcuf64bit'
$path=Join-Path $root 'BugTrap\BugTrap.vcxproj'
$text=[IO.File]::ReadAllText($path)
foreach($config in @('Debug','Release')){
  $pattern='(?s)<ItemDefinitionGroup Condition="'+[regex]::Escape("'`$(Configuration)|`$(Platform)'=='$config|x64'")+'">.*?</ItemDefinitionGroup>'
  $m=[regex]::Matches($text,$pattern)
  if($m.Count -ne 1){throw 'Expected BugTrap x64 group'}
  $replacement=$m[0].Value.Replace('<RuntimeLibrary>MultiThreaded</RuntimeLibrary>','<RuntimeLibrary>MultiThreadedDLL</RuntimeLibrary>').Replace('<RuntimeLibrary>MultiThreadedDebug</RuntimeLibrary>','<RuntimeLibrary>MultiThreadedDebugDLL</RuntimeLibrary>')
  $text=$text.Remove($m[0].Index,$m[0].Length).Insert($m[0].Index,$replacement)
}
foreach($config in @('Debug','Release')){
  $pattern='(?s)<ItemDefinitionGroup Condition="'+[regex]::Escape("'`$(Configuration)|`$(Platform)'=='$config|Win32'")+'">.*?</ItemDefinitionGroup>'
  $m=[regex]::Matches($text,$pattern)
  if($m.Count -ne 1){throw 'Expected BugTrap Win32 group'}
  $replacement=$m[0].Value.Replace('<Link>','<Link><ImageHasSafeExceptionHandlers>false</ImageHasSafeExceptionHandlers>')
  $text=$text.Remove($m[0].Index,$m[0].Length).Insert($m[0].Index,$replacement)
}
$null=[xml]$text
[IO.File]::WriteAllText($path,$text,(New-Object Text.UTF8Encoding($false)))
$path=Join-Path $root 'GameClient\GameClient.vcxproj'
$text=[IO.File]::ReadAllText($path)
$text=$text.Replace('<Link>','<Link><ImageHasSafeExceptionHandlers>false</ImageHasSafeExceptionHandlers>')
$null=[xml]$text
[IO.File]::WriteAllText($path,$text,(New-Object Text.UTF8Encoding($false)))
Write-Output 'BugTrap x64 CRT matches rebuilt /MD vendors; retained legacy x86 archives require SAFESEH:NO for BugTrap and MiniA.'
