# Runs the game on the device with the draw-phase diagnostics and captures the log.
# Usage: & devtest\measure.ps1 -Seconds 180 -Extra "SOTC_FPS=1 SOTC_DRAW_PHASES=1"
param(
    [int]$Seconds = 180,
    [string]$Extra = "SOTC_FPS=1 SOTC_DRAW_SPLIT=1 SOTC_TICKWATCH=1 SOTC_DRAW_PHASES=1",
    [string]$Tag = "run"
)
$ErrorActionPreference = 'Continue'
$adb = 'E:\Hokkaido Fork\android-sdk\platform-tools\adb.exe'
$pkg = 'io.github.ajncsystem.sotc'
$prefs = 'sotc_launcher.xml'
$out = "E:\SotC-Android\devtest\measure_${Tag}_$((Get-Date).ToString('HHmmss')).txt"

Write-Host "=== stopping app ==="
& $adb shell "am force-stop $pkg" | Out-Null

Write-Host "=== reading prefs ==="
$xml = (& $adb shell "run-as $pkg cat shared_prefs/$prefs") -join "`n"
if (-not $xml -or $xml -notmatch '</map>') {
    Write-Host "ABORT: could not read prefs (len $($xml.Length))"; exit 1
}
Write-Host "prefs bytes: $($xml.Length)"

$line = "<string name=`"$($Extra -replace '"','"')`"></string>"
if ($xml -match 'name="extra_env"') {
    $xml = [regex]::Replace($xml, '<string name="extra_env">.*?</string>', $line, 'Singleline')
} else {
    $xml = $xml -replace '</map>', ($line + '</map>')
}
if ($xml -notmatch '</map>') { Write-Host "ABORT: patch failed"; exit 1 }

Write-Host "=== writing prefs back ==="
$xml | & $adb shell "run-as $pkg sh -c 'cat > shared_prefs/$prefs'"
$check = (& $adb shell "run-as $pkg cat shared_prefs/$prefs") -join "`n"
if ($check -notmatch '</map>') { Write-Host "ABORT: prefs write failed"; exit 1 }
Write-Host "extra_env now: $([regex]::Match($check, '<string name="extra_env">([^<]*)').Groups[1].Value)"

Write-Host "=== launching ==="
& $adb shell "am start -n $pkg/.LauncherActivity --ez autostart true"

Write-Host "=== capturing $Seconds s ==="
Start-Sleep -Seconds $Seconds
& $adb logcat -d -v time | Out-File -Encoding utf8 $out
Write-Host "log: $out"

Write-Host "=== summary ==="
Select-String -Path $out -Pattern 'SOTC (FPS |FRAMES |DRAWPHASE|DRAW SPLIT per frame|threads per frame|GPU BUSY|GPU IDLE BY|FASTBIND|CMD|Screen FPS|SCREEN FPS)' |
    Select-Object -Last 60 | ForEach-Object { $_.Line }
