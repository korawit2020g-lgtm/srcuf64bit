$ErrorActionPreference='Stop'
$root='F:\srcuf64bit';$out=Join-Path $root 'test-results\Global195-20261028-01'
$source=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\GLCharacter.cpp'),[Text.Encoding]::GetEncoding(28591))
$methods=''
foreach($signature in @('BOOL GLCharacter::HasBotQBoxTargetEffect()','BOOL GLCharacter::ShouldBotPreferCombatOverQBox(')){
    $start=$source.IndexOf($signature);if($start -lt 0){throw 'Missing pickup method'}
    $open=$source.IndexOf('{',$start);$depth=0;$found=$false
    for($i=$open;$i -lt $source.Length;++$i){
        if($source[$i] -eq '{'){++$depth}elseif($source[$i] -eq '}'){
            --$depth;if(!$depth){$methods+=$source.Substring($start,$i-$start+1)+"`r`n";$found=$true;break}
        }
    }
    if(!$found){throw 'Unbalanced pickup method'}
}
[IO.File]::WriteAllText((Join-Path $out 'NativePickupPolicy.inc'),$methods,[Text.Encoding]::ASCII)
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$cmd='call "{0}" x86 -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /MT /I"{1}" "{2}\Tools\Global195PickupPolicyProbe.cpp" /Fo"{1}\PickupPolicy.obj" /Fe"{1}\PickupPolicy.exe"' -f $vc,$out,$root
& $env:ComSpec /d /s /c $cmd *> (Join-Path $out 'pickup-compile.log')
if($LASTEXITCODE -ne 0){Get-Content -LiteralPath (Join-Path $out 'pickup-compile.log') -Tail 10;throw 'Pickup policy build failed'}
& (Join-Path $out 'PickupPolicy.exe') | Tee-Object -FilePath (Join-Path $out 'pickup-results.txt')
if($LASTEXITCODE -ne 0){throw 'Pickup policy test failed'}
