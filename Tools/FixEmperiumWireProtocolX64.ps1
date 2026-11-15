$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
if ([IO.Path]::GetFullPath($root).TrimEnd('\') -ne 'F:\srcuf64bit') { throw 'Reconstruction F tree only' }
$encoding = [System.Text.Encoding]::GetEncoding(28591)

function Update-TextFile {
    param(
        [Parameter(Mandatory = $true)][string]$RelativePath,
        [Parameter(Mandatory = $true)][scriptblock]$Transform
    )

    $path = Join-Path $root $RelativePath
    $before = $encoding.GetString([System.IO.File]::ReadAllBytes($path))
    $after = & $Transform $before
    if ($after -eq $before) {
        Write-Host "Already updated: $RelativePath"
        return
    }
    [System.IO.File]::WriteAllBytes($path, $encoding.GetBytes($after))
}

function Replace-Exact {
    param(
        [Parameter(Mandatory = $true)][string]$Text,
        [Parameter(Mandatory = $true)][string]$Old,
        [Parameter(Mandatory = $true)][string]$New,
        [Parameter(Mandatory = $true)][string]$Label
    )

    $count = ([regex]::Matches($Text, [regex]::Escape($Old))).Count
    if ($count -eq 0 -and $Text.Contains($New)) {
        return $Text
    }
    if ($count -ne 1) {
        throw "Expected exactly one match for $Label, found $count"
    }
    return $Text.Replace($Old, $New)
}

Update-TextFile 'Lib_Client\G-Logic\GLContrlEmperiumMsg.h' {
    param($text)

    if ($text -notmatch 'std::string\s+(strWinnerGuiIDName|strEmperiumGuiIDName|strGuiIDNameLastWinner|m_strGuiIDName|strGuiIDName)') {
        return $text
    }

    $fields = @(
        'strWinnerGuiIDName',
        'strEmperiumGuiIDName',
        'strGuiIDNameLastWinner',
        'm_strGuiIDName',
        'strGuiIDName'
    )

    foreach ($field in $fields) {
        $pattern = "std::string(?<space>\s+)$field;"
        $replacement = 'char${space}' + $field + '[EMPERIUM_CLUBNAME_STRING_SIZE];'
        $text = [regex]::Replace($text, $pattern, $replacement)
        $initializerPattern = '\r?\n\s*,\s*' + [regex]::Escape($field) + '\(""\)'
        $text = [regex]::Replace($text, $initializerPattern, '')
    }

    $constructors = @(
        @{ Name = 'SNET_EMPERIUM_A2FC_STATE_REWARD'; Fields = @('strWinnerGuiIDName') },
        @{ Name = 'SNETPC_EMPERIUM_A2C_EMPERIUM_OWNER_INFO'; Fields = @('strEmperiumGuiIDName', 'strGuiIDNameLastWinner') },
        @{ Name = 'SNETPC_EMPERIUM_A2F_EMPERIUM_WINNER'; Fields = @('strGuiIDNameLastWinner') },
        @{ Name = 'SNETPC_EMPERIUM_F2C_EMPERIUM_WINNER'; Fields = @('strGuiIDNameLastWinner') },
        @{ Name = 'SNETPC_EMPERIUM_A2C_RANKINFO_PC'; Fields = @('strGuiIDNameLastWinner') },
        @{ Name = 'SNETPC_EMPERIUM_F2A_EMPERIUM_CAPTURE'; Fields = @('strEmperiumGuiIDName') },
        @{ Name = 'SNETPC_EMPERIUM_A2F_EMPERIUM_CAPTURE'; Fields = @('strEmperiumGuiIDName', 'm_strGuiIDName') },
        @{ Name = 'SNETPC_EMPERIUM_F2C_EMPERIUM_CAPTURE'; Fields = @('strEmperiumGuiIDName', 'strGuiIDName') }
    )

    foreach ($constructor in $constructors) {
        $name = $constructor.Name
        $pattern = "(?s)($name\s*\(\).*?\r?\n\s*\{)"
        $match = [regex]::Match($text, $pattern)
        if (-not $match.Success) {
            throw "Constructor body not found: $name"
        }
        $init = ''
        foreach ($field in $constructor.Fields) {
            $init += "`r`n`t`t`tmemset( $field, 0, sizeof($field) );`t/*ufdev 13-10-69*/"
        }
        $text = $text.Substring(0, $match.Index) + $match.Value + $init + $text.Substring($match.Index + $match.Length)
    }

    if ($text -match 'std::string\s+(strWinnerGuiIDName|strEmperiumGuiIDName|strGuiIDNameLastWinner|m_strGuiIDName|strGuiIDName)') {
        throw 'A dynamic string remains in an Emperium wire packet'
    }
    return $text
}

Update-TextFile 'Lib_Client\G-Logic\GLPVPEmperiumAgent.cpp' {
    param($text)
    $text = Replace-Exact $text 'netmsgstate.strWinnerGuiIDName = m_strGuiIDNameLastWinner;' 'StringCchCopy( netmsgstate.strWinnerGuiIDName, EMPERIUM_CLUBNAME_STRING_SIZE, m_strGuiIDNameLastWinner.c_str() );' 'Agent state winner name'
    $text = Replace-Exact $text 'netmsglastrank.strGuiIDNameLastWinner = m_strGuiIDNameLastWinner;' 'StringCchCopy( netmsglastrank.strGuiIDNameLastWinner, EMPERIUM_CLUBNAME_STRING_SIZE, m_strGuiIDNameLastWinner.c_str() );' 'Agent rank winner name'
    return $text
}

Update-TextFile 'Lib_Client\G-Logic\GLPVPEmperiumAgentEmperium.cpp' {
    param($text)
    $text = Replace-Exact $text 'netmsgclient.strGuiIDNameLastWinner = m_strGuiIDNameLastWinner;' 'StringCchCopy( netmsgclient.strGuiIDNameLastWinner, EMPERIUM_CLUBNAME_STRING_SIZE, m_strGuiIDNameLastWinner.c_str() );' 'Owner info winner name'
    $text = Replace-Exact $text 'netmsgclient.strEmperiumGuiIDName = m_sEmperiumData.strGuiIDName;' 'StringCchCopy( netmsgclient.strEmperiumGuiIDName, EMPERIUM_CLUBNAME_STRING_SIZE, m_sEmperiumData.strGuiIDName.c_str() );' 'Owner info holder name'
    $text = Replace-Exact $text "netmsgfield.strEmperiumGuiIDName`t= strGuiIDName;" 'StringCchCopy( netmsgfield.strEmperiumGuiIDName, EMPERIUM_CLUBNAME_STRING_SIZE, strGuiIDName.c_str() );' 'Capture holder name'
    $text = Replace-Exact $text 'netmsgwinner.strGuiIDNameLastWinner = "";' "netmsgwinner.strGuiIDNameLastWinner[0] = '\0';" 'Empty winner name'
    $text = Replace-Exact $text "netmsgwinner.strGuiIDNameLastWinner`t`t= m_strGuiIDNameLastWinner;" 'StringCchCopy( netmsgwinner.strGuiIDNameLastWinner, EMPERIUM_CLUBNAME_STRING_SIZE, m_strGuiIDNameLastWinner.c_str() );' 'Winner name'
    return $text
}

Update-TextFile 'Lib_Client\G-Logic\GLPVPEmperiumAgentMSG.cpp' {
    param($text)
    return Replace-Exact $text 'netmsgclient.strGuiIDNameLastWinner = m_strGuiIDNameLastWinner;' 'StringCchCopy( netmsgclient.strGuiIDNameLastWinner, EMPERIUM_CLUBNAME_STRING_SIZE, m_strGuiIDNameLastWinner.c_str() );' 'Rank info winner name'
}

Update-TextFile 'Lib_Client\G-Logic\GLPVPEmperiumClientMSG.cpp' {
    param($text)
    return Replace-Exact $text 'pnetmsg->strGuiIDNameLastWinner.c_str()' 'pnetmsg->strGuiIDNameLastWinner' 'Client winner display'
}

Update-TextFile 'Lib_Client\G-Logic\GLPVPEmperiumField.cpp' {
    param($text)
    return Replace-Exact $text "netmsgagent.strEmperiumGuiIDName`t= strGuiIDName;" 'StringCchCopy( netmsgagent.strEmperiumGuiIDName, EMPERIUM_CLUBNAME_STRING_SIZE, strGuiIDName.c_str() );' 'Field capture holder name'
}

Update-TextFile 'Lib_Client\G-Logic\GLPVPEmperiumFieldMSG.cpp' {
    param($text)
    $text = Replace-Exact $text "netmsgclient.strEmperiumGuiIDName`t= pnetmsg->strEmperiumGuiIDName;" 'StringCchCopy( netmsgclient.strEmperiumGuiIDName, EMPERIUM_CLUBNAME_STRING_SIZE, pnetmsg->strEmperiumGuiIDName );' 'Field-to-client holder name'
    $text = Replace-Exact $text 'netmsgclient.strGuiIDNameLastWinner = pnetmsg->strGuiIDNameLastWinner;' 'StringCchCopy( netmsgclient.strGuiIDNameLastWinner, EMPERIUM_CLUBNAME_STRING_SIZE, pnetmsg->strGuiIDNameLastWinner );' 'Field-to-client winner name'
    return $text
}

Write-Host 'Emperium network packets now use fixed-size name buffers.'
