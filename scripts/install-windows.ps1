param(
    [switch]$Autostart
)

$ErrorActionPreference = "Stop"
$RepoDir = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$InstallDir = Join-Path $env:LOCALAPPDATA "GazeDesk"
$TargetExe = Join-Path $InstallDir "GazeDesk.exe"
New-Item -ItemType Directory -Force -Path $InstallDir | Out-Null

$LocalExe = Join-Path $RepoDir "dist\GazeDesk.exe"
if (Test-Path $LocalExe) {
    Copy-Item -Force $LocalExe $TargetExe
} else {
    Write-Host "Downloading latest GazeDesk.exe from GitHub Releases..."
    $Rel = Invoke-RestMethod -Uri "https://api.github.com/repos/Tuxler2/GazeDesk/releases/latest" -Headers @{ "User-Agent" = "GazeDesk-Installer" }
    $Asset = $Rel.assets | Where-Object { $_.name -eq "GazeDesk.exe" } | Select-Object -First 1
    if (-not $Asset) { throw "No GazeDesk.exe asset found in latest GitHub Release." }
    Invoke-WebRequest -Uri $Asset.browser_download_url -OutFile $TargetExe
}

$WshShell = New-Object -ComObject WScript.Shell
foreach ($Dir in @(
    [Environment]::GetFolderPath("Desktop"),
    (Join-Path ([Environment]::GetFolderPath("Programs")) "GazeDesk")
)) {
    New-Item -ItemType Directory -Force -Path $Dir | Out-Null
    $Link = $WshShell.CreateShortcut((Join-Path $Dir "GazeDesk.lnk"))
    $Link.TargetPath = $TargetExe
    $Link.WorkingDirectory = $InstallDir
    $Link.Save()
}

if ($Autostart) {
    Set-ItemProperty -Path "HKCU:\Software\Microsoft\Windows\CurrentVersion\Run" -Name "GazeDesk" -Value "`"$TargetExe`" --wallpaper"
    Write-Host "Enabled Launch on Login."
}

Write-Host "Installed GazeDesk to: $TargetExe"
Write-Host "Double-click 'GazeDesk' on your Desktop or Start Menu to open."
