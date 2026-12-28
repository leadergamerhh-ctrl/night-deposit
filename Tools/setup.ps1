# Finds Unreal, compiles Nickel Rain, runs the pipeline proof, builds the gray room and runs the tests.
# Usage:  powershell -ExecutionPolicy Bypass -File Tools\setup.ps1 [-Engine "C:\Program Files\Epic Games\UE_5.5"] [-Open]
param([string]$Engine = "", [switch]$Open)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$project = Join-Path $root "NickelRain.uproject"

function Fail($text) { Write-Host "STOPPED: $text" -ForegroundColor Red; exit 1 }

if (-not $Engine) {
    $found = Get-ChildItem "HKLM:\SOFTWARE\EpicGames\Unreal Engine" -ErrorAction SilentlyContinue |
        Where-Object { $_.PSChildName -match '^5\.\d+$' } |
        ForEach-Object { [pscustomobject]@{ Version = [version]$_.PSChildName; Path = (Get-ItemProperty $_.PSPath).InstalledDirectory } } |
        Where-Object { $_.Path -and (Test-Path $_.Path) } | Sort-Object Version -Descending
    if (-not $found) { Fail "Unreal Engine 5 was not found. Pass its folder with -Engine." }
    $Engine = @($found)[0].Path
}
$versionFile = Join-Path $Engine "Engine\Build\Build.version"
if (-not (Test-Path $versionFile)) { Fail "$Engine is not an Unreal Engine folder." }
$v = Get-Content $versionFile -Raw | ConvertFrom-Json
$version = "$($v.MajorVersion).$($v.MinorVersion)"
Write-Host "Unreal $version.$($v.PatchVersion) at $Engine"
if ([version]$version -lt [version]"5.5") { Fail "Nickel Rain needs Unreal 5.5 or newer." }

Write-Host "Graphics: $((Get-CimInstance Win32_VideoController | ForEach-Object Name) -join ', ')"
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$cpp = if (Test-Path $vswhere) { & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property displayName }
if (-not $cpp) { Fail "The C++ build tools are missing. Install Visual Studio with 'Game development with C++'." }
Write-Host "C++ tools: $cpp"

$cube = Join-Path $root "Art\proof\SM_ProofCube.fbx"
if (-not (Test-Path $cube) -or (Get-Item $cube).Length -lt 1000) { Fail "Models are missing. Run: git lfs install; git lfs pull" }

& (Join-Path $Engine "Engine\Build\BatchFiles\Build.bat") NickelRainEditor Win64 Development "-Project=$project" -WaitMutex
if ($LASTEXITCODE -ne 0) { Fail "The code did not compile. The errors are above." }

$editor = Join-Path $Engine "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$proof = Join-Path $root "Saved\pipeline_proof.json"
if (Test-Path $proof) { Remove-Item $proof }
& $editor $project "-ExecutePythonScript=$(Join-Path $root 'Content\Python\nr_setup.py')" -unattended -nosplash -stdout | Select-String "NR PASS|NR FAIL"
if (-not (Test-Path $proof)) { Fail "The setup script did not finish. See Saved\Logs\NickelRain.log" }
$bad = (Get-Content $proof -Raw | ConvertFrom-Json).checks.PSObject.Properties | Where-Object { -not $_.Value.ok }

$tests = Join-Path $root "Saved\TestReport"
if (Test-Path $tests) { Remove-Item $tests -Recurse }
& $editor $project "-ExecCmds=Automation RunTests NickelRain; Quit" "-ReportExportPath=$tests" -unattended -nosplash -nullrhi | Out-Null
$index = Join-Path $tests "index.json"
if (-not (Test-Path $index)) { Fail "The tests did not run. See Saved\Logs\NickelRain.log" }
$r = Get-Content $index -Raw | ConvertFrom-Json
Write-Host "Tests: $($r.succeeded) passed, $($r.failed) failed"
if (Test-Path "$root\Saved\nr_metrics.json") { Write-Host "Player metrics: $(Get-Content "$root\Saved\nr_metrics.json" -Raw)" }
if ($bad) { Write-Host "Pipeline checks to look at: $(($bad | ForEach-Object Name) -join ', ')" -ForegroundColor Yellow }
if ($r.failed -gt 0 -or ($r.succeeded + $r.succeededWithWarnings) -eq 0) { Fail "Tests did not pass." }
if ($Open) { Start-Process (Join-Path $Engine "Engine\Binaries\Win64\UnrealEditor.exe") "`"$project`"" }
Write-Host "READY" -ForegroundColor Green
