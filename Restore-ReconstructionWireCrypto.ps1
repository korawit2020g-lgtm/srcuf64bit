Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$root='F:\srcuf64bit'
$enc=[Text.Encoding]::GetEncoding(28591)
function WriteSource([string]$path,[string]$text){
  $bytes=$enc.GetBytes($text)
  $stream=$null
  for($attempt=0;$attempt -lt 100 -and $null -eq $stream;++$attempt){
    try{$stream=[IO.File]::Open($path,[IO.FileMode]::Open,[IO.FileAccess]::Write,[IO.FileShare]::None)}
    catch [IO.IOException]{if($attempt -eq 99){throw};[Threading.Thread]::Sleep(100)}
  }
  try{$stream.Write($bytes,0,$bytes.Length);$stream.SetLength($bytes.Length);$stream.Flush()}finally{$stream.Dispose()}
}
function ReplaceOne([string]$text,[string]$old,[string]$new){
  if([regex]::Matches($text,[regex]::Escape($old)).Count -ne 1){throw "Expected exactly one historical base: $old"}
  return $text.Replace($old,$new)
}
$path=Join-Path $root 'Lib_Client\G-Logic\GLCharData.h'
$text=$enc.GetString([IO.File]::ReadAllBytes($path))
$text=ReplaceOne $text '#include <hash_map>' "#include <hash_map>`r`n#include <stddef.h>"
$text=ReplaceOne $text 'struct SEventState' "// Restore the historical x86 CTime alignment for raw character wire data.`r`n#pragma pack(push, 4)`r`nstruct SEventState"
$text=ReplaceOne $text 'struct SEVENT_FACT' "#pragma pack(pop)`r`ntypedef char RanEventStateWireSize[(sizeof(SEventState) == 40) ? 1 : -1];`r`ntypedef char RanEventTimeWireOffset[(offsetof(SEventState, EventStartTime) == 28) ? 1 : -1];`r`n`r`nstruct SEVENT_FACT"
$asserts=@'
// Established MiniA x86 wire contract, also required by the x64 server.
typedef char RanDropCharWireSize[(sizeof(SDROP_CHAR) == 1768) ? 1 : -1];
typedef char RanDropCharWearWireOffset[(offsetof(SDROP_CHAR, m_PutOnItems) == 872) ? 1 : -1];
typedef char RanDropCharShopWireOffset[(offsetof(SDROP_CHAR, m_bItemShopOpen) == 1496) ? 1 : -1];
typedef char RanDropCharScaleWireOffset[(offsetof(SDROP_CHAR, m_fScaleRange) == 1632) ? 1 : -1];

'@
$text=ReplaceOne $text 'struct SINFO_CHAR' ($asserts+"`r`nstruct SINFO_CHAR")
WriteSource $path $text
$path=Join-Path $root 'Lib_Engine\Common\Rijndael.cpp'
$text=$enc.GetString([IO.File]::ReadAllBytes($path))
$eol=if($text.Contains("`r`n")){"`r`n"}else{"`n"}
$old="`tchar keydec[KL32];${eol}`tfor( int i=0; i<keydatalength; i++ )${eol}`t`tkeydec[i] = keydata[i];"
$new=@'
	// Historical x64 compatibility: stored textual version keys are zero padded.
	if(NULL == keydata)
		throw runtime_error(string(sm_szErrorMsg4));
	if(keydatalength < 1 || keydatalength > KL32)
		throw runtime_error(string(sm_szErrorMsg5));
	char keydec[KL32] = {0};
	int keytextlength = 0;
	while( keytextlength < keydatalength && keydata[keytextlength] != '\0' )
		++keytextlength;
	memcpy( keydec, keydata, keytextlength );
'@
$new=$new.Replace("`r`n","`n").Replace("`n",$eol)
$text=ReplaceOne $text $old $new
$old="`t//Check Initialization Data${eol}`tif(NULL == keydata)${eol}`t`tthrow runtime_error(string(sm_szErrorMsg4));${eol}`tif(keydatalength < 1)${eol}`t`tthrow runtime_error(string(sm_szErrorMsg5));"
$text=ReplaceOne $text $old "`t//Check Initialization Data"
WriteSource $path $text
Write-Output 'RESTORED_F_ONLY_CHARACTER_WIRE_AND_TEXT_KEY_PADDING'
