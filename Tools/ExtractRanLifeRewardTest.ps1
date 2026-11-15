param([Parameter(Mandatory=$true)][string]$Output)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$target=[IO.Path]::GetFullPath($Output)
if (-not $target.StartsWith((Join-Path $root '_Build\RanLife-Phase0-20261017\'),[StringComparison]::OrdinalIgnoreCase) -or
    [IO.Path]::GetFileName($target) -ne 'RanLifeRewardUnderTest.inc') { throw 'Use only the private Ran Life test output path' }
$source=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\GLCrowGenerateReward.cpp'),[Text.Encoding]::GetEncoding(28591))
$start=$source.IndexOf('void GLCrow::GenerateReward()', [StringComparison]::Ordinal)
if($start -lt 0){throw 'Reward entry missing'}
$brace=$source.IndexOf('{',$start); $depth=0; $finish=-1
for($i=$brace;$i -lt $source.Length;++$i){
    if($source[$i] -eq '{'){++$depth}
    if($source[$i] -eq '}'){--$depth; if($depth -eq 0){$finish=$i;break}}
}
if($finish -lt 0){throw 'Unclosed reward entry'}
$function=$source.Substring($start,$finish-$start+1)
if(@($function.ToCharArray()|Where-Object{[int]$_ -gt 127}).Count){throw 'Review extraction encoding'}
# Mechanical build artifact: compile the EXACT production entry against mock
# downstream reward sinks. This is not a live reward/DB integration test.
[IO.File]::WriteAllText($target,$function,[Text.Encoding]::ASCII)
