param([string[]]$Paths=@('D:\srcuf\Lib_Client\DxGlobalStage.h','D:\srcuf64bit\Lib_Client\DxGlobalStage.h'))
$ErrorActionPreference='Stop'
$ascii=[Text.Encoding]::ASCII
function Find-Bytes([byte[]]$bytes,[byte[]]$needle){
 for($i=0;$i -le $bytes.Length-$needle.Length;$i++){
  $same=$true
  for($j=0;$j -lt $needle.Length;$j++){if($bytes[$i+$j] -ne $needle[$j]){$same=$false;break}}
  if($same){return $i}
 }
 return -1
}
function Insert-AfterLine([string]$path,[string]$needle,[string]$addition,[string]$guard){
 [byte[]]$bytes=[IO.File]::ReadAllBytes($path)
 if((Find-Bytes $bytes ($ascii.GetBytes($guard))) -ge 0){return}
 $at=Find-Bytes $bytes ($ascii.GetBytes($needle))
 if($at -lt 0){throw "Marker not found in $path : $needle"}
 $lineEnd=$at
 while($lineEnd -lt $bytes.Length -and $bytes[$lineEnd] -ne 10){$lineEnd++}
 if($lineEnd -ge $bytes.Length){throw "Line ending not found in $path"}
 $lineEnd++
 [byte[]]$insert=$ascii.GetBytes($addition)
 [byte[]]$updated=New-Object byte[] ($bytes.Length+$insert.Length)
 [Buffer]::BlockCopy($bytes,0,$updated,0,$lineEnd)
 [Buffer]::BlockCopy($insert,0,$updated,$lineEnd,$insert.Length)
 [Buffer]::BlockCopy($bytes,$lineEnd,$updated,$lineEnd+$insert.Length,$bytes.Length-$lineEnd)
 [IO.File]::WriteAllBytes($path,$updated)
}
foreach($path in $Paths){
 Insert-AfterLine $path 'm_NetClient;' "`tBOOL`t`t`t`t`tm_bOfflineExitPending;`r`n`tDWORD`t`t`t`t`tm_dwOfflineExitStarted;`r`n" 'm_bOfflineExitPending;'
 Insert-AfterLine $path 'void CloseGame ( LPCTSTR lpszMsg = NULL );' "`tBOOL ConfirmOfflineExit ( BOOL bBot );`r`n`tvoid BeginOfflineExitWait ();`r`n" 'ConfirmOfflineExit ( BOOL bBot )'
}
