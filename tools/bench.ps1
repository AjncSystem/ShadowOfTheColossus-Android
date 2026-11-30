# Measures the frame rate on the connected device, the same way every time.
#   .\tools\bench.ps1                          the current settings, 45 s of measurement
#   .\tools\bench.ps1 -Env "SOTC_GPU_TIMES=1"   with extra environment variables
#   .\tools\bench.ps1 -RenderRes 1280x720      with another internal resolution
#
# The game is started with the launcher's autostart, the FPS line of the report is read from the
# logcat and the game is closed at the end (the device heats up quickly).
param(
    [int]$Warmup = 25,          # seconds before the measurement (the game has to load)
    [int]$Seconds = 45,         # seconds of measurement
    [string]$Env = '',          # extra environment variables (NOME=valor, separated by spaces)
    [string]$RenderRes = '',    # internal resolution (960x540, 1280x720, ...)
    [string]$Note = '',         # a label for the result
    [switch]$Install            # install the debug APK before measuring
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$package = 'io.github.ajncsystem.sotc'
$activity = "$package/.LauncherActivity"

if (-not $env:ANDROID_HOME) { $env:ANDROID_HOME = 'E:\Hokkaido Fork\android-sdk' }
$adb = Join-Path $env:ANDROID_HOME 'platform-tools\adb.exe'
if (-not (Test-Path $adb)) { Write-Host "ERROR: adb not found: $adb" -ForegroundColor Red; exit 1 }

function Get-Temperature {
    # The hottest CPU zone, in degrees (the zones report millidegrees).
    $zones = & $adb shell 'for z in /sys/class/thermal/thermal_zone*; do cat $z/type; cat $z/temp; done' 2>$null
    $max = 0
    for ($i = 0; $i + 1 -lt $zones.Count; $i += 2) {
        $type = $zones[$i].Trim()
        $value = [int]$zones[$i + 1].Trim()
        if ($type -like 'cpu-*' -and $value -gt $max) { $max = $value }
    }
    return [math]::Round($max / 1000, 1)
}

function Set-Preference($xml, $name, $value) {
    # Replaces the value of a string preference (or adds it).
    $escaped = [regex]::Escape($value)
    $pattern = "(<string name=`"$name`">)(.*?)(</string>)"
    if ($xml -match $pattern) { return [regex]::Replace($xml, $pattern, "`${1}$escaped`${3}") }
    return $xml -replace '</map>', "    <string name=`"$name`">$escaped</string>`n</map>"
}

if ($Install) {
    $apk = Join-Path $root 'app\build\outputs\apk\debug\app-debug.apk'
    if (-not (Test-Path $apk)) { Write-Host "ERROR: $apk not found; build it first" -ForegroundColor Red; exit 1 }
    Write-Host "installing $apk" -ForegroundColor DarkGray
    & $adb install -r $apk
    if ($LASTEXITCODE -ne 0) { Write-Host 'ERROR: adb install failed' -ForegroundColor Red; exit 1 }
}

# The app has to be closed before the preferences are written.
& $adb shell am force-stop $package | Out-Null

$prefsPath = 'shared_prefs/sotc_launcher.xml'
$prefs = & $adb shell run-as $package cat $prefsPath 2>$null
if (-not $prefs) { Write-Host "ERROR: could not read the preferences of the launcher" -ForegroundColor Red; exit 1 }
$prefs = $prefs -join "`n"

if ($Env) { $prefs = Set-Preference $prefs 'extra_env' $Env }
if ($RenderRes) { $prefs = Set-Preference $prefs 'render_res' $RenderRes }

$temp = Join-Path $env:TEMP 'sotc_launcher.xml'
[System.IO.File]::WriteAllText($temp, $prefs)
& $adb push $temp /data/local/tmp/sotc_launcher.xml | Out-Null
& $adb shell run-as $package cp /data/local/tmp/sotc_launcher.xml $prefsPath
if ($LASTEXITCODE -ne 0) { Write-Host 'ERROR: could not write the preferences' -ForegroundColor Red; exit 1 }
& $adb shell rm -f /data/local/tmp/sotc_launcher.xml

$startTemp = Get-Temperature
Write-Host "starting the game (warmup $Warmup s, measure $Seconds s)" -ForegroundColor DarkGray
if ($Note) { Write-Host "note: $Note" -ForegroundColor DarkGray }

& $adb logcat -c
& $adb shell am start -n $activity --ez autostart true | Out-Null

Start-Sleep -Seconds $Warmup
# Only the measurement window goes to the logcat: the device logs a lot and the buffer rotates.
& $adb logcat -c
Start-Sleep -Seconds $Seconds
$log = & $adb logcat -d -v brief SotC-RT:V *:S 2>$null
$samples = @()
foreach ($line in $log) {
    if ($line -match 'SOTC FPS ([0-9.]+) at ([0-9]+)s.*?; ([0-9]+) cmds/frame') {
        $samples += [pscustomobject]@{ fps = [double]$Matches[1]; at = [double]$Matches[2]; cmds = [int]$Matches[3] }
    }
}

$endTemp = Get-Temperature
& $adb shell am force-stop $package | Out-Null

if (-not $samples) {
    Write-Host "no FPS line in the logcat (the game did not get to the scene?)" -ForegroundColor Red
    exit 1
}

# The first samples are the shader compilation and the first frames; the median of the rest is
# the number to compare.
$steady = $samples | Where-Object { $_.at -ge 20 } | ForEach-Object { $_.fps }
if (-not $steady) { $steady = $samples | ForEach-Object { $_.fps } }
$sorted = $steady | Sort-Object
$median = $sorted[[math]::Floor($sorted.Count / 2)]
$avg = [math]::Round(($steady | Measure-Object -Average).Average, 1)
$min = [math]::Round(($steady | Measure-Object -Minimum).Minimum, 1)
$max = [math]::Round(($steady | Measure-Object -Maximum).Maximum, 1)
# The scene the samples came from: the title screen (a few hundred commands per frame) runs at the
# 30 FPS cap and says nothing about the performance of the game.
$cmds = ($samples | Measure-Object -Property cmds -Maximum).Maximum

Write-Host ''
Write-Host "FPS: median $median, average $avg, min $min, max $max ($($steady.Count) samples)" -ForegroundColor Green
Write-Host "scene: up to $cmds commands per frame" -ForegroundColor DarkGray
if ($cmds -lt 1000) {
    Write-Host "WARNING: the title screen (the game caps at 30 FPS there); the numbers above are not a measurement" -ForegroundColor Yellow
}
Write-Host "temperature: $startTemp -> $endTemp C" -ForegroundColor DarkGray
if ($Note) { Write-Host "note: $Note" -ForegroundColor DarkGray }
