param([string]$SourceRoot='D:\srcuf64bit',[string]$PackageRoot='D:\srcuf64bit\_Package\EventScheduleSafety-20261016')
$ErrorActionPreference='Stop'
$methods=@()
$events=@('GLPVPTyranny','GLPVPSchoolWars','GLPVPCaptureTheFlag','GLPVPEmperium','_PVPFreePK\GLPVPFreePK')
foreach($event in $events){
    $cls=[IO.Path]::GetFileName($event)
    $raw=[IO.File]::ReadAllText($SourceRoot+'\Lib_Client\G-Logic\'+$event+'.cpp')
    foreach($name in @('FindScheduleFirst','FindScheduleNext')){
        $match=[regex]::Match($raw,'(?ms)^(?:void|bool) '+$cls+'::'+$name+'\(\)\r?\n\{.*?^\};?')
        if(-not $match.Success){throw ('Method not found '+$cls+'::'+$name)}
        $methods += $match.Value
    }
}
foreach($cls in @('GLPVPSchoolWarsField','GLPVPCaptureTheFlagField')){
    $raw=[IO.File]::ReadAllText($SourceRoot+'\Lib_Client\G-Logic\'+$cls+'.cpp')
    $match=[regex]::Match($raw,'(?ms)^void '+$cls+'::GetRewards\([^\r\n]+\r?\n\{.*?^\}')
    if(-not $match.Success){throw ('Method not found '+$cls)}
    $methods += $match.Value
}
# Generated test include, not an edit to production code.
[IO.File]::WriteAllText($PackageRoot+'\QA\EventScheduleMethods.inl',($methods -join "`r`n"),[Text.Encoding]::UTF8)
& cmd /d /c 'D:\srcuf\Tools\TestEventScheduleSafety.cmd'
if($LASTEXITCODE -ne 0){throw 'Regression failed'}
