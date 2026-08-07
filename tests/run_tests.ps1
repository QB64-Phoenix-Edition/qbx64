#!/usr/bin/env pwsh
# Cross-platform test runner - equivalent of run_tests.sh

param(
    [string]$Category = '',
    [string]$TestName = ''
)

$SCRIPT_DIR = Split-Path $PSCommandPath -Parent
$ROOT_DIR = Split-Path $SCRIPT_DIR -Parent

$QB64_PATH = Join-Path $ROOT_DIR 'qbc'
if (-not (Test-Path $QB64_PATH)) {
    $QB64_PATH = Join-Path $ROOT_DIR 'qbc.exe'
    if (-not (Test-Path $QB64_PATH)) {
        Write-Error 'QBC compiler not found at expected location'
        exit 1
    }
}

Write-Host "Running tests with QBC: $QB64_PATH"
Write-Host ''

$compileArgs = @($QB64_PATH)
if ($Category) { $compileArgs += $Category }
if ($TestName) { $compileArgs += $TestName }

Write-Host '=== Running Compilation Tests ==='
& (Join-Path $SCRIPT_DIR 'assert.ps1') (Join-Path $SCRIPT_DIR 'compile_tests.ps1') @compileArgs
$compileResult = $LASTEXITCODE
Write-Host ''

Write-Host '=== Running QBasic Tests ==='
& (Join-Path $SCRIPT_DIR 'assert.ps1') (Join-Path $SCRIPT_DIR 'qbasic_tests.ps1') $QB64_PATH
$qbasicResult = $LASTEXITCODE

Write-Host ''
Write-Host '=== Running Formatter Tests ==='
& (Join-Path $SCRIPT_DIR 'formatter_tests.ps1') $QB64_PATH
$formatterResult = $LASTEXITCODE

$result = 0
if ($compileResult -ne 0) { $result = 1 }
if ($qbasicResult -ne 0) { $result = 1 }
if ($formatterResult -ne 0) { $result = 1 }
exit $result
