param([Parameter(Mandatory=$true)][string]$Serial,[string]$Sdk=$env:ANDROID_HOME,[string]$JavaHome=$env:JAVA_HOME,[ValidatePattern('^[a-zA-Z0-9-]{1,24}$')][string]$Visual)
$ErrorActionPreference='Stop'
if (-not $Sdk) { $Sdk=$env:ANDROID_SDK_ROOT }
if (-not $Sdk -and (Test-Path 'D:\envs\android_sdk')) { $Sdk='D:\envs\android_sdk' }
if (-not $Sdk) {throw 'Set ANDROID_HOME or pass -Sdk.'}
if (-not $JavaHome) { $JavaHome=Split-Path (Split-Path (Get-Command javac.exe -ErrorAction Stop).Source) }
$env:JAVA_HOME=$JavaHome
$bt=Join-Path $Sdk 'build-tools\35.0.0'
$api=Join-Path $Sdk 'platforms\android-35\android.jar'
$adb=Join-Path $Sdk 'platform-tools\adb.exe'
$out=Join-Path (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path 'build\android'
$src=Join-Path $PSScriptRoot 'src\androidTest'
$key=Join-Path $env:USERPROFILE '.android\caesarui-gallery-debug.jks'
$stage=Join-Path $out ('qa-'+[guid]::NewGuid().ToString('N'))
$classes=Join-Path $stage 'classes'
$dex=Join-Path $stage 'dex'
New-Item -ItemType Directory -Force -Path $classes,$dex|Out-Null
function Run([string]$Exe,[string[]]$Arguments) {
 & $Exe @Arguments
 if($LASTEXITCODE){throw "$(Split-Path $Exe -Leaf) failed ($LASTEXITCODE)"}
}
$installed=$false
try {
 $apk=Join-Path $out 'CaesarUIGallery.apk'
 if(!(Test-Path $apk) -or !(Test-Path $key)){throw 'Run build.ps1 first.'}
 $file=Join-Path $stage 'qa.apk'
 $aligned=Join-Path $stage 'aligned.apk'
 $signed=Join-Path $stage 'signed.apk'
 $jar=Join-Path $stage 'classes.jar'
 Run (Join-Path $bt 'aapt2.exe') @('link','-I',$api,'--manifest',(Join-Path $src 'AndroidManifest.xml'),'-o',$file)
 $java=@((Get-ChildItem (Join-Path $src 'java') -Recurse -Filter 'NdkGallerySmoke.java').FullName)
 Run (Join-Path $JavaHome 'bin\javac.exe') (@('-encoding','UTF-8','--release','8','-classpath',$api,'-d',$classes)+$java)
 Run (Join-Path $JavaHome 'bin\jar.exe') @('cf',$jar,'-C',$classes,'.')
 Run (Join-Path $bt 'd8.bat') @('--lib',$api,'--min-api','26','--output',$dex,$jar)
 Run (Join-Path $JavaHome 'bin\jar.exe') @('uf',$file,'-C',$dex,'classes.dex')
 Run (Join-Path $bt 'zipalign.exe') @('-f','4',$file,$aligned)
 Run (Join-Path $bt 'apksigner.bat') @('sign','--ks',$key,'--ks-key-alias','androiddebugkey','--ks-pass','pass:android','--key-pass','pass:android','--out',$signed,$aligned)
 Run $adb @('-s',$Serial,'install','-r',$apk)
 Run $adb @('-s',$Serial,'install','-r',$signed)
 $installed=$true
 $argsTest=@('-s',$Serial,'shell','am','instrument','-w','-r')
 if($Visual){$argsTest+=@('-e','visual',$Visual)}
 $argsTest+='dev.caesarui.gallery.qa/.NdkGallerySmoke'
 $result=& $adb @argsTest
 $result
 $joined=$result -join [char]10
 if($LASTEXITCODE -or ($joined -notmatch 'PASS NDK pages=19') -or ($joined -notmatch 'INSTRUMENTATION_CODE: -1')) {
   throw 'Device gallery smoke tests failed.'
 }
 if($Visual){
   $local=Join-Path $out 'visual'
   New-Item -ItemType Directory -Force -Path $local | Out-Null
   Run $adb @('-s',$Serial,'pull',"/sdcard/Android/data/dev.caesarui.gallery/files/ndk-smoke",$local)
 }
} finally {
 if($installed){ & $adb -s $Serial uninstall dev.caesarui.gallery.qa | Out-Null }
 $stagePath=(Resolve-Path -LiteralPath $stage).Path
 $outPath=(Resolve-Path -LiteralPath $out).Path
 if($stagePath.StartsWith($outPath+'\',[System.StringComparison]::OrdinalIgnoreCase)){
   Remove-Item -LiteralPath $stagePath -Recurse -Force
 }
}
