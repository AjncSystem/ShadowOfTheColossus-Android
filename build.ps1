# Builds the APK and, with -Install, installs and starts it on the connected device.
#   .\build.ps1                 debug APK
#   .\build.ps1 -Install        build + adb install + launch + follow logcat (tag SotC)
#   .\build.ps1 -Release        release APK (signed with keystore.properties, see below)
#   .\build.ps1 -Tests          run the host tests (loader, patch tables) and stop
#   .\build.ps1 -PreflightOnly  check the toolchain and stop, without building
#   .\build.ps1 -SkipChecks     skip the preflight checks (only when you know the machine is fine)
param(
    [switch]$Install,
    [switch]$Release,
    [switch]$Tests,
    [switch]$PreflightOnly,
    [switch]$SkipChecks
)
# Native tools (gradle, git, adb) write progress to stderr; failures are caught by exit code.
$ErrorActionPreference = 'Continue'
$root = $PSScriptRoot

# Toolchain shared with the Hokkaido Fork setup on this PC; override with env vars if moved.
if (-not $env:ANDROID_HOME) { $env:ANDROID_HOME = 'E:\Hokkaido Fork\android-sdk' }
if (-not $env:GRADLE_USER_HOME) { $env:GRADLE_USER_HOME = 'E:\Hokkaido Fork\gradle-home' }
if (-not $env:JAVA_HOME) { $env:JAVA_HOME = 'C:\Program Files\Microsoft\jdk-21.0.11.10-hotspot' }
$adb = Join-Path $env:ANDROID_HOME 'platform-tools\adb.exe'

# The FEX build runs gzip (man page); Git for Windows ships one.
$gitUsr = 'C:\Program Files\Git\usr\bin'
if ((Test-Path $gitUsr) -and -not ($env:PATH -split ';' -contains $gitUsr)) { $env:PATH = "$env:PATH;$gitUsr" }
# The GPU library's host shaders are compiled by glslangValidator (MSYS2 CLANG64, needs its DLLs).
$glslangDir = $null
foreach ($msys in @($env:SOTC_GLSLANG_DIR, 'I:\msys64\clang64\bin', 'C:\msys64\clang64\bin')) {
    if ($msys -and (Test-Path "$msys\glslangValidator.exe")) {
        $glslangDir = $msys
        if (-not ($env:PATH -split ';' -contains $msys)) { $env:PATH = "$env:PATH;$msys" }
        break
    }
}

$script:problems = @()
function Ok  ($msg) { Write-Host "  [ok]   $msg" -ForegroundColor Green }
function Bad ($msg) { Write-Host "  [FAIL] $msg" -ForegroundColor Red; $script:problems += $msg }
function Info($msg) { Write-Host "  [..]   $msg" -ForegroundColor DarkGray }

function Invoke-Tool($exe, $toolArgs) {
    try { & $exe @toolArgs 2>&1 | Out-String } catch { '' }
}

