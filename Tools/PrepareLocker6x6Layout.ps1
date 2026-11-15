param(
    [ValidateSet('Decode','Stage')][string]$Mode='Decode',
    [string]$PackageRoot='D:\srcuf64bit\_Package\ClientLocker6x6Fix-20261016'
)
$ErrorActionPreference='Stop'
$beforePath=Join-Path $PackageRoot 'Before\Client\Data\Gui\uiinnercfg02.xml'
$before=[IO.File]::ReadAllBytes($beforePath)
# The deployed GUI XML uses this existing byte cipher, not Rijndael.
function Convert-GuiBytes([byte[]]$Bytes,[bool]$Encode) {
    $result=New-Object byte[] $Bytes.Length
    for($i=0;$i -lt $Bytes.Length;$i++) {
        if($Encode){ $result[$i]=(($Bytes[$i] -bxor 85)+175) -band 255 }
        else { $result[$i]=((($Bytes[$i]-175) -band 255) -bxor 85) }
    }
    return ,$result
}
$plain=Convert-GuiBytes $before $false
$roundtrip=Convert-GuiBytes $plain $true
if([Convert]::ToBase64String($roundtrip) -cne [Convert]::ToBase64String($before)){throw 'GUI cipher roundtrip failed'}
# Latin-1 is a lossless byte bridge: leave all legacy comment/text bytes intact.
$beforeText=[Text.Encoding]::Latin1.GetString($plain)
$beforeXml=Join-Path $PackageRoot 'QA\uiinnercfg02.before.xml'
$afterXml=Join-Path $PackageRoot 'QA\uiinnercfg02.after.xml'
if($Mode -eq 'Decode'){
    if(Test-Path -LiteralPath $afterXml){throw 'Preserve existing editable XML'}
    [IO.File]::WriteAllText($beforeXml,$beforeText,[Text.UTF8Encoding]::new($false))
    Copy-Item -LiteralPath $beforeXml -Destination $afterXml
    $doc=[xml]$beforeText
    $doc.SelectNodes('//CONTROL[starts-with(@Id,"STORAGE_")]') | ForEach-Object {
        '{0}: {1}' -f $_.Id,$_.WINDOW_POS.OuterXml
    }
    exit 0
}
$afterText=[IO.File]::ReadAllText($afterXml,[Text.Encoding]::UTF8)
$beforeDoc=[xml]$beforeText
$afterDoc=[xml]$afterText
$wanted=@{
    STORAGE_WINDOW=@{H=284}; STORAGE_PAGE=@{H=215}; STORAGE_BLOCK=@{H=215}
    STORAGE_PAGE_SCROLL=@{H=215}; STORAGE_MONEY_BACK=@{Y=261}
    STORAGE_MONEY_BUTTON=@{Y=262}; STORAGE_MONEY_TEXT=@{Y=262}
    STORAGE_PLUS_MONEY_BUTTON=@{Y=262}; STORAGE_MINUS_MONEY_BUTTON=@{Y=262}
}
for($i=0;$i -lt 6;$i++){ $wanted['STORAGE_ITEM_SLOT'+$i]=@{W=215} }
$expected=$beforeText
$changes=@()
foreach($id in $wanted.Keys){
    $nodes=$afterDoc.SelectNodes('//CONTROL[@Id="'+$id+'"]')
    if($nodes.Count -ne 1){throw ('Missing/duplicate control '+$id)}
    $old=$beforeDoc.SelectSingleNode('//CONTROL[@Id="'+$id+'"]')
    foreach($attr in $wanted[$id].Keys){
        if([int]$nodes[0].WINDOW_POS.GetAttribute($attr) -ne $wanted[$id][$attr]){throw ('Wrong layout '+$id+' '+$attr)}
        $changes+=('{0}.{1}: {2} -> {3}' -f $id,$attr,$old.WINDOW_POS.GetAttribute($attr),$wanted[$id][$attr])
    }
    $pattern='(?s)(<CONTROL\s+Local="Common"\s+Id="'+[regex]::Escape($id)+'">\s*<WINDOW_POS\s+)([^>]+)(/>)'
    $matches=[regex]::Matches($expected,$pattern)
    if($matches.Count -ne 1){throw ('Unexpected XML text '+$id)}
    $attrs=$matches[0].Groups[2].Value
    foreach($attr in $wanted[$id].Keys){$attrs=[regex]::Replace($attrs,'\b'+$attr+'="\d+"',($attr+'="'+$wanted[$id][$attr]+'"'))}
    $replacement=$matches[0].Groups[1].Value+$attrs+$matches[0].Groups[3].Value
    $expected=$expected.Remove($matches[0].Index,$matches[0].Length).Insert($matches[0].Index,$replacement)
}
# Preserve the original mixture of CRLF/LF as well as all unrelated bytes.
if($afterText -cne $expected){throw 'Unexpected changes outside approved storage coordinates'}
$window=$afterDoc.SelectSingleNode('//CONTROL[@Id="STORAGE_WINDOW"]/WINDOW_POS')
$page=$afterDoc.SelectSingleNode('//CONTROL[@Id="STORAGE_PAGE"]/WINDOW_POS')
$money=$afterDoc.SelectSingleNode('//CONTROL[@Id="STORAGE_MONEY_BACK"]/WINDOW_POS')
for($row=0;$row -lt 6;$row++){
    $slot=$afterDoc.SelectSingleNode('//CONTROL[@Id="STORAGE_ITEM_SLOT'+$row+'"]/WINDOW_POS')
    if([int]$slot.Y + [int]$slot.H -gt [int]$page.H){throw 'Row exceeds page'}
    if([int]$slot.W -gt [int]$page.W){throw 'Row exceeds page width'}
}
if([int]$page.Y + [int]$page.H -ge [int]$money.Y){throw 'Grid overlaps money bar'}
if([int]$money.Y + [int]$money.H -gt [int]$window.H){throw 'Money bar exceeds window'}
$afterBytes=[Text.Encoding]::Latin1.GetBytes($afterText)
$encoded=Convert-GuiBytes $afterBytes $true
$decodedAgain=Convert-GuiBytes $encoded $false
if([Convert]::ToBase64String($decodedAgain) -cne [Convert]::ToBase64String($afterBytes)){throw 'Output cipher roundtrip failed'}
$output=Join-Path $PackageRoot 'Client\Data\Gui\uiinnercfg02.xml'
[IO.File]::WriteAllBytes($output,$encoded)
$changes | Set-Content -LiteralPath (Join-Path $PackageRoot 'QA\layout-changes.txt') -Encoding utf8
Write-Output ('PASS: 6x6 grid fits frame and money bar; only '+$wanted.Count+' storage controls changed; original cipher/other bytes preserved.')
