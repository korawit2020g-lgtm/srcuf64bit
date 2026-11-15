param([string]$PackageRoot='D:\srcuf64bit\_Package\ServerCharWireFix-x64-20261016')
$ErrorActionPreference='Stop'
$build='D:\srcuf64bit\_Bin\x64\Release'
$redist='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Redist\MSVC\14.51.36231\x64'
$crt=$redist+'\Microsoft.VC145.CRT'
$mfc=$redist+'\Microsoft.VC145.MFC'
$dump='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\dumpbin.exe'
$changed=(Get-Item -LiteralPath 'D:\srcuf64bit\Lib_Client\G-Logic\GLCharData.h').LastWriteTimeUtc
function Assert-X64([string]$path){
    $b=[IO.File]::ReadAllBytes($path)
    if($b.Length -lt 64 -or $b[0] -ne 77 -or $b[1] -ne 90){throw ('Not PE: '+$path)}
    $pe=[BitConverter]::ToInt32($b,60)
    if($pe -lt 0 -or $pe+6 -gt $b.Length -or [BitConverter]::ToUInt16($b,$pe+4) -ne 0x8664){throw ('Not x64: '+$path)}
}
function Stage([string]$source,[string]$name){
    Assert-X64 $source
    $dest=$PackageRoot+'\Server\'+$name
    Copy-Item -LiteralPath $source -Destination $dest
    if((Get-FileHash -LiteralPath $source).Hash -ne (Get-FileHash -LiteralPath $dest).Hash){throw ('Copy mismatch: '+$name)}
}
foreach($name in @('ServerSession','ServerField','ServerAgent','ServerLogin')){
    $exe=$build+'\'+$name+'.exe'
    if((Get-Item -LiteralPath $exe).LastWriteTimeUtc -le $changed){throw ('Stale EXE: '+$exe)}
    Stage $exe ($name+'.exe')
    Copy-Item -LiteralPath ($build+'\map_pdb\'+$name+'.pdb') -Destination ($PackageRoot+'\Symbols\'+$name+'.pdb')
}
Stage ($build+'\BugTrap.dll') 'BugTrap.dll'
Stage 'D:\srcuf64bit\ThirdParty\Microsoft.DXSDK.D3DX.9.29.952.3\build\native\release\bin\x64\D3DX9_43.dll' 'D3DX9_43.dll'
Stage ($mfc+'\mfc140.dll') 'mfc140.dll'
foreach($name in @('msvcp140.dll','vcruntime140.dll','vcruntime140_1.dll')){Stage ($crt+'\'+$name) $name}
$checked=@{}
$dependencies=@()
while($true){
    $next=Get-ChildItem -LiteralPath ($PackageRoot+'\Server') -File | Where-Object {-not $checked.ContainsKey($_.Name)} | Select-Object -First 1
    if(-not $next){break}
    $checked[$next.Name]=$true
    $out=& $dump /nologo /dependents $next.FullName
    if($LASTEXITCODE -ne 0){throw ('Import inspection failed: '+$next.Name)}
    $out | Set-Content -LiteralPath ($PackageRoot+'\QA\imports-'+$next.Name+'.txt') -Encoding utf8
    $names=@($out | Where-Object {$_ -match '^\s+[A-Za-z0-9_.-]+\.dll\s*$'} | ForEach-Object {$_.Trim()})
    foreach($name in $names){
        $local=$PackageRoot+'\Server\'+$name
        if(-not (Test-Path -LiteralPath $local)){
            if(Test-Path -LiteralPath ($crt+'\'+$name)){Stage ($crt+'\'+$name) $name}
            elseif(Test-Path -LiteralPath ($mfc+'\'+$name)){Stage ($mfc+'\'+$name) $name}
        }
        if(Test-Path -LiteralPath $local){$resolved='Packaged x64'; Assert-X64 $local}
        elseif($name -match '^(api-ms-|ext-ms-)'){$resolved='Windows API set'}
        elseif(Test-Path -LiteralPath ($env:SystemRoot+'\System32\'+$name)){$resolved='Windows System32'; Assert-X64 ($env:SystemRoot+'\System32\'+$name)}
        else{throw ('Unresolved dependency: '+$next.Name+' -> '+$name)}
        $dependencies += [pscustomobject]@{Module=$next.Name;Import=$name;Resolved=$resolved}
    }
}
$dependencies | ConvertTo-Json | Set-Content -LiteralPath ($PackageRoot+'\QA\dependencies.json') -Encoding utf8
$manifest=@(Get-ChildItem -LiteralPath ($PackageRoot+'\Server') -File | ForEach-Object {
    Assert-X64 $_.FullName
    [pscustomobject]@{Name=$_.Name;Machine='0x8664';Bytes=$_.Length;LastWriteTime=$_.LastWriteTime;SHA256=(Get-FileHash -LiteralPath $_.FullName).Hash}
})
$manifest | ConvertTo-Json | Set-Content -LiteralPath ($PackageRoot+'\manifest.json') -Encoding utf8
$manifest | Format-Table Name,Machine,Bytes,LastWriteTime -AutoSize
