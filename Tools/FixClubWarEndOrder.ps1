param([string]$PackageRoot='D:\srcuf64bit\_Package\ServerAgentClubWarEndFix-20261016')
$ErrorActionPreference='Stop'
if(Test-Path -LiteralPath $PackageRoot){throw 'Fix package already exists'}
New-Item -ItemType Directory -Path ($PackageRoot+'\Before\srcuf'),($PackageRoot+'\Before\srcuf64bit'),($PackageRoot+'\Before\Build'),($PackageRoot+'\Server'),($PackageRoot+'\QA') | Out-Null
foreach($name in @('ServerAgent.exe','map_pdb\ServerAgent.pdb')){
    Copy-Item -LiteralPath ('D:\srcuf64bit\_Bin\x64\Release\'+$name) -Destination ($PackageRoot+'\Before\Build\'+[IO.Path]::GetFileName($name))
}
$encoding=[Text.Encoding]::GetEncoding(28591)
$rows=@()
foreach($root in @('D:\srcuf','D:\srcuf64bit')){
    $target=$root+'\Lib_Client\G-Logic\GLGuidance.cpp'
    $raw=[IO.File]::ReadAllBytes($target)
    $text=$encoding.GetString($raw)
    $start=$text.IndexOf('void GLGuidance::DoBattleEnd()',[StringComparison]::Ordinal)
    $end=$text.IndexOf('void GLGuidance::DoCertifyEnd()',$start,[StringComparison]::Ordinal)
    if($start -lt 0 -or $end -le $start){throw 'Function boundaries not found'}
    $body=$text.Substring($start,$end-$start)
    $old='NetMsgBrd.bSpecial = m_sTIME[ m_dwBattleOrder ].bSpecial;'
    if(([regex]::Matches($body,[regex]::Escape($old))).Count -ne 1){throw 'Expected unsafe access not found exactly once'}
    $brace=$body.IndexOf('{',[StringComparison]::Ordinal)
    $nl=if($body.Contains("`r`n")){"`r`n"}else{"`n"}
    $insert=$nl+"`t// Preserve the finishing round before resetting its order; invalid orders are ordinary rounds."+$nl+
        "`tconst bool bSpecial = (m_dwBattleOrder < MAX_TIME) ? m_sTIME[m_dwBattleOrder].bSpecial : false;"+$nl
    $changed=$body.Insert($brace+1,$insert).Replace($old,'NetMsgBrd.bSpecial = bSpecial;')
    $result=$text.Substring(0,$start)+$changed+$text.Substring($end)
    $backup=$PackageRoot+'\Before\'+[IO.Path]::GetFileName($root)+'\GLGuidance.cpp'
    [IO.File]::Copy($target,$backup,$false)
    $beforeHash=(Get-FileHash -LiteralPath $backup).Hash
    if((Get-FileHash -LiteralPath $target).Hash -ne $beforeHash){throw 'Source changed before patch'}
    # Byte-local replacement preserves legacy comments, encodings and unrelated edits.
    [IO.File]::WriteAllBytes($target,$encoding.GetBytes($result))
    if(-not $encoding.GetString([IO.File]::ReadAllBytes($target)).Equals($result)){throw 'Source readback mismatch'}
    $rows += [pscustomobject]@{Source=$target;Backup=$backup;BeforeSHA256=$beforeHash;AfterSHA256=(Get-FileHash -LiteralPath $target).Hash}
    if($root -eq 'D:\srcuf64bit'){
        [IO.File]::WriteAllText($PackageRoot+'\QA\DoBattleEnd.inl',$changed,$encoding)
    }
}
$rows | ConvertTo-Json | Set-Content -LiteralPath ($PackageRoot+'\source-patch.json') -Encoding utf8
$rows | Format-List Source,Backup
