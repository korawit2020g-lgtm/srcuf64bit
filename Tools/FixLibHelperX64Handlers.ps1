$ErrorActionPreference = 'Stop'

$legacyEncoding = [Text.Encoding]::GetEncoding(28591)

function Replace-Exact {
    param(
        [string]$Path,
        [string]$OldText,
        [string]$NewText,
        [int]$ExpectedCount = 1
    )

    $sourceText = [IO.File]::ReadAllText($Path, $legacyEncoding)
    $matchCount = ([regex]::Matches($sourceText, [regex]::Escape($OldText))).Count
    if ($matchCount -eq 0) {
        $newMatchCount = ([regex]::Matches($sourceText, [regex]::Escape($NewText))).Count
        if ($newMatchCount -eq $ExpectedCount) {
            return
        }
    }
    if ($matchCount -ne $ExpectedCount) {
        throw "Expected $ExpectedCount matches in $Path, found $matchCount for: $OldText"
    }
    [IO.File]::WriteAllText($Path, $sourceText.Replace($OldText, $NewText), $legacyEncoding)
}

foreach ($baseName in @('MultiSlider', 'MacProgressCtrl', 'flatedit', 'CJFlatComboBox')) {
    $headerPath = "D:\srcuf64bit\Lib_Helper\$baseName.h"
    Replace-Exact -Path $headerPath -OldText 'OnTimer(UINT nIDEvent)' -NewText 'OnTimer(UINT_PTR nIDEvent)'
    $sourcePath = "D:\srcuf64bit\Lib_Helper\$baseName.cpp"
    $sourceCount = if ($baseName -eq 'MultiSlider') { 2 } else { 1 }
    Replace-Exact -Path $sourcePath -OldText 'OnTimer(UINT nIDEvent)' -NewText 'OnTimer(UINT_PTR nIDEvent)' -ExpectedCount $sourceCount
}

$bubbleHeader = 'D:\srcuf64bit\Lib_Helper\Bubble.h'
$bubbleSource = 'D:\srcuf64bit\Lib_Helper\Bubble.cpp'
Replace-Exact -Path $bubbleHeader -OldText 'afx_msg LONG OnSetText(UINT, LONG lParam);' -NewText 'afx_msg LRESULT OnSetText(WPARAM, LPARAM lParam);'
Replace-Exact -Path $bubbleSource -OldText 'afx_msg LONG CBubble::OnSetText(UINT, LONG lParam)' -NewText 'afx_msg LRESULT CBubble::OnSetText(WPARAM, LPARAM lParam)'
Replace-Exact -Path $bubbleSource -OldText 'CString str ((LPCTSTR) lParam);' -NewText 'CString str (reinterpret_cast<LPCTSTR>(lParam));'
Replace-Exact -Path $bubbleSource -OldText 'return static_cast<LONG>(CWnd::Default());' -NewText 'return CWnd::Default();'

$hyperlinkSource = 'D:\srcuf64bit\Lib_Helper\HyperlinkStatic.cpp'
Replace-Exact -Path $hyperlinkSource -OldText '::LoadCursor(0, MAKEINTRESOURCE(IDC_HAND))' -NewText '::LoadCursor(NULL, IDC_HAND)'
Replace-Exact -Path $hyperlinkSource -OldText '::LoadCursor(0, MAKEINTRESOURCE(IDC_ARROW))' -NewText '::LoadCursor(NULL, IDC_ARROW)'

$reportSource = 'D:\srcuf64bit\Lib_Helper\ReportCtrl.cpp'
Replace-Exact -Path $reportSource -OldText 'CListCtrl::GetItemData(lplvcd->nmcd.dwItemSpec)' -NewText 'CListCtrl::GetItemData(static_cast<int>(lplvcd->nmcd.dwItemSpec))'

$etcSource = 'D:\srcuf64bit\Lib_Helper\EtcFunction.cpp'
Replace-Exact -Path $etcSource -OldText 'return pCombo->GetItemData ( i );' -NewText 'return static_cast<DWORD>(pCombo->GetItemData ( i ));'

Write-Host 'Updated MFC handlers and pointer-sized message parameters for x64.'
