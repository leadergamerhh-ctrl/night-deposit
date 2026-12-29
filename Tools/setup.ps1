# Nickel Rain on this computer, in one command: checks what is installed, compiles, imports, builds the street, runs the tests, opens the street.
#   powershell -ExecutionPolicy Bypass -File Tools\setup.ps1
#     -Engine "C:\Program Files\Epic Games\UE_5.5"   which Unreal to use, if it is not found by itself
#     -Check    only look at what is installed        -NoOpen   do not open the street at the end
#     -Play     start the street as a game in a window instead of in the editor
#     -Low, -Full   simple or full lighting; without either, a weak graphics card gets the simple one
#     -Jobs 2   how many files are compiled at once; without it, a computer with little memory gets fewer
# (-Open is the default now and still accepted.) What it says is also kept in Saved\setup_report.txt.
param([string]$Engine = "", [switch]$Open, [switch]$NoOpen, [switch]$Play, [switch]$Check, [switch]$Low, [switch]$Full, [int]$Jobs = 0)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$project = Join-Path $root "NickelRain.uproject"
$saved = Join-Path $root "Saved"
$map = "/Game/NickelRain/Maps/L_TrialStreet"
New-Item -ItemType Directory -Force $saved | Out-Null
$report = Join-Path $saved "setup_report.txt"
Set-Content $report "Nickel Rain setup"

function Say($text, $color = "Gray") { Write-Host $text -ForegroundColor $color; Add-Content $report $text }
function Fail($text) { Say "STOPPED: $text" "Red"; exit 1 }
$script:missing = @()
function Missing($text) { $script:missing += $text }
$script:notes = @()
function Note($text) { $script:notes += $text; Say "NOTE: $text" "Yellow" }

# ---------------------------------------------------------------- 1. what is installed
Say "1 of 6  Looking at what is installed" "Cyan"
# Unreal is not always in the registry, so the list of the Epic Games Launcher and its usual folder are read as well.
function FindEngines {
    $places = @(Get-ChildItem "HKLM:\SOFTWARE\EpicGames\Unreal Engine" -ErrorAction SilentlyContinue |
        ForEach-Object { [pscustomobject]@{ Name = $_.PSChildName; Path = (Get-ItemProperty $_.PSPath).InstalledDirectory } })
    $launcher = "$env:ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat"
    if (Test-Path $launcher) {
        try { $places += @((Get-Content $launcher -Raw | ConvertFrom-Json).InstallationList | ForEach-Object { [pscustomobject]@{ Name = $_.AppName; Path = $_.InstallLocation } }) }
        catch { Say "The launcher's list of installed programs could not be read: $launcher" "Yellow" }
    }
    $places += @(Get-ChildItem "$env:ProgramFiles\Epic Games" -Directory -ErrorAction SilentlyContinue | ForEach-Object { [pscustomobject]@{ Name = $_.Name; Path = $_.FullName } })
    $places | Where-Object { $_.Name -match '^(UE_)?(5\.\d+)$' -and $_.Path -and (Test-Path (Join-Path $_.Path "Engine\Build\Build.version")) } |
        ForEach-Object { [pscustomobject]@{ Version = [version]($_.Name -replace '^UE_', ''); Path = $_.Path } } | Sort-Object Version, Path -Unique
}
if (-not $Engine) {
    $found = @(FindEngines)
    # The scripts were written for 5.5, so the version nearest to it is the safest.
    $fit = @($found | Where-Object { $_.Version -ge [version]"5.5" })
    if ($fit) { $Engine = $fit[0].Path }
    elseif ($found) { Missing "Unreal Engine 5.5 or newer. Only $(($found | ForEach-Object Version) -join ', ') is here. Epic Games Launcher > Unreal Engine > Library > the plus sign." }
    else { Missing "Unreal Engine 5.5. Epic Games Launcher > Unreal Engine > Library > the plus sign. If it is installed in an unusual place, name its folder with -Engine." }
}
$version = ""
if ($Engine) {
    $versionFile = Join-Path $Engine "Engine\Build\Build.version"
    if (-not (Test-Path $versionFile)) { Missing "An Unreal Engine at $Engine. That folder has no Engine\Build\Build.version in it." }
    else {
        $v = Get-Content $versionFile -Raw | ConvertFrom-Json
        $version = "$($v.MajorVersion).$($v.MinorVersion)"
        Say "Unreal $version.$($v.PatchVersion) at $Engine"
        if ([version]$version -lt [version]"5.5") { Missing "Unreal Engine 5.5 or newer. $Engine is $version." }
        elseif ([version]$version -gt [version]"5.6") { Note "Unreal $version is newer than the versions the scripts were checked against (5.5 and 5.6)." }
    }
}

