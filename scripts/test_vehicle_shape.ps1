$ErrorActionPreference = 'Stop'
$projectDir = Split-Path $PSScriptRoot -Parent
$compilerPath = 'D:\msys64\ucrt64\bin\g++.exe'
if (-not (Test-Path -LiteralPath $compilerPath)) {
    $compilerPath = (Get-Command g++ -ErrorAction Stop).Source
}
$previousPath = $env:PATH
Push-Location $projectDir
try {
    $env:PATH = (Split-Path $compilerPath -Parent) + ';' + $env:PATH
    New-Item -ItemType Directory -Force -Path '.pio/host_vehicle_shape' | Out-Null
    & $compilerPath -std=gnu++17 -D_GNU_SOURCE -O2 -Itest/shims -Iinclude `
        test/test_host_vehicle_shape/test_host_vehicle_shape.cpp `
        src/VehicleDetector.cpp src/VehicleShape.cpp src/VehicleRF.cpp `
        src/AutoCalibrator.cpp src/hal/hal_native.cpp `
        -o .pio/host_vehicle_shape/test_vehicle_shape.exe
    if ($LASTEXITCODE -ne 0) { throw 'Host compilation failed' }
    & ./.pio/host_vehicle_shape/test_vehicle_shape.exe
    if ($LASTEXITCODE -ne 0) { throw 'Host regression test failed' }
} finally {
    $env:PATH = $previousPath
    Pop-Location
}
