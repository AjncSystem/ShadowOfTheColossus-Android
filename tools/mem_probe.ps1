# Measures the memory the game process uses on the device, with the frame rate.
#   .\tools\mem_probe.ps1                              the current settings
#   .\tools\mem_probe.ps1 -Env "SOTC_PC_MEMORY=1"      with extra environment variables
#   .\tools\mem_probe.ps1 -Env "SOTC_VRAM_GC_PERCENT=35 SOTC_ARENA_EVICT_MB=512" -Note "economico"
#
# Same start as bench.ps1 (the launcher's autostart, the preferences from the launcher), but
# instead of the frame rate alone it reads the memory of the game process (dumpsys meminfo) every
# few seconds and takes a screenshot of the screen at the end, to see the game running.
param(
    [int]$Warmup = 40,          # seconds before the measurement (the game has to load)
    [int]$Seconds = 45,         # seconds of measurement
    [int]$Every = 10,           # seconds between the memory readings
    [int]$MaxTemp = 60,         # the measurement does not start above this temperature (C)
    [string]$Env = '',          # extra environment variables (NOME=valor, separated by spaces)
    [string]$RenderRes = '',    # internal resolution (960x540, 1280x720, ...)
    [string]$Note = '',         # a label for the result
    [string]$OutDir = ''        # where the raw readings go (the temp folder by default)
)

# The native tools (adb) write to stderr when they are happy too (the file pull), so the errors
# are not turned into terminating ones; the exit codes are checked where they matter.
$ErrorActionPreference = 'Continue'
$root = Split-Path -Parent $PSScriptRoot
$package = 'io.github.ajncsystem.sotc'
$activity = "$package/.LauncherActivity"

if (-not $env:ANDROID_HOME) { $env:ANDROID_HOME = 'E:\Hokkaido Fork\android-sdk' }
$adb = Join-Path $env:ANDROID_HOME 'platform-tools\adb.exe'
if (-not (Test-Path $adb)) { Write-Host "ERROR: adb not found: $adb" -ForegroundColor Red; exit 1 }
if (-not $OutDir) { $OutDir = Join-Path $env:TEMP "sotc_mem_$(Get-Date -Format 'yyyyMMdd_HHmmss')" }
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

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
    return $xml -replace '</map>', "    <string name=`"$name`">$value</string>`n</map>"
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

Write-Host "starting the game (warmup $Warmup s, measure $Seconds s)" -ForegroundColor DarkGray
if ($Note) { Write-Host "note: $Note" -ForegroundColor DarkGray }
if ($Env) { Write-Host "env: $Env" -ForegroundColor DarkGray }
$startTemp = Get-Temperature
# The Odin heats up fast and the measurements of a hot device are not comparable with the cold
# ones: the run does not start above the temperature limit.
if ($startTemp -gt $MaxTemp) {
    Write-Host "the device is at $startTemp C (limit $MaxTemp C): let it cool down before measuring" -ForegroundColor Red
    exit 2
}

& $adb logcat -c
& $adb shell am start -n $activity --ez autostart true | Out-Null

Start-Sleep -Seconds $Warmup
& $adb logcat -c

# The game runs in its own process (:game): pidof does not know it.
$pid_ = ''
for ($i = 0; $i -lt 20 -and -not $pid_; $i++) {
    $line = & $adb shell 'ps -A -o PID,NAME | grep sotc:game' 2>$null | Select-Object -First 1
    if ($line -match '^\s*(\d+)') { $pid_ = $Matches[1] }
    if (-not $pid_) { Start-Sleep -Seconds 1 }
}
if (-not $pid_) { Write-Host 'ERROR: the game process did not start' -ForegroundColor Red; exit 1 }
Write-Host "game process: $pid_" -ForegroundColor DarkGray

