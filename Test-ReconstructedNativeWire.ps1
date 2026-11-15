Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$root='F:\srcuf64bit'
$output='F:\srcuf64bit\test-results\NativeWire'
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$project=[xml][IO.File]::ReadAllText((Join-Path $root 'Lib_Client\Lib_Client.vcxproj'))
$ns=New-Object Xml.XmlNamespaceManager($project.NameTable)
$ns.AddNamespace('p','http://schemas.microsoft.com/developer/msbuild/2003')
$include=$project.SelectNodes('//p:ItemDefinitionGroup/p:ClCompile/p:AdditionalIncludeDirectories',$ns)[0].InnerText
$sdk='C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0'
$includeArgs=@('shared','um','ucrt','winrt') | ForEach-Object {'/I"'+(Join-Path $sdk $_)+'"'}
foreach($dir in $include.Split(';')){
  if($dir -and $dir -notmatch '%\('){$includeArgs+='/I"'+[IO.Path]::GetFullPath((Join-Path (Join-Path $root 'Lib_Client') $dir)).TrimEnd('\')+'"'}
}
$includeArgs=$includeArgs -join ' '
foreach($arch in @('x64','x86')){
  $out=Join-Path $output $arch
  New-Item -ItemType Directory -Path $out -Force | Out-Null
  foreach($case in @('CharacterWire','Emperium','Crypto')){
    $source=if($case -eq 'CharacterWire'){Join-Path $root 'Tests\CharacterWirePacketFixture.cpp'}elseif($case -eq 'Crypto'){Join-Path $root 'Tools\CryptoCompatTest.cpp'}else{Join-Path $root 'Tools\EmperiumPacketSizeCheck.cpp'}
    $exe=Join-Path $out ($case+'.exe')
    $obj=Join-Path $out ($case+'.obj')
    $log=Join-Path $out ($case+'-compile.log')
    $command='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS {2} "{3}" /Fe"{4}" /Fo"{5}" /Fd"{6}\compile.pdb" /link /OPT:REF /NODEFAULTLIB:lzo2.lib /NODEFAULTLIB:ggsrvlib.lib /NODEFAULTLIB:tbb.lib /NODEFAULTLIB:lua50.lib /PDB:"{6}\{7}.pdb"' -f $vc,$arch,$includeArgs,$source,$exe,$obj,$out,$case
    if($case -eq 'Crypto'){
      $engine=if($arch -eq 'x64'){Join-Path $root '_Build\x64\Release\Lib_Engine\Lib_Engine.lib'}else{Join-Path $root '_Build\Release\Lib_Engine\Lib_Engine.lib'}
      $command+=' "'+$engine+'" /NODEFAULTLIB:Zlibstat.lib /NODEFAULTLIB:Unzip.lib /NODEFAULTLIB:ijl15.lib'
    }
    & cmd.exe /d /s /c $command *> $log
    if($LASTEXITCODE -ne 0){Write-Output "COMPILE_FAIL $case $arch"; Get-Content -LiteralPath $log -Tail 15;continue}
    if($case -eq 'CharacterWire'){
      & $exe (Join-Path $out 'fixture.bin')
      $code=$LASTEXITCODE
      Write-Output "CHARACTER_WIRE_$arch EXIT=$code"
    }elseif($case -eq 'Crypto'){
      & $exe 'F:\Ran Refresh\Refresh Ran 150\Data\GlogicServer\period.ini'
      Write-Output "CRYPTO_REAL_PERIOD_$arch EXIT=$LASTEXITCODE"
    }else{
      & $exe | Tee-Object -FilePath (Join-Path $out 'emperium-sizes.txt')
      Write-Output "EMPERIUM_SIZE_PROBE_$arch EXIT=$LASTEXITCODE"
    }
  }
}
$x64=Join-Path $output 'x64\fixture.bin'
$x86=Join-Path $output 'x86\fixture.bin'
if((Test-Path -LiteralPath $x64) -and (Test-Path -LiteralPath $x86)){
  if((Get-FileHash -LiteralPath $x64).Hash -ne (Get-FileHash -LiteralPath $x86).Hash){throw 'Character wire bytes differ'}
  Write-Output 'CHARACTER_FIXTURE_BYTES_IDENTICAL'
}
