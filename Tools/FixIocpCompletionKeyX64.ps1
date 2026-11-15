$ErrorActionPreference = 'Stop'

$encoding = [System.Text.Encoding]::GetEncoding(28591)
$files = @(
    'D:\srcuf64bit\Lib_Network\s_CSessionServerThread.cpp',
    'D:\srcuf64bit\Lib_Network\s_CLoginServer.cpp',
    'D:\srcuf64bit\Lib_Network\s_CFieldServerThread.cpp',
    'D:\srcuf64bit\Lib_Network\s_CAgentServerThread.cpp'
)

foreach ($path in $files) {
    $text = [System.IO.File]::ReadAllText($path, $encoding)
    $original = $text

    $text = $text.Replace(
        'ULONG_PTR dwClient',
        "ULONG_PTR ulCompletionKey")

    $declarationPattern = '(ULONG_PTR ulCompletionKey\s*=\s*static_cast<ULONG_PTR>\(-1\);\r?\n)'
    if ([regex]::Matches($text, $declarationPattern).Count -ne 1) {
        throw "Expected one completion-key declaration in $path"
    }
    $text = [regex]::Replace(
        $text,
        $declarationPattern,
        "`$1`t`tDWORD dwClient = DWORD(-1);`r`n",
        1)

    $text = $text.Replace('&dwClient,', '&ulCompletionKey,')

    $sentinelPattern = 'if \(dwClient == m_dwCompKey && pPerIoData == NULL && dwByteTrans == 0\)'
    if ([regex]::Matches($text, $sentinelPattern).Count -ne 1) {
        throw "Expected one sentinel check in $path"
    }
    $replacement = @'
if (ulCompletionKey == static_cast<ULONG_PTR>(m_dwCompKey) && pPerIoData == NULL && dwByteTrans == 0)
'@
    $text = [regex]::Replace($text, $sentinelPattern, $replacement, 1)

    $rangePattern = '(\r?\n\s*// Illegal Message Skip[^\r\n]*\r?\n\s*)if \(\(dwClient < 0\) \|\| \(dwClient >= (dwMaxClient2?)\)\)'
    $match = [regex]::Match($text, $rangePattern)
    if (-not $match.Success) {
        throw "Expected one client range check in $path"
    }
    $maxName = $match.Groups[2].Value
    $rangeReplacement = '$1if (ulCompletionKey > MAXDWORD)' + "`r`n" +
        "`t`t`t{`r`n" +
        "`t`t`t`tReleaseOperationData(pPerIoData);`r`n" +
        "`t`t`t`tcontinue;`r`n" +
        "`t`t`t}`r`n" +
        "`t`t`tdwClient = static_cast<DWORD>(ulCompletionKey);`r`n" +
        "`r`n" +
        "`t`t`tif (dwClient >= $maxName)"
    if ($path -match 'SessionServerThread|LoginServer') {
        $rangeReplacement = '$1if (ulCompletionKey > MAXDWORD)' + "`r`n" +
            "`t`t{`r`n" +
            "`t`t`tReleaseOperationData(pPerIoData);`r`n" +
            "`t`t`tcontinue;`r`n" +
            "`t`t}`r`n" +
            "`t`tdwClient = static_cast<DWORD>(ulCompletionKey);`r`n" +
            "`r`n" +
            "`t`tif (dwClient >= $maxName)"
    }
    $text = [regex]::Replace($text, $rangePattern, $rangeReplacement, 1)

    if ($text -eq $original) {
        throw "No changes made to $path"
    }
    [System.IO.File]::WriteAllText($path, $text, $encoding)
    Write-Host "Patched $path"
}
