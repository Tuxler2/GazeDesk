param(
    [switch]$Autostart
)

$ErrorActionPreference = "Stop"
$RepoDir = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$BinDir = Join-Path $env:LOCALAPPDATA "veille-wallpaper\bin"
New-Item -ItemType Directory -Force -Path $BinDir | Out-Null

# Optional: compile native Windows WorkerW C engine if MinGW gcc is available
$Gcc = Get-Command gcc -ErrorAction SilentlyContinue
if ($Gcc) {
    Write-Host "Building native Windows C wallpaper engine..."
    & gcc -O3 -mwindows "$RepoDir\native\veille_engine.c" -o "$RepoDir\native\veille-wallpaper-engine.exe" -lgdi32 -luser32 -lm
}

# Create silent GUI launcher VBS (opens Veille Wallpaper Studio with zero terminal window)
$VbsFile = Join-Path $BinDir "Veille Wallpaper.vbs"
@"
Set sh = CreateObject("WScript.Shell")
sh.Environment("Process")("PYTHONPATH") = "$RepoDir"
sh.Run "pythonw -m veille_wallpaper", 0, False
"@ | Set-Content -Encoding ASCII $VbsFile

# Create Start Menu & Desktop shortcuts so Windows users just double-click!
$WshShell = New-Object -ComObject WScript.Shell
foreach ($Dir in @(
    [Environment]::GetFolderPath("Desktop"),
    (Join-Path ([Environment]::GetFolderPath("Programs")) "Veille Wallpaper")
)) {
    New-Item -ItemType Directory -Force -Path $Dir | Out-Null
    $Link = $WshShell.CreateShortcut((Join-Path $Dir "Veille Wallpaper.lnk"))
    $Link.TargetPath = "wscript.exe"
    $Link.Arguments = "`"$VbsFile`""
    $Link.WorkingDirectory = $RepoDir
    $Link.Save()
}

# Also install CLI command for power users
$CmdFile = Join-Path $BinDir "veille-wallpaper.cmd"
@"
@echo off
setlocal
set "PYTHONPATH=$RepoDir;%PYTHONPATH%"
python -m veille_wallpaper %*
"@ | Set-Content -Encoding ASCII $CmdFile

if ($Autostart) {
    $Startup = [Environment]::GetFolderPath("Startup")
    $AutoVbs = Join-Path $Startup "Veille Wallpaper.vbs"
    @"
Set sh = CreateObject("WScript.Shell")
sh.Environment("Process")("PYTHONPATH") = "$RepoDir"
sh.Run "pythonw -m veille_wallpaper start", 0, False
"@ | Set-Content -Encoding ASCII $AutoVbs
    Write-Host "Enabled Start on Login: $AutoVbs"
}

Write-Host "Installed Veille Wallpaper Studio!"
Write-Host "Double-click 'Veille Wallpaper' on your Desktop or Start Menu to open the GUI."
