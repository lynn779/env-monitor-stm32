$ErrorActionPreference = 'Stop'
Push-Location (Split-Path $PSScriptRoot -Parent)
try {
    $out = Join-Path ([System.IO.Path]::GetTempPath()) 'env-monitor-tests'
    New-Item -ItemType Directory -Force -Path $out | Out-Null
    $flags = @('-std=c99', '-Wall', '-Wextra', '-Werror', '-ITests/fakes', '-ICore/Inc')
    $unit = Join-Path $out 'unit.exe'
    $integration = Join-Path $out 'integration.exe'
    gcc @flags Core/Src/env_logic.c Tests/test_env.c -o $unit
    if ($LASTEXITCODE) { throw 'Unit build failed' }
    & $unit
    if ($LASTEXITCODE) { throw 'Unit tests failed' }
    gcc @flags Core/Src/env_logic.c Core/Src/env_state.c Core/Src/env_bus.c Core/Src/env_sensors.c Core/Src/env_report.c Core/Src/oled.c Core/Src/fan.c Core/Src/encoder.c Tests/test_integration.c -o $integration
    if ($LASTEXITCODE) { throw 'Integration build failed' }
    & $integration
    if ($LASTEXITCODE) { throw 'Integration tests failed' }
} finally {
    Pop-Location
}
