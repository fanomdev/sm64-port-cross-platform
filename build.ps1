param(
    [switch]$Console,
    [switch]$Clean
)

$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$env:TEMP = Join-Path (Split-Path -Parent $root) 'SM64Temp'
$env:TMP  = $env:TEMP
New-Item -ItemType Directory -Force -Path $env:TEMP | Out-Null

$env:PATH = @(
    (Join-Path $root 'bin'),                              # python3.exe + hexdump shims
    'E:\scoop\apps\git\current\usr\bin',                  # sh, rm, cp, etc.
    'E:\scoop\apps\mingw\current\bin',                    # gcc, g++, make
    'C:\Users\ayanb\AppData\Local\Programs\Python\Python314',
    'E:\scoop\shims'
) -join ';' + ';' + $env:PATH
$env:SHELL = 'E:\scoop\apps\git\current\usr\bin\sh.exe'

Set-Location $root

if (-not (Test-Path 'baserom.us.z64')) {
    throw "Place baserom.us.z64 (Super Mario 64 USA, SHA1 9bef1128717f958171a4afac3ed78ee2bb4e86ce) in $root"
}

if ($Clean) { make clean }

$ldflags = @()
if ($Console) {
    $ldflags = @('PLATFORM_LDFLAGS=-lm -lxinput9_1_0 -lole32 -no-pie -mconsole -lgdi32 -static')
}

& make HOST_ENV=MinGW @ldflags -j4
if ($LASTEXITCODE -ne 0) { throw "make failed with exit code $LASTEXITCODE" }

$exe = Join-Path $root 'build\us_pc\sm64.us.exe'
Write-Host "Built: $exe"
Write-Host "Run:   & '$exe'"
