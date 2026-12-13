param([string]$Sdk = $env:ANDROID_HOME, [string]$JavaHome = $env:JAVA_HOME, [string]$Ndk = $env:ANDROID_NDK_HOME)
$ErrorActionPreference = 'Stop'
$project = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
if (-not $Sdk) { $Sdk = $env:ANDROID_SDK_ROOT }
if (-not $Sdk -and (Test-Path 'D:\envs\android_sdk')) { $Sdk = 'D:\envs\android_sdk' }
if (-not $Sdk) { throw 'Set ANDROID_HOME or pass -Sdk with Android SDK 35 and Build Tools 35.0.0.' }
if (-not $JavaHome) {
    $javac = (Get-Command javac.exe -ErrorAction Stop).Source
    $JavaHome = Split-Path (Split-Path $javac)
}
$env:JAVA_HOME = $JavaHome
$tools = Join-Path $Sdk 'build-tools\35.0.0'
$api = Join-Path $Sdk 'platforms\android-35\android.jar'
$src = Join-Path $PSScriptRoot 'src\main'
$out = Join-Path $project 'build\android'
# An isolated temporary staging area prevents stale classes entering a rebuilt APK.
$stage = Join-Path $out ('stage-' + [Guid]::NewGuid().ToString('N'))
$classes = Join-Path $stage 'classes'
$gen = Join-Path $stage 'gen'
$dex = Join-Path $stage 'dex'
New-Item -ItemType Directory -Force -Path $classes,$gen,$dex | Out-Null
function Run([string]$Exe, [string[]]$Arguments) {
    & $Exe @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$(Split-Path $Exe -Leaf) failed ($LASTEXITCODE)." }
}
if (!$Ndk) { $Ndk = Join-Path $Sdk 'ndk\28.2.13676358' }
$toolchain=Join-Path $Ndk 'build\cmake\android.toolchain.cmake'
if (!(Test-Path -LiteralPath $toolchain)) { throw 'Set ANDROID_NDK_HOME or pass -Ndk (NDK r28 or newer).' }
$cmake=Join-Path $Sdk 'cmake\3.22.1\bin\cmake.exe'
$ninja=Join-Path $Sdk 'cmake\3.22.1\bin\ninja.exe'
$native=Join-Path $project 'build\android-ndk-gallery'
try {
    Run $cmake @('-S',$project,'-B',$native,'-G','Ninja',"-DCMAKE_MAKE_PROGRAM=$ninja",
        "-DCMAKE_TOOLCHAIN_FILE=$toolchain",'-DANDROID_ABI=arm64-v8a','-DANDROID_PLATFORM=android-26',
        '-DANDROID_STL=c++_static','-DCAESARUI_BUILD_ANDROID_APP=ON','-DCAESARUI_BUILD_GALLERY=OFF',
        '-DBUILD_TESTING=OFF','-DCMAKE_BUILD_TYPE=Release')
    Run $cmake @('--build',$native,'--target','caesarui_android','--parallel','8')
    $lib=Join-Path $stage 'lib\arm64-v8a'
    New-Item -ItemType Directory -Force -Path $lib | Out-Null
    Copy-Item -LiteralPath (Join-Path $native 'libcaesarui_android.so') -Destination $lib
    $strip=Join-Path $Ndk 'toolchains\llvm\prebuilt\windows-x86_64\bin\llvm-strip.exe'
    Run $strip @('--strip-unneeded',(Join-Path $lib 'libcaesarui_android.so'))
    $unsigned = Join-Path $stage 'unsigned.apk'
    $aligned = Join-Path $stage 'aligned.apk'
    $signed = Join-Path $stage 'signed.apk'
    $zip = Join-Path $stage 'resources.zip'
    Run (Join-Path $tools 'aapt2.exe') @('compile','--dir',(Join-Path $src 'res'),'-o',$zip)
    Run (Join-Path $tools 'aapt2.exe') @('link','-I',$api,'--manifest',(Join-Path $src 'AndroidManifest.xml'),'--java',$gen,'-o',$unsigned,$zip)
    $java = @((Get-ChildItem (Join-Path $src 'java') -Recurse -Filter 'NdkGallery*.java').FullName)
    Run (Join-Path $JavaHome 'bin\javac.exe') (@('-encoding','UTF-8','--release','8','-classpath',$api,'-d',$classes) + $java)
    $jar = Join-Path $stage 'classes.jar'
    Run (Join-Path $JavaHome 'bin\jar.exe') @('cf',$jar,'-C',$classes,'.')
    Run (Join-Path $tools 'd8.bat') @('--lib',$api,'--min-api','26','--output',$dex,$jar)
    Run (Join-Path $JavaHome 'bin\jar.exe') @('uf',$unsigned,'-C',$dex,'classes.dex')
    Run (Join-Path $JavaHome 'bin\jar.exe') @('uf0',$unsigned,'-C',$stage,'lib/arm64-v8a/libcaesarui_android.so')
    Run (Join-Path $tools 'zipalign.exe') @('-P','16','-f','4',$unsigned,$aligned)
    Run (Join-Path $tools 'zipalign.exe') @('-c','-P','16','4',$aligned)
    # Stable development signature, specific to the standalone gallery, never committed.
    $homeKeys = Join-Path $env:USERPROFILE '.android'
    $key = Join-Path $homeKeys 'caesarui-gallery-debug.jks'
    if (!(Test-Path -LiteralPath $key)) {
        New-Item -ItemType Directory -Force -Path $homeKeys | Out-Null
        Run (Join-Path $JavaHome 'bin\keytool.exe') @('-genkeypair','-keystore',$key,'-storepass','android','-keypass','android','-alias','androiddebugkey','-dname','CN=CaesarUI Gallery Debug,O=CaesarUI,C=US','-keyalg','RSA','-keysize','2048','-validity','10000','-storetype','PKCS12')
    }
    Run (Join-Path $tools 'apksigner.bat') @('sign','--ks',$key,'--ks-key-alias','androiddebugkey','--ks-pass','pass:android','--key-pass','pass:android','--out',$signed,$aligned)
    Run (Join-Path $tools 'apksigner.bat') @('verify','--verbose','--print-certs',$signed)
    $final = Join-Path $out 'CaesarUIGallery.apk'
    Copy-Item -LiteralPath $signed -Destination $final -Force
    Write-Host $final
} finally {
    $stagePath = (Resolve-Path -LiteralPath $stage).Path
    $outPath = (Resolve-Path -LiteralPath $out).Path
    if ($stagePath.StartsWith($outPath + '\',[System.StringComparison]::OrdinalIgnoreCase)) {
        Remove-Item -LiteralPath $stagePath -Recurse -Force
    }
}
