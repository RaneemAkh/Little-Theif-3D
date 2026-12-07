$ErrorActionPreference = "Stop"

if (-not $env:VCPKG_ROOT) {
    Write-Host "VCPKG_ROOT is not set." -ForegroundColor Red
    Write-Host "Install vcpkg, then set VCPKG_ROOT to its folder, for example:"
    Write-Host '  [Environment]::SetEnvironmentVariable("VCPKG_ROOT", "C:\\dev\\vcpkg", "User")'
    exit 1
}

$toolchain = Join-Path $env:VCPKG_ROOT "scripts\buildsystems\vcpkg.cmake"
if (-not (Test-Path $toolchain)) {
    throw "Could not find vcpkg toolchain at $toolchain"
}

cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$toolchain" -DCMAKE_BUILD_TYPE=Release -DVCPKG_TARGET_TRIPLET=x64-windows
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
cmake --build build --config Release
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "`nBuild finished. Default executable: .\build\Release\LittleThief3D.exe" -ForegroundColor Green