# The memory readings, every $Every seconds.
$samples = @()
$elapsed = 0
$died = $false
while ($elapsed -lt $Seconds) {
    $wait = [Math]::Min($Every, $Seconds - $elapsed)
    Start-Sleep -Seconds $wait
    $elapsed += $wait
    $dump = & $adb shell dumpsys meminfo $pid_ 2>$null
    if (-not $dump) {
        Write-Host "the game process $pid_ is gone after $elapsed s (it closed on its own?)" -ForegroundColor Red
        $died = $true
        break
    }
    $dump | Out-File -Encoding utf8 (Join-Path $OutDir "meminfo_$elapsed.txt")
    $text = $dump -join "`n"
    $read = @{}
    foreach ($key in @('TOTAL PSS', 'TOTAL RSS', 'TOTAL SWAP PSS')) {
        if ($text -match [regex]::Escape($key) + ':\s*([\d,]+)') {
            $read[$key] = [double]($Matches[1] -replace ',', '')
        }
    }
    $gfx = 0
    if ($text -match 'GL mtrack:\s*([\d,]+)K') { $gfx = [double]($Matches[1] -replace ',', '') }
    $samples += [pscustomobject]@{
        at = $elapsed
        pss = [math]::Round($read['TOTAL PSS'] / 1024)
        rss = [math]::Round($read['TOTAL RSS'] / 1024)
        swap = [math]::Round($read['TOTAL SWAP PSS'] / 1024)
        gfx = [math]::Round($gfx / 1024)
    }
}

# The frame rate and the report of the last window.
$log = & $adb logcat -d -v brief SotC-RT:V *:S 2>$null
$log | Out-File -Encoding utf8 (Join-Path $OutDir 'logcat.txt')
$fps = @()
foreach ($line in $log) {
    if ($line -match 'SOTC FPS ([0-9.]+) at ([0-9]+)s') {
        $fps += [pscustomobject]@{ fps = [double]$Matches[1]; at = [double]$Matches[2] }
    }
}
$steady = $fps | Where-Object { $_.at -ge 20 } | ForEach-Object { $_.fps }
if (-not $steady) { $steady = $fps | ForEach-Object { $_.fps } }

# A picture of the screen, to see that the game is running and not a black screen.
& $adb shell screencap -p /sdcard/sotc_probe.png 2>&1 | Out-Null
& $adb pull /sdcard/sotc_probe.png (Join-Path $OutDir 'screen.png') 2>&1 | Out-Null
& $adb shell rm -f /sdcard/sotc_probe.png 2>&1 | Out-Null

# The system memory, for the context.
$free = & $adb shell 'cat /proc/meminfo | head -4' 2>$null
$endTemp = Get-Temperature

Write-Host ''
if ($steady) {
    $sorted = $steady | Sort-Object
    $median = $sorted[[math]::Floor($sorted.Count / 2)]
    Write-Host "FPS: median $median, average $([math]::Round(($steady | Measure-Object -Average).Average, 1)), min $([math]::Round(($steady | Measure-Object -Minimum).Minimum, 1)), max $([math]::Round(($steady | Measure-Object -Maximum).Maximum, 1)) ($($steady.Count) samples)" -ForegroundColor Green
} else {
    Write-Host 'no FPS line in the logcat (the game did not get to the scene?)' -ForegroundColor Red
}
Write-Host ''
Write-Host 'memory of the game process (MB):' -ForegroundColor Cyan
Write-Host '  at    PSS    RSS   swap   gfx'
foreach ($s in $samples) {
    Write-Host ("  {0,3}s {1,5} {2,5} {3,5} {4,5}" -f $s.at, $s.pss, $s.rss, $s.swap, $s.gfx)
}
if ($samples) {
    $last = $samples[-1]
    Write-Host ("peak: PSS {0} MB, RSS {1} MB, swap {2} MB, graphics {3} MB" -f
        ($samples | Measure-Object -Property pss -Maximum).Maximum,
        ($samples | Measure-Object -Property rss -Maximum).Maximum,
        ($samples | Measure-Object -Property swap -Maximum).Maximum,
        ($samples | Measure-Object -Property gfx -Maximum).Maximum) -ForegroundColor Green
}
Write-Host ''
Write-Host 'system:' -ForegroundColor DarkGray
$free | ForEach-Object { Write-Host "  $_" -ForegroundColor DarkGray }
Write-Host "temperature: $startTemp -> $endTemp C" -ForegroundColor DarkGray

# The lines of the report that describe the memory of the emulator itself.
foreach ($line in $log) {
    if ($line -match 'SOTC (PC memory|TEX DIRECT|VIS DIRECT|FPS|VRAM|BUFFER|MEM|ALLOC)') {
        Write-Host "  $line" -ForegroundColor DarkGray
    }
}
Write-Host "raw readings: $OutDir" -ForegroundColor DarkGray
if ($Note) { Write-Host "note: $Note" -ForegroundColor DarkGray }