# Unreal's full lighting is too much for a graphics chip built into the processor.
$cards = (Get-CimInstance Win32_VideoController | ForEach-Object Name) -join ', '
$sizes = @(Get-ItemProperty "HKLM:\SYSTEM\CurrentControlSet\Control\Class\{4d36e968-e325-11ce-bfc1-08002be10318}\0*" -ErrorAction SilentlyContinue | ForEach-Object { $_.'HardwareInformation.qwMemorySize' } | Where-Object { $_ -is [long] -or $_ -is [uint64] })
$video = [math]::Round([double]($sizes | Measure-Object -Maximum).Maximum / 1GB, 1)
$simple = $Low -or (-not $Full -and $video -gt 0 -and $video -lt 6)
Say "Graphics: $cards$(if ($video -gt 0) { ", $video GB of its own" }). Lighting: $(if ($simple) { 'simple (-Full for all of it)' } else { 'full (-Low for less)' })"

# Compiling takes about 2 GB for each file that is worked on at the same time.
$os = Get-CimInstance Win32_OperatingSystem
$memory = [math]::Round($os.TotalVisibleMemorySize / 1MB, 1); $unused = [math]::Round($os.FreePhysicalMemory / 1MB, 1)
if ($Jobs -le 0 -and $memory -gt 0 -and $memory -lt 24) { $Jobs = [math]::Min([Environment]::ProcessorCount, [math]::Max(2, [math]::Floor($memory / 2))) }
if ($memory -gt 0) { Say "Memory: $memory GB, $unused GB of it unused.$(if ($Jobs -gt 0) { " Compiling $Jobs files at once." })" }
if ($memory -gt 0 -and $unused -lt 6) { Say "Little memory is unused. Close the browser and other large programs before the first build." "Yellow" }

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = if (Test-Path $vswhere) { @(& $vswhere -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath) }
if (-not $vs) { Missing "The C++ build tools. Visual Studio Installer > Visual Studio 2022 > tick 'Game development with C++'." }
# Installed parts next to what this engine asks for. Information only: Unreal's own build tool decides.
function Names($path) { (Get-ChildItem $path -Directory -ErrorAction SilentlyContinue | ForEach-Object Name) -join ', ' }
foreach ($dir in $vs) {
    # The folder can carry an older number than the compiler in it, and Unreal judges the compiler.
    $compilers = Get-ChildItem (Join-Path $dir 'VC\Tools\MSVC\*\bin\Hostx64\x64\cl.exe') -ErrorAction SilentlyContinue | ForEach-Object { $_.VersionInfo.FileVersion }
    Say "C++ tools: $dir [$(Names (Join-Path $dir 'VC\Tools\MSVC'))], compiler $($compilers -join ', ')"
}
$kits = "${env:ProgramFiles(x86)}\Windows Kits"
Say "Windows SDK: [$(Names "$kits\10\Include")]  .NET Framework SDK: [$(Names "$kits\NETFXSDK")]"
if ($Engine) {
    $needs = Join-Path $Engine "Engine\Config\Windows\Windows_SDK.json"
    if (Test-Path $needs) { Say "What this engine asks for stands in $needs" }
}

# Git LFS leaves a few lines of text where a model or picture has not been fetched yet.
$list = Join-Path $root "Art\unreal\manifest.json"
if (-not (Test-Path $list)) { Missing "Art\unreal\manifest.json, the list of the models. The copy of the project is not complete: git pull" }
else {
    $names = @((Get-Content $list -Raw | ConvertFrom-Json).meshes.PSObject.Properties | ForEach-Object Name)
    $gone = @($names | Where-Object { -not (Test-Path (Join-Path $root "Art\unreal\$_.fbx")) })
    if ($gone) { Missing "$($gone.Count) models in Art\unreal, the first is $($gone[0]).fbx. The copy of the project is not complete: git pull" }
}
$stubs = @('Art\proof', 'Art\unreal', 'Art\textures', 'AudioSource' | ForEach-Object { Join-Path $root $_ } | Where-Object { Test-Path $_ } |
    ForEach-Object { Get-ChildItem $_ -Recurse -File } |
    Where-Object { $_.Length -lt 1000 -and $_.Extension -in '.fbx', '.png', '.wav' -and "$(Get-Content $_.FullName -TotalCount 1)" -like 'version https://git-lfs*' })
if ($stubs) {
    $lfs = if (Get-Command git-lfs -ErrorAction SilentlyContinue) { "" } else { "Git LFS itself was not found: install Git for Windows with Git LFS first. " }
    Missing "$($stubs.Count) models and pictures, only placeholders are here. ${lfs}Then run in the project folder:  git lfs install   and   git lfs pull"
}
if (Get-Process UnrealEditor, UnrealEditor-Cmd -ErrorAction SilentlyContinue) { Missing "A closed Unreal Editor. It is running now and would block the compiler. Save your work, close it and start this again." }
$free = (Get-Item $root).PSDrive.Free
if ($free -and $free -lt 15GB) { Note "Only $([math]::Round($free / 1GB)) GB are free on this disk. The import may stop for lack of room." }
if ($root.Length -gt 100) { Note "The project lies in a long path ($($root.Length) characters). If files cannot be written, move it to a short one such as C:\NickelRain." }
if ($root -match 'OneDrive') { Note "The project lies in OneDrive, which can lock files while they are made. A folder such as C:\NickelRain is safer." }

