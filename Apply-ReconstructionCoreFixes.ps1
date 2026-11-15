Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$root='F:\srcuf64bit'
$encoding=[Text.Encoding]::GetEncoding(28591)
$pending=@{}
function ReadSource([string]$relative) {
  $path=[IO.Path]::GetFullPath((Join-Path $root $relative))
  if(-not $path.StartsWith($root+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Outside F tree'}
  $item=Get-Item -LiteralPath $path
  if($item.Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Reparse point'}
  $bytes=[IO.File]::ReadAllBytes($path)
  $script:pending[$path]=@{Before=$bytes;Text=$encoding.GetString($bytes)}
  return $path
}
function ReplaceExact([string]$path,[string]$old,[string]$new,[int]$count=1) {
  $text=$script:pending[$path].Text
  if([regex]::Matches($text,[regex]::Escape($old)).Count -ne $count){throw "Unexpected replacement count: $path : $old"}
  $script:pending[$path].Text=$text.Replace($old,$new)
}
$population=ReadSource 'Lib_Client\G-Logic\RanLife\RanLifePopulationField.cpp'
ReplaceExact $population 'DWORD minimum=0,maximum=0,average=0,count=0;' 'RanLife::UInt32 minimum=0,maximum=0,average=0,count=0;'
ReplaceExact $population 'const DWORD mapID=land->m_sMapID.dwID;' 'const DWORD mapID=land->GetMapID().dwID;'
$level=ReadSource 'Lib_Client\G-Logic\GLLevelEtcFunction.cpp'
ReplaceExact $level 'SFile << m_vecLandEffect.size();' 'SFile << static_cast<int>(m_vecLandEffect.size());'
$data=ReadSource 'Lib_Client\G-Logic\GLCharDataLoad.cpp'
ReplaceExact $data 'for ( i=0; i<SLOT_WEAR_SIMPLE2; ++i )' 'for ( DWORD i=0; i<SLOT_WEAR_SIMPLE2; ++i )'
$inline=ReadSource 'Lib_Client\G-Logic\RanLife\RanLifeSkillField.inl'
$inlineText=$pending[$inline].Text
$begin=$inlineText.IndexOf('    inline bool OffensiveTargetInRange(')
$end=$inlineText.IndexOf('    inline bool PrepareSkillRequest(')
if($begin -lt 0 -or $end -le $begin){throw 'Range helper boundaries not found'}
$oldHelper=$inlineText.Substring($begin,$end-$begin)
ReplaceExact $inline $oldHelper ''
$eol=if($oldHelper.Contains("`r`n")){"`r`n"}else{"`n"}
$member=$oldHelper.Replace('    inline bool OffensiveTargetInRange(GLChar& actor, const GLSKILL* skill,','bool GLChar::IsRanLifeOffensiveTargetInRange(const GLSKILL* skill,').Replace('bool active=false)','bool active)').Replace('actor.m_TargetID','m_TargetID').Replace('actor.GetPosition()','GetPosition()').Replace('actor.GETBODYRADIUS()','GETBODYRADIUS()').Replace('actor.GETSKILLRANGE_TAR(*skill)','GETSKILLRANGE_TAR(*skill)').Replace('actor.IsSkillTargetInRange(','IsSkillTargetInRange(').Replace('!SkillMetadataFinite(distance)','!RanLife::SkillMetadataFinite(distance)')
$hunt=ReadSource 'Lib_Client\G-Logic\RanLife\RanLifeHuntField.cpp'
ReplaceExact $hunt 'BOOL GLChar::IsRanLifeTacticalMap () const' ($member+'BOOL GLChar::IsRanLifeTacticalMap () const')
ReplaceExact $hunt 'RanLife::OffensiveTargetInRange(*this,' 'IsRanLifeOffensiveTargetInRange(' 5
$header=ReadSource 'Lib_Client\G-Logic\GLChar.h'
ReplaceExact $header 'BOOL IsRanLifeMobInRange ( PGLCROW mob );' ('BOOL IsRanLifeMobInRange ( PGLCROW mob );'+"`r`n"+"`tbool IsRanLifeOffensiveTargetInRange(const GLSKILL* skill, WORD level, GLACTOR* target, bool active=false);")
$fixture=ReadSource 'Tests\RanLifeSkillFieldTests.cpp'
ReplaceExact $fixture 'BOOL IsRanLifeMobInRange(PGLCROW);' ('BOOL IsRanLifeMobInRange(PGLCROW);'+"`r`n"+'    bool IsRanLifeOffensiveTargetInRange(const GLSKILL*,WORD,GLACTOR*,bool active=false);')
foreach($path in $pending.Keys) {
  $state=$pending[$path]
  $now=[IO.File]::ReadAllBytes($path)
  if([Convert]::ToBase64String($now) -ne [Convert]::ToBase64String($state.Before)){throw "Concurrent edit: $path"}
}
foreach($path in $pending.Keys){[IO.File]::WriteAllBytes($path,$encoding.GetBytes($pending[$path].Text));Write-Output "PATCHED $path"}
