# Starts Night Deposit as a game in its own window. Tools\setup.ps1 has to have run before. It changes nothing and installs nothing.
#   powershell -ExecutionPolicy Bypass -File Tools\play.ps1
#     -Start board     begin at once at the board; or loud, look (the quiet way), roam (walk through the city)
#     -Room            the plain test room            -Width 1920 -Height 1080   another window
#     -Measure         shows how long each picture takes, for finding out what is slow
#     -Engine "C:\Program Files\Epic Games\UE_5.8"   which Unreal, if it is not found by itself
param([string]$Engine = "", [ValidateSet("", "title", "board", "loud", "look", "roam")][string]$Start = "", [switch]$Room, [switch]$Measure, [int]$Width = 1280, [int]$Height = 720)
$root = Split-Path -Parent $PSScriptRoot
$project = Join-Path $root "NickelRain.uproject"
$map = if ($Room) { "L_TestRoom" } else { "L_PortSorrow" }
if (-not $Engine) {
    $found = @(Get-ChildItem "$env:ProgramFiles\Epic Games" -Directory -ErrorAction SilentlyContinue | Where-Object { $_.Name -match '^UE_5\.\d+$' } | Sort-Object { [version]($_.Name -replace '^UE_', '') })
    # the same choice as Tools\setup.ps1, which built the game: the first one from 5.5 on
    $fit = @($found | Where-Object { [version]($_.Name -replace '^UE_', '') -ge [version]"5.5" })
    if ($fit) { $Engine = $fit[0].FullName }
}
$editor = if ($Engine) { Join-Path $Engine "Engine\Binaries\Win64\UnrealEditor.exe" } else { "" }
if (-not $editor -or -not (Test-Path $editor)) { Write-Host "Unreal was not found. Name its folder with -Engine." -ForegroundColor Red; exit 1 }
if (-not (Test-Path (Join-Path $root "Content\NickelRain\Maps\$map.umap"))) { Write-Host "The game is not built yet. Run Tools\setup.ps1 first." -ForegroundColor Red; exit 1 }
if (Get-Process UnrealEditor, UnrealEditor-Cmd -ErrorAction SilentlyContinue) { Write-Host "Unreal is already open. Two of them may not fit into the memory, and both get slow. Close the other one if the game stutters or stops." -ForegroundColor Yellow }
$begin = if ($Start) { " -nrstart=$Start" } else { "" }
$tell = if ($Measure) { " -ExecCmds=`"stat unit,stat gpu`"" } else { "" }
Start-Process $editor "`"$project`" /Game/NickelRain/Maps/$map -game -windowed -ResX=$Width -ResY=$Height$begin$tell"
Write-Host "The game starts in its own window. The first minutes stutter while shaders are made. Alt+F4 closes it."
