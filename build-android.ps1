# Build the native ARM64 Android APK from the existing project.
# Produces a properly compiled DEX + resources (with app icon) plus libmain.so.
# Requires: JDK 17, Android SDK (build-tools 35, platform 35), NDK 27, 7-Zip.
# The ROM-derived assets in build/us_pc must already exist (run build.ps1 once).

$ErrorActionPreference = 'Stop'
$env:TEMP = 'H:\SM64Temp'
$env:TMP  = $env:TEMP

$sdk = 'D:\Android\Sdk'
$ndk = Join-Path $sdk 'ndk\27.0.12077973'
$bt = Join-Path $sdk 'build-tools\35.0.0'
$jar = Join-Path $sdk 'platforms\android-35\android.jar'
$jdk = 'C:\Program Files\Eclipse Adoptium\jdk-17.0.21.9-hotspot\bin'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$project = Join-Path $root 'android\project'
$app = Join-Path $root 'android\app'
$apk = Join-Path $root 'sm64-port-arm64.apk'

$env:NDK_PROJECT_PATH = $project
$env:PATH = 'E:\scoop\apps\mingw\current\bin;E:\scoop\apps\git\current\usr\bin;' + $env:PATH

Write-Host 'Building native ARM64 library...'
& (Join-Path $ndk 'ndk-build.cmd') -C $project -j4
if ($LASTEXITCODE -ne 0) { throw "ndk-build failed: $LASTEXITCODE" }

Write-Host 'Compiling Android resources...'
$b = Join-Path $app 'build'
if (Test-Path -LiteralPath $b) { Remove-Item -LiteralPath $b -Recurse -Force }
New-Item -ItemType Directory -Force -Path (Join-Path $b 'gen'), (Join-Path $b 'classes'), (Join-Path $b 'dex') | Out-Null
& (Join-Path $bt 'aapt2.exe') compile --dir (Join-Path $app 'res') -o (Join-Path $b 'res.flata')
& (Join-Path $bt 'aapt2.exe') link -o (Join-Path $b 'resources.apk') -I $jar `
    --manifest (Join-Path $app 'AndroidManifest.xml') --java (Join-Path $b 'gen') `
    --min-sdk-version 21 --target-sdk-version 35 (Join-Path $b 'res.flata')

Write-Host 'Compiling Java and DEX...'
$srcs = @(Get-ChildItem (Join-Path $app 'java') -Recurse -File -Filter *.java | ForEach-Object { $_.FullName })
$srcs += @(Get-ChildItem (Join-Path $b 'gen') -Recurse -File -Filter *.java | ForEach-Object { $_.FullName })
& (Join-Path $jdk 'javac.exe') -nowarn -source 8 -target 8 -cp $jar -d (Join-Path $b 'classes') @srcs
$classes = @(Get-ChildItem (Join-Path $b 'classes') -Recurse -File -Filter *.class | ForEach-Object { $_.FullName })
& (Join-Path $bt 'd8.bat') --lib $jar --min-api 21 --output (Join-Path $b 'dex') @classes

Write-Host 'Assembling APK...'
$stage = Join-Path $root 'android\apk'
if (Test-Path -LiteralPath $stage) { Remove-Item -LiteralPath $stage -Recurse -Force }
New-Item -ItemType Directory -Force -Path (Join-Path $stage 'lib\arm64-v8a') | Out-Null
& 'E:\scoop\shims\7z.exe' x (Join-Path $b 'resources.apk') "-o$stage" -y | Out-Null
Copy-Item -LiteralPath (Join-Path $b 'dex\classes.dex') -Destination $stage -Force
Copy-Item -LiteralPath (Join-Path $project 'libs\arm64-v8a\libmain.so') -Destination (Join-Path $stage 'lib\arm64-v8a') -Force
Copy-Item -LiteralPath (Join-Path $root 'android\skeleton\lib\arm64-v8a\libSDL2.so'), `
    (Join-Path $root 'android\skeleton\lib\arm64-v8a\libhidapi.so') -Destination (Join-Path $stage 'lib\arm64-v8a') -Force

$unsigned = Join-Path $root 'android\sm64-unsigned.apk'
$aligned = Join-Path $root 'android\sm64-aligned.apk'
if (Test-Path -LiteralPath $unsigned) { Remove-Item -LiteralPath $unsigned -Force }
# Android 30+ requires resources.arsc to be STORED (uncompressed) and 4-byte aligned.
# 7-Zip's default compression would make the package fail to install / crash on launch.
& 'E:\scoop\shims\7z.exe' a -tzip -mx=9 $unsigned "$stage\*" -xr!resources.arsc | Out-Null
& 'E:\scoop\shims\7z.exe' a -tzip -mx=0 $unsigned (Join-Path $stage 'resources.arsc') | Out-Null
& (Join-Path $bt 'zipalign.exe') -f -p 16384 $unsigned $aligned | Out-Null

$keystore = Join-Path $root 'android\debug.jks'
if (-not (Test-Path -LiteralPath $keystore)) {
    & (Join-Path $jdk 'keytool.exe') -genkeypair -alias sm64 -keyalg RSA -keysize 2048 `
        -validity 10000 -keystore $keystore -storepass android -keypass android `
        -dname 'CN=SM64Port' | Out-Null
}
if (Test-Path -LiteralPath $apk) { Remove-Item -LiteralPath $apk -Force }
& (Join-Path $bt 'apksigner.bat') sign --ks $keystore --ks-pass pass:android `
    --key-pass pass:android --out $apk $aligned | Out-Null
& (Join-Path $bt 'apksigner.bat') verify --verbose $apk
Write-Host "APK: $apk"