if ($script:missing) {
    Say "Missing:" "Red"
    foreach ($m in $script:missing) { Say "  - $m" "Red" }
    Fail "$($script:missing.Count) thing(s) are missing. Nothing was changed. Put them right and start this again."
}
Say "Everything needed is here." "Green"
if ($Check) { exit 0 }

# ---------------------------------------------------------------- 2. compile
Say "2 of 6  Compiling the code" "Cyan"
$buildLog = Join-Path $saved "build.log"
$limit = @(if ($Jobs -gt 0) { "-MaxParallelActions=$Jobs" })
& (Join-Path $Engine "Engine\Build\BatchFiles\Build.bat") NickelRainEditor Win64 Development "-Project=$project" -WaitMutex @limit | Tee-Object -FilePath $buildLog | Write-Host
if ($LASTEXITCODE -ne 0) {
    $code = $LASTEXITCODE
    $out = @(Get-Content $buildLog)
    $first = @($out | Where-Object { $_ -match '(error [A-Z]+\d+|: error)' } | Select-Object -First 5)
    foreach ($line in $first) { Say "  $line" "Red" }
    $all = $out -join "`n"
    if ($all -match 'Live Coding') { Fail "Unreal is still open and holds the code. Close it and start this again." }
    if ($all -match 'C1060|C1076|C3859|out of heap space|paging file is too small') { Fail "The computer ran out of memory while compiling. Close other programs and start this again with fewer files at once:  -Jobs $([math]::Max(1, [math]::Floor($Jobs / 2)))" }
    if ($all -match 'NetFxSDK|\.NET Framework SDK') { Fail "The .NET Framework SDK is missing. Visual Studio Installer > Modify > Individual components > .NET Framework 4.8 SDK." }
    if ($first) { Fail "The code of the game did not compile. That is our fault, not yours. The first errors are above, all of them in Saved\build.log." }
    if ($all -match 'toolchain|Visual Studio|Windows SDK') { Fail "Unreal does not accept the installed C++ tools or Windows SDK. Visual Studio Installer > Modify > 'Game development with C++'. What it asks for stands in Saved\build.log." }
    Fail "The compiler stopped with code $code. The whole text is in Saved\build.log."
}
Say "Compiled." "Green"

# ---------------------------------------------------------------- 3 and 4. import and build
# A script is named without its folder, because Unreal splits script paths at spaces. It is found in Content\Python.
$editor = Join-Path $Engine "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
function RunScript($script, $result) {
    $file = Join-Path $saved $result
    if (Test-Path $file) { Remove-Item $file }
    $trouble = New-Object System.Collections.ArrayList
    & $editor $project "-ExecutePythonScript=$script" -unattended -nosplash -stdout | ForEach-Object {
        if ($_ -match 'NR (PASS|FAIL)') { Write-Host "  $($Matches[0])$(($_ -split $Matches[0], 2)[1])" }
        elseif ($_ -match 'LogPython: Error|Fatal error|Assertion failed|Failed to load module') { [void]$trouble.Add($_) }
    }
    if (-not (Test-Path $file)) {
        foreach ($line in @($trouble | Select-Object -First 5)) { Say "  $line" "Red" }
        Fail "Unreal ended before $script was through. The end of Saved\Logs\NickelRain.log says why."
    }
    , @((Get-Content $file -Raw | ConvertFrom-Json).checks.PSObject.Properties)
}

Say "3 of 6  Import proof and gray room. The first start of Unreal takes long and shows little." "Cyan"
$checks = RunScript "nr_setup.py" "pipeline_proof.json"
$bad = @($checks | Where-Object { -not $_.Value.ok })
foreach ($b in $bad) { Say "  Pipeline check failed: $($b.Name) $($b.Value.detail)" "Yellow" }
# Two scale settings are compared, so one may miss a root scale of 1. Every other check has to pass.
$goodRigs = @($checks | Where-Object { $_.Name -like 'rig_*_root_scale_1' -and $_.Value.ok })
$blocking = @($bad | Where-Object { $_.Name -notlike 'rig_*_root_scale_1' })
if ($blocking) { Note "The import proof failed in: $(($blocking | ForEach-Object Name) -join ', '). The street is tried all the same." }
if ($goodRigs) { Say "  Root bone scale is 1 with: $(($goodRigs | ForEach-Object Name) -join ', ')" }
else { Note "Neither rig setting gives a root bone scale of 1. The street does not need it, people will." }
if (-not (Test-Path (Join-Path $root "Content\NickelRain\Maps\L_GrayRoom.umap"))) { Note "The gray room was not saved." }

