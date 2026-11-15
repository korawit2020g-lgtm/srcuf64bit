param(
    [Parameter(Mandatory=$true)]
    [string]$Stage,
    [string]$SourceRoot = 'D:\srcuf64bit',
    [string]$Configuration = 'Release',
    [string]$Platform = 'x64'
)

$ErrorActionPreference = 'Stop'
$stagePath = [IO.Path]::GetFullPath($Stage)
$packageRoot = [IO.Path]::GetFullPath('D:\srcuf\_Package\ชีวิตของแรน')
if (-not $stagePath.StartsWith($packageRoot + [IO.Path]::DirectorySeparatorChar,
        [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Stage must be a versioned directory below D:\srcuf\_Package\ชีวิตของแรน.'
}
if (-not (Test-Path -LiteralPath (Join-Path $stagePath 'Before') -PathType Container)) {
    throw 'The immutable Before directory is required before an isolated build.'
}

$msbuild = 'C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
$dumpbin = 'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.50.35717\bin\Hostx64\x64\dumpbin.exe'
$solution = Join-Path $SourceRoot 'RanOnline-Server-x64.sln'
$overrides = Join-Path $PSScriptRoot 'RanLifeIsolatedBuild.targets'
foreach ($required in @($msbuild,$solution,$overrides)) {
    if (-not (Test-Path -LiteralPath $required -PathType Leaf)) { throw "Missing build input: $required" }
}
if (-not (Test-Path -LiteralPath $dumpbin -PathType Leaf)) {
    $dumpbin = Get-ChildItem -LiteralPath 'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC' `
        -Filter dumpbin.exe -Recurse | Where-Object FullName -Like '*\Hostx64\x64\dumpbin.exe' |
        Sort-Object FullName -Descending | Select-Object -First 1 -ExpandProperty FullName
}
if (-not $dumpbin) { throw 'dumpbin.exe was not found.' }

$qa = Join-Path $stagePath 'QA'
$server = Join-Path $stagePath 'Server'
$symbols = Join-Path $stagePath 'Symbols'
$dependencies = Join-Path $server 'Dependencies'
foreach ($directory in @($qa,$server,$symbols,$dependencies)) {
    [IO.Directory]::CreateDirectory($directory) | Out-Null
}

$guardNames = @('ServerField.exe','ServerAgent.exe','ServerLogin.exe','ServerSession.exe',
    'BugTrap.dll','D3DX9_43.dll','mfc140.dll','msvcp140.dll','vcruntime140.dll','vcruntime140_1.dll')
$liveBin = Join-Path $SourceRoot "_Bin\$Platform\$Configuration"
$guard = foreach ($name in $guardNames) {
    $path = Join-Path $liveBin $name
    if (Test-Path -LiteralPath $path -PathType Leaf) {
        [pscustomobject]@{ Path=$path; SHA256=(Get-FileHash -Algorithm SHA256 -LiteralPath $path).Hash }
    }
}
$guard | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $qa 'original-output-hashes.json') -Encoding utf8

$env:_CL_ = '/Gm-'
$targets = 'ServerSession;ServerLogin;ServerAgent;ServerField'
$arguments = @(
    $solution, "/t:$targets", "/p:Configuration=$Configuration", "/p:Platform=$Platform",
    "/p:RanLifeOutputRoot=$stagePath", "/p:ForceImportAfterCppTargets=$overrides",
    '/p:PostBuildEventUseInBuild=false', '/m:2', '/v:quiet', '/nologo',
    '/clp:ErrorsOnly;Summary', "/flp:LogFile=$qa\server-build.log;Verbosity=normal"
)
& $msbuild @arguments
$buildExit = $LASTEXITCODE

foreach ($item in $guard) {
    if ((Get-FileHash -Algorithm SHA256 -LiteralPath $item.Path).Hash -ne $item.SHA256) {
        throw "Isolated build changed an original output: $($item.Path)"
    }
}
if ($buildExit -ne 0) { throw "Integrated server build failed with exit code $buildExit." }

$products = @()
foreach ($name in @('ServerSession','ServerLogin','ServerAgent','ServerField')) {
    $built = Join-Path $stagePath "Build\$name\$name.exe"
    if (-not (Test-Path -LiteralPath $built -PathType Leaf)) { throw "Missing isolated product: $built" }
    $stagedName = "${name}_1.exe"
    $staged = Join-Path $server $stagedName
    Copy-Item -LiteralPath $built -Destination $staged -Force
    $headers = & $dumpbin /nologo /headers $staged 2>&1
    if ($LASTEXITCODE -ne 0 -or ($headers -join "`n") -notmatch 'machine \(x64\)') {
        throw "$stagedName is not an x64 PE image."
    }
    $pdb = Join-Path $stagePath "Build\$name\$name.pdb"
    if (Test-Path -LiteralPath $pdb -PathType Leaf) {
        Copy-Item -LiteralPath $pdb -Destination (Join-Path $symbols "${name}_1.pdb") -Force
    }
    $map = Join-Path $stagePath "Build\$name\$name.map"
    if (Test-Path -LiteralPath $map -PathType Leaf) {
        Copy-Item -LiteralPath $map -Destination (Join-Path $symbols "${name}_1.map") -Force
    }
    $products += [pscustomobject]@{
        File = "Server\$stagedName"
        SHA256 = (Get-FileHash -Algorithm SHA256 -LiteralPath $staged).Hash
        Bytes = (Get-Item -LiteralPath $staged).Length
        Architecture = 'x64'
    }
}

foreach ($name in @('BugTrap.dll','D3DX9_43.dll','mfc140.dll','msvcp140.dll','vcruntime140.dll','vcruntime140_1.dll')) {
    $source = Join-Path $liveBin $name
    if (Test-Path -LiteralPath $source -PathType Leaf) {
        $target = Join-Path $dependencies $name
        Copy-Item -LiteralPath $source -Destination $target -Force
        $products += [pscustomobject]@{
            File = "Server\Dependencies\$name"
            SHA256 = (Get-FileHash -Algorithm SHA256 -LiteralPath $target).Hash
            Bytes = (Get-Item -LiteralPath $target).Length
            Architecture = 'dependency'
        }
    }
}

$products | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $qa 'products.json') -Encoding utf8
$products | Format-Table -AutoSize
