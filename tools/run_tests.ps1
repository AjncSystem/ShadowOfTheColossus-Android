# Builds and runs the host test suite (tests/): the boot image reader, the mode patch tables and
# the import table. It needs a C++20 compiler, which on this machine only exists in WSL.
#   .\tools\run_tests.ps1
param(
    [switch]$Direct   # compile with g++ alone, without cmake
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot

function Find-Tool($names) {
    foreach ($name in $names) {
        $found = Get-Command $name -ErrorAction SilentlyContinue
        if ($found) { return $found.Source }
    }
    return $null
}

# The sources the suite is made of.
$sources = @(
    'tests/main.cpp',
    'tests/test_boot_image.cpp',
    'tests/test_sotc_modes.cpp',
    'tests/test_import_tables.cpp',
    'app/src/main/cpp/loader/boot_image.cpp'
)

if ($Direct) {
    $compiler = Find-Tool @('g++', 'clang++')
    if (-not $compiler) { Write-Host 'no g++ or clang++ on PATH' -ForegroundColor Red; exit 1 }
    $binary = Join-Path $env:TEMP 'sotc_tests'
    & $compiler -std=c++20 -Wall -Wextra `
        -I"$root/app/src/main/cpp" -I"$root/app/src/main/cpp/loader" -I"$root/tests" `
        ($sources | ForEach-Object { Join-Path $root $_ }) -o $binary
    if ($LASTEXITCODE -ne 0) { Write-Host 'ERROR: the tests did not compile' -ForegroundColor Red; exit 1 }
    & $binary
    exit $LASTEXITCODE
}

$cmake = Find-Tool @('cmake')
$ctest = Find-Tool @('ctest')

if ($cmake -and $ctest) {
    $build = Join-Path $root 'build/tests'
    & $cmake -S (Join-Path $root 'tests') -B $build -DCMAKE_BUILD_TYPE=Release
    if ($LASTEXITCODE -ne 0) { Write-Host 'ERROR: cmake failed' -ForegroundColor Red; exit 1 }
    & $cmake --build $build
    if ($LASTEXITCODE -ne 0) { Write-Host 'ERROR: the tests did not compile' -ForegroundColor Red; exit 1 }
    & $ctest --test-dir $build --output-on-failure
    exit $LASTEXITCODE
}

# No cmake on Windows: the compiler lives in WSL.
$wsl = Find-Tool @('wsl.exe', 'wsl')
if (-not $wsl) {
    Write-Host 'ERROR: no cmake and no WSL: install CMake, or run the suite inside WSL.' -ForegroundColor Red
    exit 1
}

# E: is /mnt/e on this machine; the drive letter can be anything else (WSL mounts it lowercase).
$drive = (Split-Path -Qualifier $root).TrimEnd(':').ToLower()
$wslRoot = "/mnt/$drive" + $root.Substring(2).Replace('\', '/')
Write-Host "running the tests in WSL ($wslRoot)" -ForegroundColor DarkGray

& $wsl -e bash -c "cd '$wslRoot' && cmake -S tests -B build/tests -DCMAKE_BUILD_TYPE=Release && cmake --build build/tests && ctest --test-dir build/tests --output-on-failure"
exit $LASTEXITCODE
