# Run in the October 2026 GDK command prompt (PowerShell).
[CmdletBinding()]
param(
  [Parameter(Mandatory=$true)][string]$GameDirectory,
  [Parameter(Mandatory=$true)][string]$Icon,
  [Parameter(Mandatory=$true)][string]$OutputDirectory,
  [Parameter(Mandatory=$true)][string]$PrivateKeyPath,
  [ValidatePattern('^\d+\.\d+\.\d+\.0$')][string]$Version = '1.0.0.0',
  [switch]$RightsConfirmed
)
$ErrorActionPreference = 'Stop'
if (!$RightsConfirmed) { throw 'Confirm redistribution rights for all audio and assets before creating the submission package.' }
$tool = (Get-Command makepkg.exe -ErrorAction Stop).Source
$source = (Resolve-Path -LiteralPath $GameDirectory).Path
$iconPath = (Resolve-Path -LiteralPath $Icon).Path
$out = [IO.Path]::GetFullPath($OutputDirectory)
$key = [IO.Path]::GetFullPath($PrivateKeyPath)
if ([IO.Path]::GetExtension($key) -ne '.lekb') { throw 'PrivateKeyPath must end in .lekb' }
if ($key.StartsWith($out.TrimEnd('\')+'\',[StringComparison]::OrdinalIgnoreCase) -or
    $key.StartsWith($source.TrimEnd('\')+'\',[StringComparison]::OrdinalIgnoreCase)) { throw 'Keep the private LEKB outside the package, source and upload directories.' }
foreach ($required in @('GelMerge.exe','SDL2.dll','SDL2_mixer.dll')) {
  if (!(Test-Path -LiteralPath (Join-Path $source $required) -PathType Leaf)) { throw "Missing $required" }
}
if (Test-Path -LiteralPath $out) { if (@(Get-ChildItem -LiteralPath $out -Force).Count) { throw 'Output directory must be empty.' } }
New-Item -ItemType Directory -Force -Path $out | Out-Null
$stage = Join-Path ([IO.Path]::GetTempPath()) ('GelMerge-'+[guid]::NewGuid().ToString())
New-Item -ItemType Directory -Path $stage | Out-Null
try {
  # Include executable, runtime DLLs and shipped notices only; no keys, diagnostics or source.
  Copy-Item -LiteralPath (Join-Path $source 'GelMerge.exe') -Destination $stage
  Get-ChildItem -LiteralPath $source -File -Filter '*.dll' | Copy-Item -Destination $stage
  Get-ChildItem -LiteralPath $source -File | Where-Object { $_.Extension -in '.txt','.md' } | Copy-Item -Destination $stage
  if (Test-Path (Join-Path $source 'mixer-notices')) { Copy-Item (Join-Path $source 'mixer-notices') -Destination $stage -Recurse }
  [xml]$cfg = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'MicrosoftGame.config') -Raw
  $cfg.Game.Identity.Version = $Version
  $cfg.Save((Join-Path $stage 'MicrosoftGame.config'))
  Add-Type -AssemblyName System.Drawing
  $img = [System.Drawing.Image]::FromFile($iconPath)
  try {
    if ($img.Width -ne $img.Height) { throw 'Use a square, approved game icon.' }
    foreach ($asset in @(@{Name='StoreLogo.png';Size=100},@{Name='Logo.png';Size=150},@{Name='SmallLogo.png';Size=44},@{Name='LargeLogo.png';Size=480})) {
      $bmp = New-Object System.Drawing.Bitmap($asset.Size,$asset.Size,[System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
      $g = [System.Drawing.Graphics]::FromImage($bmp)
      try {
        $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
        $g.DrawImage($img,0,0,$asset.Size,$asset.Size)
        $bmp.Save((Join-Path $stage $asset.Name),[System.Drawing.Imaging.ImageFormat]::Png)
      } finally { $g.Dispose(); $bmp.Dispose() }
    }
  } finally { $img.Dispose() }
  if (!(Test-Path -LiteralPath $key)) {
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $key) | Out-Null
    & $tool genkey /ekb $key
    if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $key)) { throw 'Key generation failed.' }
  }
  # The explicit MSIXVC2 flag requires the October 2026 GDK.
  & $tool pack /msixvc2 /pc /d $stage /pd $out /lk $key
  if ($LASTEXITCODE -ne 0) { throw "makepkg failed: $LASTEXITCODE" }
  foreach ($ext in '*.msixvc','*.ekb') {
    if (!(Get-ChildItem -LiteralPath $out -File -Filter $ext)) { throw "Missing expected output: $ext" }
  }
  Get-ChildItem -LiteralPath $out
  Write-Host 'Package generated. Check Submission Validator output and test installation before upload. Keep the LEKB private.'
} finally { Remove-Item -LiteralPath $stage -Recurse -Force }
