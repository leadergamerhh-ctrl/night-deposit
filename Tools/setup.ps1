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
$vs = if (Test-Path $vswhere) { @(& $vswhere -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath) }
if (-not $vs) { Fail "The C++ build tools are missing. Install Visual Studio with 'Game development with C++'." }
# Installed parts next to what this engine asks for. Information only: Unreal's own build tool decides.
function Names($path) { (Get-ChildItem $path -Directory -ErrorAction SilentlyContinue | ForEach-Object Name) -join ', ' }
foreach ($dir in $vs) { Write-Host "C++ tools: $dir [$(Names (Join-Path $dir 'VC\Tools\MSVC'))]" }
$kits = "${env:ProgramFiles(x86)}\Windows Kits"
Write-Host "Windows SDK: [$(Names "$kits\10\Include")]  .NET Framework SDK: [$(Names "$kits\NETFXSDK")]"
$needs = Join-Path $Engine "Engine\Config\Windows\Windows_SDK.json"
if (Test-Path $needs) { Write-Host "This engine asks for ($needs):"; Get-Content $needs | Write-Host }

$cube = Join-Path $root "Art\proof\SM_ProofCube.fbx"
if (-not (Test-Path $cube) -or (Get-Item $cube).Length -lt 1000) { Fail "Models are missing. Run: git lfs install; git lfs pull" }

& (Join-Path $Engine "Engine\Build\BatchFiles\Build.bat") NickelRainEditor Win64 Development "-Project=$project" -WaitMutex
if ($LASTEXITCODE -ne 0) { Fail "The code did not compile. The errors are above." }

# The script is named without its folder, because Unreal splits script paths at spaces. It is found in Content\Python.
$editor = Join-Path $Engine "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$proof = Join-Path $root "Saved\pipeline_proof.json"
if (Test-Path $proof) { Remove-Item $proof }
& $editor $project "-ExecutePythonScript=nr_setup.py" -unattended -nosplash -stdout | Where-Object { $_ -match "NR (PASS|FAIL)" } | Write-Host
if (-not (Test-Path $proof)) { Fail "The setup script did not finish. See Saved\Logs\NickelRain.log" }
$checks = @((Get-Content $proof -Raw | ConvertFrom-Json).checks.PSObject.Properties)
$bad = @($checks | Where-Object { -not $_.Value.ok })
# Two scale settings are compared, so one may miss a root scale of 1. Every other check has to pass.
$goodRigs = @($checks | Where-Object { $_.Name -like 'rig_*_root_scale_1' -and $_.Value.ok })
$blocking = @($bad | Where-Object { $_.Name -notlike 'rig_*_root_scale_1' })

$tests = Join-Path $root "Saved\TestReport"
if (Test-Path $tests) { Remove-Item $tests -Recurse }
& $editor $project "-ExecCmds=Automation RunTests NickelRain; Quit" "-ReportExportPath=$tests" -unattended -nosplash -nullrhi | Out-Null
$index = Join-Path $tests "index.json"
if (-not (Test-Path $index)) { Fail "The tests did not run. See Saved\Logs\NickelRain.log" }
$r = Get-Content $index -Raw | ConvertFrom-Json
Write-Host "Tests: $($r.succeeded) passed, $($r.failed) failed"
if (Test-Path "$root\Saved\nr_metrics.json") { Write-Host "Player metrics: $(Get-Content "$root\Saved\nr_metrics.json" -Raw)" }
foreach ($b in $bad) { Write-Host "Pipeline check failed: $($b.Name) $($b.Value.detail)" -ForegroundColor Yellow }
if ($r.failed -gt 0 -or ($r.succeeded + $r.succeededWithWarnings) -eq 0) { Fail "Tests did not pass." }
if ($blocking) { Fail "Pipeline checks failed: $(($blocking | ForEach-Object Name) -join ', ')" }
if (-not $goodRigs) { Fail "Neither rig setting gives a root bone scale of 1." }
Write-Host "Root bone scale is 1 with: $(($goodRigs | ForEach-Object Name) -join ', ')"
if (-not (Test-Path (Join-Path $root "Content\NickelRain\Maps\L_GrayRoom.umap"))) { Fail "The gray room was not saved." }
if ($Open) { Start-Process (Join-Path $Engine "Engine\Binaries\Win64\UnrealEditor.exe") "`"$project`"" }
Write-Host "READY" -ForegroundColor Green
