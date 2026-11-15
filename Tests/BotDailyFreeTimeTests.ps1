$ErrorActionPreference = 'Stop'
$taskRoot = Split-Path -Parent $PSScriptRoot
function Read-Code([string]$relative) {
    return [IO.File]::ReadAllText((Join-Path $taskRoot $relative), [Text.Encoding]::GetEncoding(28591))
}
function Require([bool]$condition, [string]$label) {
    if (-not $condition) { throw "FAIL: $label" }
}
$header = Read-Code 'Lib_Client/G-Logic/GLBotSystem/GLBotSystem.h'
$quota = [regex]::Match($header, 'BOT_DAILY_FREE_SECONDS\s*=\s*(\d+)\s*\*\s*60\s*\*\s*60\s*,')
Require $quota.Success 'shared daily quota exists'
$freeLimit = [int]$quota.Groups[1].Value * 60 * 60
Require ($freeLimit -eq 14400) 'four hours per account per day'
Require ([regex]::IsMatch($header, 'BOT_CARD_DEFAULT_MINUTES\s*=\s*12\s*\*\s*60')) 'paid card fallback remains twelve hours'
$premium = Read-Code 'Lib_Client/G-Logic/GLBotSystem/BotCardPolicy.h'
Require ([regex]::IsMatch($premium, 'PREMIUM_DEFAULT_MINUTES\s*=\s*7\s*\*\s*24\s*\*\s*60')) 'premium fallback remains seven days'
$server = Read-Code 'Lib_Client/G-Logic/GLCharMsg.cpp'
Require ([regex]::IsMatch($server, 'BotAccountTime\(\s*0,\s*GetUserID\(\),\s*0,\s*BOT_DAILY_FREE_SECONDS\s*\)')) 'server query uses shared account quota'
Require ([regex]::IsMatch($server, 'BotAccountTime\(\s*1,\s*GetUserID\(\),\s*dwSeconds,\s*BOT_DAILY_FREE_SECONDS\s*\)')) 'server consumption uses shared account quota'
$ui = Read-Code 'Lib_ClientUI/Interface/AutoBotWindow/AutoBotWindow.cpp'
Require ($ui.Contains('(float)dwRemaining / (float)BOT_DAILY_FREE_SECONDS')) 'client percentage uses the same quota'
$odbc = Read-Code 'Lib_Network/s_COdbcBotTime.cpp'
Require ($odbc.Contains('nMode,dwUser,dwSeconds,dwFreeLimit')) 'database call forwards configured free quota'
$sql = Read-Code 'SQL/BotAccountTime.sql'
Require ($sql.Contains('SET @FreeRemain=@FreeLimit-@FreeUsed;')) 'SQL deducts recorded free usage from supplied quota'
Require ($sql.Contains('IF @FreeRemain<0 SET @FreeRemain=0;')) 'old usage exceeding new quota never becomes negative'
Require ($sql.Contains('SET @Result=@FreeRemain+@Paid+1;')) 'paid time remains included independently'
Require ($sql.Contains('SET DayKey=@DayKey,FreeUsedSeconds=0,UpdatedAt=GETDATE()')) 'daily rollover resets free usage only'
Require ($sql.Contains('CONVERT(char(8),GETDATE(),112)')) 'rollover stays database-local midnight'
# Boundary arithmetic model only; no live database is opened or modified.
foreach ($case in @(
    @{Used=0; Paid=0; Expected=14400},
    @{Used=3600; Paid=0; Expected=10800},
    @{Used=14400; Paid=0; Expected=0},
    @{Used=28800; Paid=0; Expected=0},
    @{Used=0; Paid=43200; Expected=57600},
    @{Used=28800; Paid=43200; Expected=43200}
)) {
    $remaining = [Math]::Max(0, $freeLimit - $case.Used) + $case.Paid
    Require ($remaining -eq $case.Expected) "quota boundary used=$($case.Used), paid=$($case.Paid)"
}
Write-Output 'Daily free bot time: 4h, shared server/client quota, paid 12h and premium 7d unchanged: PASS (source and arithmetic checks; no live DB test)'
