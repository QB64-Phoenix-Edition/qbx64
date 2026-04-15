#!/usr/bin/env pwsh
# PowerShell test runner - cross-platform equivalent of run_tests.sh

param(
    [string]$Category = "",
    [string]$TestName = ""
)

$SCRIPT_DIR = Split-Path $PSCommandPath -Parent
$ROOT_DIR = Split-Path $SCRIPT_DIR -Parent
$QB64_PATH = Join-Path $ROOT_DIR "qbc"

if (-not (Test-Path $QB64_PATH)) {
    # Try with .exe on Windows
    $QB64_PATH = Join-Path $ROOT_DIR "qbc.exe"
    if (-not (Test-Path $QB64_PATH)) {
        Write-Error "QBC compiler not found at expected location"
        exit 1
    }
}

Write-Host "Running tests with QBC: $QB64_PATH"
Write-Host ""

# Run compile tests
Write-Host "=== Running Compilation Tests ==="
if ($Category -and $TestName) {
    & (Join-Path $SCRIPT_DIR "assert.ps1") (Join-Path $SCRIPT_DIR "compile_tests.ps1") $QB64_PATH $Category $TestName
} elseif ($Category) {
    & (Join-Path $SCRIPT_DIR "assert.ps1") (Join-Path $SCRIPT_DIR "compile_tests.ps1") $QB64_PATH $Category
} else {
    & (Join-Path $SCRIPT_DIR "assert.ps1") (Join-Path $SCRIPT_DIR "compile_tests.ps1") $QB64_PATH
}

$COMPILE_RESULT = $LASTEXITCODE
Write-Host ""

Write-Host "=== Running QBasic Tests ==="
& (Join-Path $SCRIPT_DIR "qbasic_tests.ps1") $QB64_PATH
$QBASIC_RESULT = $LASTEXITCODE

Write-Host ""
Write-Host "=== Running Formatter Tests ==="
& (Join-Path $SCRIPT_DIR "formatter_tests.ps1") $QB64_PATH
$FORMATTER_RESULT = $LASTEXITCODE

if ($COMPILE_RESULT -ne 0) { exit $COMPILE_RESULT }
if ($QBASIC_RESULT -ne 0) { exit $QBASIC_RESULT }
exit $FORMATTER_RESULT