Say "4 of 6  Importing the models and building the street" "Cyan"
$checks = RunScript "nr_street.py" "street.json"
$words = @{
    textures = "Pictures for the surfaces are missing, so walls or road look plain"
    materials = "Some materials were not made"
    models = "Some models were not imported"
    models_with_glass = "Some cars were not imported"
    model_materials = "Some models have the wrong materials"
    model_bounds = "Some models have the wrong size or are mirrored, so nothing would fit the rules"
    street_models = "Some houses or things could not be placed"
    street_blocks = "The plain blocks of the outer streets are missing"
    street_lights = "Some lamps give no light"
    street_air = "Sky, fog or brightness was not set"
    street_rain = "There is no rain"
    street_game = "The street does not know the game code, so nobody can walk in it"
    street_saved = "The street was not saved"
    street_script_finished = "The script stopped on the way"
}
$stop = 'models', 'models_with_glass', 'model_bounds', 'street_models', 'street_game', 'street_saved', 'street_script_finished'
$wrong = @($checks | Where-Object { -not $_.Value.ok })
foreach ($b in $wrong) {
    $say = if ($words[$b.Name]) { $words[$b.Name] } else { $b.Name }
    if ($b.Name -in $stop) { Say "  ${say}: $($b.Value.detail)" "Red" } else { Note "${say}: $($b.Value.detail)" }
}
if (@($wrong | Where-Object { $_.Name -in $stop })) { Fail "The street could not be built. The reasons are above, the whole text is in Saved\Logs\NickelRain.log." }
if (-not (Test-Path (Join-Path $root "Content\NickelRain\Maps\L_TrialStreet.umap"))) { Fail "Unreal said the street was saved, but Content\NickelRain\Maps\L_TrialStreet.umap is not there." }
Say "The street is built." "Green"

# ---------------------------------------------------------------- 5. tests
Say "5 of 6  Running the tests" "Cyan"
$tests = Join-Path $saved "TestReport"
if (Test-Path $tests) { Remove-Item $tests -Recurse }
& $editor $project "-ExecCmds=Automation RunTests NickelRain; Quit" "-ReportExportPath=$tests" -unattended -nosplash -nullrhi | Out-Null
$index = Join-Path $tests "index.json"
if (-not (Test-Path $index)) { Note "The tests did not run. See Saved\Logs\NickelRain.log" }
else {
    $r = Get-Content $index -Raw | ConvertFrom-Json
    $passed = $r.succeeded + $r.succeededWithWarnings
    Say "Tests: $passed passed, $($r.failed) failed"
    foreach ($t in @($r.tests | Where-Object { $_.state -eq 'Fail' })) { Say "  failed: $($t.fullTestPath)" "Yellow" }
    if ($r.failed -gt 0) { Note "$($r.failed) test(s) failed. Details are in Saved\TestReport\index.json" }
    elseif ($passed -eq 0) { Note "No test was found, so nothing was proven." }
    if (Test-Path "$saved\nr_metrics.json") { Say "Player metrics: $(Get-Content "$saved\nr_metrics.json" -Raw)" }
}

# ---------------------------------------------------------------- 6. open
Say "6 of 6  The street" "Cyan"
if (-not $NoOpen) {
    $window = Join-Path $Engine "Engine\Binaries\Win64\UnrealEditor.exe"
    # Simple lighting: Lumen off, reflections only of what is on the screen, plainer shadows and effects.
    $look = if ($simple) { ' -ExecCmds="sg.GlobalIlluminationQuality 1, sg.ReflectionQuality 1, sg.ShadowQuality 1, sg.PostProcessQuality 1, sg.EffectsQuality 1"' } else { "" }
    $size = if ($simple) { "-ResX=1280 -ResY=720" } else { "-ResX=1920 -ResY=1080" }
    if ($Play) { Start-Process $window "`"$project`" $map -game -windowed $size$look"; Say "The street starts in its own window. Alt+F4 closes it." }
    else { Start-Process $window "`"$project`" $map$look"; Say "Unreal opens with the street. Press Play (Alt+P). Escape or Shift+F1 gives the mouse back." }
    Say "Surfaces may look gray or the picture may stutter until the shaders are made. Judge it after that."
}
if ($script:notes) {
    Say "THE STREET IS BUILT, BUT:" "Yellow"
    foreach ($n in $script:notes) { Say "  - $n" "Yellow" }
    if ($blocking -or -not $goodRigs -or -not $r -or $r.failed -gt 0 -or $passed -eq 0) { exit 1 }
}
Say "READY" "Green"
exit 0
