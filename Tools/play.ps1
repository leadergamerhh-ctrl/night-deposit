# Starts Nickel Rain as a game in its own window. Tools\setup.ps1 has to have run before. It changes nothing and installs nothing.
#   powershell -ExecutionPolicy Bypass -File Tools\play.ps1
#     -Start board     begin at once at the board; or loud, look (the quiet way), roam (walk through the city)
#     -Room            the plain test room            -Width 1920 -Height 1080   another window
#     -Engine "C:\Program Files\Epic Games\UE_5.8"   which Unreal, if it is not found by itself
param([string]$Engine = "", [ValidateSet("", "title", "board", "loud", "look", "roam")][string]$Start = "", [switch]$Room, [int]$Width = 1280, [int]$Height = 720)
$root = Split-Path -Parent $PSScriptRoot
$project = Join-Path $root "NickelRain.uproject"
$map = if ($Room) { "L_TestRoom" } else { "L_PortSorrow" }
if (-not $Engine) {
    $found = @(Get-ChildItem "$env:ProgramFiles\Epic Games" -Directory -ErrorAction SilentlyContinue | Where-Object { $_.Name -match '^UE_5\.\d+$' } | Sort-Object { [version]($_.Name -replace '^UE_', '') })
    if ($found) { $Engine = $found[-1].FullName }
}
$editor = if ($Engine) { Join-Path $Engine "Engine\Binaries\Win64\UnrealEditor.exe" } else { "" }
if (-not $editor -or -not (Test-Path $editor)) { Write-Host "Unreal was not found. Name its folder with -Engine." -ForegroundColor Red; exit 1 }
if (-not (Test-Path (Join-Path $root "Content\NickelRain\Maps\$map.umap"))) { Write-Host "The game is not built yet. Run Tools\setup.ps1 first." -ForegroundColor Red; exit 1 }
$begin = if ($Start) { " -nrstart=$Start" } else { "" }
Start-Process $editor "`"$project`" /Game/NickelRain/Maps/$map -game -windowed -ResX=$Width -ResY=$Height$begin"
Write-Host "The game starts in its own window. The first minutes stutter while shaders are made. Alt+F4 closes it."
