param([string]$OutputDir = "ads-dist", [string]$SdkVersion = "7.2.0")
$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot -Parent
Set-Location $root
$cache = Join-Path $root "ads-deps"
$dest = Join-Path $root $OutputDir
New-Item -ItemType Directory -Force $cache,$dest | Out-Null
nuget install VungleSDKForWindowsDesktopNative -Version $SdkVersion -OutputDirectory $cache -NonInteractive
if ($LASTEXITCODE -ne 0) { throw "SDK restore failed" }
$pkg = Join-Path $cache "VungleSDKForWindowsDesktopNative.$SdkVersion"
$header = Get-ChildItem $pkg -Filter LiftoffAds.h -Recurse | Select-Object -First 1
if (!$header) { throw "Missing LiftoffAds.h" }
$libs = @(Get-ChildItem $pkg -Filter *.lib -Recurse | Where-Object {
    $_.FullName -notmatch '[\\/](x86|win32|arm64)[\\/]' -or $_.FullName -match '[\\/](x64|amd64|win-x64)[\\/]'
})
if (!$libs.Count) { throw "No SDK x64 libraries found" }
$zip = Join-Path $cache "sdl.zip"
if (!(Test-Path $zip)) {
    Invoke-WebRequest "https://github.com/libsdl-org/SDL/releases/download/release-2.30.12/SDL2-devel-2.30.12-VC.zip" -OutFile $zip
}
Expand-Archive $zip -DestinationPath $cache -Force
$sdl = Join-Path $cache "SDL2-2.30.12"
$include = Join-Path $sdl "include"
$args = @("/nologo","/std:c++17","/EHsc","/MD","/LD","/I$($header.Directory.FullName)","/I$include",
    "$root\ads\bridge.cpp","/link","/OUT:$dest\JellyAds.dll","ole32.lib","user32.lib")
$args += @($libs | ForEach-Object FullName)
& cl.exe @args
if ($LASTEXITCODE -ne 0) { throw "SDK bridge build failed" }
Get-ChildItem $pkg -Filter *.dll -Recurse | Where-Object {
    $_.FullName -notmatch '[\\/](x86|arm64)[\\/]'
} | ForEach-Object { Copy-Item $_.FullName $dest -Force }
Copy-Item "$root\ads\JellyAds.ini.example" "$dest\JellyAds.ini" -Force