# ---------------------------------------------------------------------------
# Preflight: everything the build needs, checked before Gradle starts.
# ---------------------------------------------------------------------------
function Test-Preflight {
    Write-Host "`nPreflight:" -ForegroundColor Cyan

    if (-not (Test-Path $env:ANDROID_HOME)) {
        Bad "ANDROID_HOME does not exist: $env:ANDROID_HOME (set the variable or fix the default in build.ps1)"
    } else {
        $ndk = Join-Path $env:ANDROID_HOME 'ndk\28.2.13676358'
        if (Test-Path $ndk) { Ok "Android SDK and NDK 28.2.13676358" }
        else { Bad "NDK 28.2.13676358 not found under $env:ANDROID_HOME (install it with the SDK manager)" }
    }

    if (-not (Test-Path $env:JAVA_HOME)) {
        Bad "JAVA_HOME does not exist: $env:JAVA_HOME (JDK 17 or newer)"
    } else {
        $javaVersion = (Invoke-Tool (Join-Path $env:JAVA_HOME 'bin\java.exe') @('-version')) | Out-String
        if ($javaVersion -match 'version "(\d+)') {
            if ([int]$Matches[1] -ge 17) { Ok "JDK $($Matches[1]) at $env:JAVA_HOME" }
            else { Bad "JDK $($Matches[1]) is too old (17 or newer is needed)" }
        } else {
            Bad "could not read the Java version from $env:JAVA_HOME"
        }
    }

    if (Get-Command git -ErrorAction SilentlyContinue) { Ok 'git' } else { Bad 'git is not on PATH' }
    if (Get-Command python3 -ErrorAction SilentlyContinue) { Ok 'python3 (FEX code generators)' }
    else { Bad 'python3 is not on PATH (the FEX build runs its code generators)' }
    if (Get-Command gzip -ErrorAction SilentlyContinue) { Ok 'gzip (FEX man page)' }
    else { Bad 'gzip is not on PATH (Git for Windows ships it in usr\bin)' }

    if ($glslangDir) { Ok "glslangValidator in $glslangDir (host shaders)" }
    else { Bad 'glslangValidator not found: install MSYS2 CLANG64 or set SOTC_GLSLANG_DIR' }

    # Submodules the build reads from. An empty directory means "not initialized".
    $submodules = @('SDL', 'libadrenotools', 'FEX', 'third_party\LibAtrac9', 'ext-boost', 'zydis',
        'Vulkan-Headers', 'VulkanMemoryAllocator', 'robin-map')
    $missing = @()
    foreach ($sub in $submodules) {
        $path = Join-Path $root "externals\$sub"
        if (-not (Test-Path $path) -or -not (Get-ChildItem $path -Force | Select-Object -First 1)) {
            $missing += $sub
        }
    }
    if ($missing) {
        Bad "submodules not initialized: $($missing -join ', ') (git submodule update --init)"
    } else { Ok 'submodules' }

    # The FEX build also needs its own nested submodules (the rest are test binaries).
    $fexNested = @('External\unordered_dense', 'External\rpmalloc', 'External\xxhash', 'External\fmt',
        'External\range-v3', 'Source\Common\cpp-optparse')
    $missingFex = @()
    foreach ($sub in $fexNested) {
        $path = Join-Path $root "externals\FEX\$sub"
        if (-not (Test-Path $path) -or -not (Get-ChildItem $path -Force | Select-Object -First 1)) {
            $missingFex += $sub
        }
    }
    if ($missingFex) {
        Bad "FEX submodules not initialized: $($missingFex -join ', ')" -ForegroundColor Red
        Write-Host "         git -C externals/FEX submodule update --init --depth 1 $($missingFex -join ' ')" -ForegroundColor DarkGray
    } else { Ok 'FEX nested submodules' }

    # The local patches only apply to the pinned FEX revision.
    $fex = Join-Path $root 'externals\FEX'
    if (Test-Path $fex) {
        $expected = (git -C $root ls-tree HEAD externals/FEX | ForEach-Object { ($_ -split '\s+')[2] })
        $actual = (git -C $fex rev-parse HEAD)
        if ($expected -and $actual -and $expected -ne $actual) {
            Info "FEX is at $actual, the repo pins $expected (the patches below may not apply)"
        }
    }

    if ($Release) {
        $props = Join-Path $root 'keystore.properties'
        $envSigned = $env:SOTC_KEYSTORE_FILE -and $env:SOTC_KEYSTORE_PASSWORD -and
                     $env:SOTC_KEY_ALIAS -and $env:SOTC_KEY_PASSWORD
        if ((Test-Path $props) -or $envSigned) {
            Ok 'release keystore configured'
        } else {
            Bad 'no release keystore: the APK would be signed with the public debug key.' -ForegroundColor Red
            Write-Host "         Copy keystore.properties.example to keystore.properties and fill it in." -ForegroundColor DarkGray
        }
    }

    if ($Install -and -not (Test-Path $adb)) {
        Bad "adb not found: $adb (the APK is built, but it cannot be installed)"
    }
}

if ($PreflightOnly -or -not $SkipChecks) {
    Test-Preflight
    if ($script:problems.Count -gt 0) {
        Write-Host "`n$($script:problems.Count) problem(s) found." -ForegroundColor Red
        exit 1
    }
}
if ($PreflightOnly) {
    Write-Host "`nPreflight passed." -ForegroundColor Green
    exit 0
}

# ---------------------------------------------------------------------------
# The host tests: the loader and the patch tables, which no compiler checks.
# ---------------------------------------------------------------------------
if ($Tests) {
    & (Join-Path $root 'tools\run_tests.ps1')
    exit $LASTEXITCODE
}

# ---------------------------------------------------------------------------
# Local patches on the pinned FEX checkout (never sent upstream, see docs/PLANO.md).
# ---------------------------------------------------------------------------
$fex = Join-Path $root 'externals\FEX'
foreach ($patch in Get-ChildItem (Join-Path $root 'patches\fex\*.patch') | Sort-Object Name) {
    git -C $fex apply --reverse --check $patch.FullName 2>$null
    if ($LASTEXITCODE -eq 0) {
        Write-Host "already applied: $($patch.Name)"
        continue
    }
    git -C $fex apply --check $patch.FullName 2>$null
    if ($LASTEXITCODE -ne 0) {
        Write-Host "ERROR: cannot apply $($patch.Name) (the FEX revision does not match?)" -ForegroundColor Red
        exit 1
    }
    git -C $fex apply $patch.FullName
    if ($LASTEXITCODE -ne 0) { Write-Host "ERROR: cannot apply $($patch.Name)"; exit 1 }
    Write-Host "applied $($patch.Name)"
}

$task = if ($Release) { 'assembleRelease' } else { 'assembleDebug' }
& "$root\gradlew.bat" -p $root $task
if ($LASTEXITCODE -ne 0) { Write-Host "ERROR: gradle $task failed"; exit 1 }

$variant = if ($Release) { 'release' } else { 'debug' }
$apk = Get-ChildItem "$root\app\build\outputs\apk\$variant\*.apk" | Select-Object -First 1
Write-Host "APK: $($apk.FullName) ($([math]::Round($apk.Length / 1MB, 1)) MB)"

if ($Install) {
    & $adb install -r $apk.FullName
    if ($LASTEXITCODE -ne 0) { throw 'adb install failed' }
    & $adb logcat -c
    & $adb shell am start -n io.github.ajncsystem.sotc/.LauncherActivity
    & $adb logcat -s SotC:V SDL:V SDL/APP:V AndroidRuntime:E DEBUG:V
}
