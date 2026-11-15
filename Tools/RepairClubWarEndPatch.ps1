$ErrorActionPreference='Stop'
$pkg='D:\srcuf64bit\_Package\ServerAgentClubWarEndFix-20261016'
$encoding=[Text.Encoding]::GetEncoding(28591)
$rows=Get-Content -LiteralPath ($pkg+'\source-patch.json') -Raw | ConvertFrom-Json
foreach($row in $rows){
    if((Get-FileHash -LiteralPath $row.Source).Hash -ne $row.AfterSHA256){throw 'Source changed after initial patch'}
    $text=$encoding.GetString([IO.File]::ReadAllBytes($row.Backup))
    $start=$text.IndexOf('void GLGuidance::DoBattleEnd()',[StringComparison]::Ordinal)
    $end=$text.IndexOf('void GLGuidance::DoCertifyEnd()',$start,[StringComparison]::Ordinal)
    $body=$text.Substring($start,$end-$start)
    $brace=$body.IndexOf('{',[StringComparison]::Ordinal)
    if($brace -lt 0){throw 'Function opening brace absent'}
    $nl=if($body.Contains("`r`n")){"`r`n"}else{"`n"}
    $insert=$nl+"`t// Preserve the finishing round before resetting its order; invalid orders are ordinary rounds."+$nl+
        "`tconst bool bSpecial = (m_dwBattleOrder < MAX_TIME) ? m_sTIME[m_dwBattleOrder].bSpecial : false;"+$nl
    $changed=$body.Insert($brace+1,$insert).Replace('NetMsgBrd.bSpecial = m_sTIME[ m_dwBattleOrder ].bSpecial;','NetMsgBrd.bSpecial = bSpecial;')
    $result=$text.Substring(0,$start)+$changed+$text.Substring($end)
    [IO.File]::WriteAllBytes($row.Source,$encoding.GetBytes($result))
    $row.AfterSHA256=(Get-FileHash -LiteralPath $row.Source).Hash
    if($row.Source.StartsWith('D:\srcuf64bit\',[StringComparison]::OrdinalIgnoreCase)){
        [IO.File]::WriteAllText($pkg+'\QA\DoBattleEnd.inl',$changed,$encoding)
    }
}
$rows | ConvertTo-Json | Set-Content -LiteralPath ($pkg+'\source-patch.json') -Encoding utf8
