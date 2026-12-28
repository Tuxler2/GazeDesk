param(
    [switch]$Autostart
)

$ErrorActionPreference = "Stop"
$RepoDir = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$InstallDir = Join-Path $env:LOCALAPPDATA "GlimDesk"
$TargetExe = Join-Path $InstallDir "GlimDesk.exe"
New-Item -ItemType Directory -Force -Path $InstallDir | Out-Null

$LocalExe = Join-Path $RepoDir "dist\GlimDesk.exe"
if (Test-Path $LocalExe) {
    Copy-Item -Force $LocalExe $TargetExe
} else {
    Write-Host "Downloading latest GlimDesk.exe from GitHub Releases..."
    $Rel = Invoke-RestMethod -Uri "https://api.github.com/repos/Tuxler2/GlimDesk/releases/latest" -Headers @{ "User-Agent" = "GlimDesk-Installer" }
    $Asset = $Rel.assets | Where-Object { $_.name -eq "GlimDesk.exe" } | Select-Object -First 1
    if (-not $Asset) { throw "No GlimDesk.exe asset found in latest GitHub Release." }
    Invoke-WebRequest -Uri $Asset.browser_download_url -OutFile $TargetExe
}

$WshShell = New-Object -ComObject WScript.Shell
foreach ($Dir in @(
    [Environment]::GetFolderPath("Desktop"),
    (Join-Path ([Environment]::GetFolderPath("Programs")) "GlimDesk")
)) {
    New-Item -ItemType Directory -Force -Path $Dir | Out-Null
    $Link = $WshShell.CreateShortcut((Join-Path $Dir "GlimDesk.lnk"))
    $Link.TargetPath = $TargetExe
    $Link.WorkingDirectory = $InstallDir
    $Link.Save()
}

if ($Autostart) {
    Set-ItemProperty -Path "HKCU:\Software\Microsoft\Windows\CurrentVersion\Run" -Name "GlimDesk" -Value "`"$TargetExe`" --wallpaper"
    Write-Host "Enabled Launch on Login."
}

Write-Host "Installed GlimDesk to: $TargetExe"
Write-Host "Double-click 'GlimDesk' on your Desktop or Start Menu to open."
