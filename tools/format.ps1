# Formats this project's own code with clang-format, and checks it with -Check.
#   .\tools\format.ps1           format the own code in place
#   .\tools\format.ps1 -Check    only report the files that are not formatted (what CI runs)
#
# The vendored trees are left alone: app/src/main/cpp/gpu/shadps4 and gpu/third_party are third
# party, and app/src/main/cpp/runtime comes from SotC-PC (see its VENDOR.txt) and is kept in
# sync by hand, so a reformat there would only bury the local changes.
param(
    [switch]$Check,
    [switch]$IncludeVendored
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot

function Find-ClangFormat {
    $candidates = @(
        $env:SOTC_CLANG_FORMAT,
        (Get-Command clang-format -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Source),
        'C:\Program Files\LLVM\bin\clang-format.exe',
        'I:\msys64\clang64\bin\clang-format.exe',
        'C:\msys64\clang64\bin\clang-format.exe'
    )
    foreach ($candidate in $candidates) {
        if ($candidate -and (Test-Path $candidate)) { return $candidate }
    }
    return $null
}

$clangFormat = Find-ClangFormat
if (-not $clangFormat) {
    Write-Host "clang-format not found: install LLVM or MSYS2 CLANG64, or set SOTC_CLANG_FORMAT." -ForegroundColor Red
    exit 1
}

# The own code: the app's C++ (minus the vendored trees) and the host tests.
# The paths use slashes so that the script also runs on Linux (the CI).
$files = @(Get-ChildItem (Join-Path $root 'app/src/main/cpp') -Recurse -Include '*.cpp', '*.h' |
    Where-Object {
        $path = $_.FullName.Replace('\', '/')
        $vendored = $path -match '/gpu/shadps4/' -or $path -match '/gpu/third_party/' -or $path -match '/runtime/'
        if ($IncludeVendored) { $true } else { -not $vendored }
    } | ForEach-Object { $_.FullName })
$files += @(Get-ChildItem (Join-Path $root 'tests') -Recurse -Include '*.cpp', '*.h' | ForEach-Object { $_.FullName })
if ($IncludeVendored) {
    $files += @(Get-ChildItem (Join-Path $root 'app/src/main/cpp/runtime') -Recurse -Include '*.c', '*.h' |
        ForEach-Object { $_.FullName })
}

if (-not $files) {
    Write-Host 'no source files found' -ForegroundColor Red
    exit 1
}

# The path relative to the repository, for the messages.
function Show-Path($path) { return $path.Substring($root.Length + 1) }

$dirty = @()
foreach ($file in $files) {
    $output = & $clangFormat --output-replacements-xml $file 2>$null
    if ($output -match '<replacement ') { $dirty += $file }
}

if ($Check) {
    if ($dirty.Count -gt 0) {
        Write-Host "$($dirty.Count) file(s) are not formatted:" -ForegroundColor Red
        $dirty | ForEach-Object { Write-Host "  $(Show-Path $_)" -ForegroundColor Red }
        Write-Host "Run .\tools\format.ps1 to fix them." -ForegroundColor Yellow
        exit 1
    }
    Write-Host "$($files.Count) file(s) are formatted." -ForegroundColor Green
    exit 0
}

foreach ($file in $dirty) {
    & $clangFormat -i $file
    if ($LASTEXITCODE -ne 0) {
        Write-Host "ERROR: clang-format failed on $(Show-Path $file)" -ForegroundColor Red
        exit 1
    }
    Write-Host "formatted: $(Show-Path $file)" -ForegroundColor DarkGray
}
Write-Host "$($files.Count) file(s) checked, $($dirty.Count) formatted." -ForegroundColor Green
