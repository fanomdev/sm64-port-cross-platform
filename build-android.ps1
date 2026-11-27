# Build the native ARM64 Android APK from the existing project.
# Requires: JDK 17+, Android SDK (build-tools 35, platform 35), NDK 27, 7-Zip.
# The ROM-derived assets in build\us_pc must already exist (run build.ps1 once).

$ErrorActionPreference = 'Stop'
$env:TEMP = 'H:\SM64Temp'
$env:TMP  = $env:TEMP

$sdk = 'D:\Android\Sdk'
$ndk = Join-Path $sdk 'ndk\27.0.12077973'
$buildTools = Join-Path $sdk 'build-tools\35.0.0'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$project = Join-Path $root 'android\project'
$apkDir = Join-Path $root 'android\apk'
$apk = Join-Path $root 'sm64-port-arm64.apk'

$env:NDK_PROJECT_PATH = $project
$env:PATH = 'E:\scoop\apps\mingw\current\bin;E:\scoop\apps\git\current\usr\bin;' + $env:PATH

Write-Host 'Building native ARM64 library...'
& (Join-Path $ndk 'ndk-build.cmd') -C $project -j4
if ($LASTEXITCODE -ne 0) { throw "ndk-build failed: $LASTEXITCODE" }

Write-Host 'Assembling APK...'
if (Test-Path -LiteralPath $apkDir) { Remove-Item -LiteralPath $apkDir -Recurse -Force }
New-Item -ItemType Directory -Force -Path $apkDir | Out-Null
Get-ChildItem -LiteralPath (Join-Path $root 'android\skeleton') | ForEach-Object {
    Copy-Item -LiteralPath $_.FullName -Destination $apkDir -Recurse -Force
}
Copy-Item -LiteralPath (Join-Path $project 'libs\arm64-v8a\libmain.so') -Destination (Join-Path $apkDir 'lib\arm64-v8a') -Force

$unsigned = Join-Path $root 'android\sm64-unsigned.apk'
$aligned = Join-Path $root 'android\sm64-aligned.apk'
if (Test-Path -LiteralPath $unsigned) { Remove-Item -LiteralPath $unsigned -Force }
& 'E:\scoop\shims\7z.exe' a -tzip $unsigned "$apkDir\*" -mx=9 | Out-Null
& (Join-Path $buildTools 'zipalign.exe') -f -p 4 $unsigned $aligned | Out-Null

$keystore = Join-Path $root 'android\debug.jks'
if (-not (Test-Path -LiteralPath $keystore)) {
    & 'C:\Program Files\Eclipse Adoptium\jdk-17.0.21.9-hotspot\bin\keytool.exe' -genkeypair `
        -alias sm64 -keyalg RSA -keysize 2048 -validity 10000 -keystore $keystore `
        -storepass android -keypass android -dname 'CN=SM64Port' | Out-Null
}
if (Test-Path -LiteralPath $apk) { Remove-Item -LiteralPath $apk -Force }
& (Join-Path $buildTools 'apksigner.bat') sign --ks $keystore `
    --ks-pass pass:android --key-pass pass:android --out $apk $aligned | Out-Null

& (Join-Path $buildTools 'apksigner.bat') verify $apk
Write-Host "APK: $apk"
