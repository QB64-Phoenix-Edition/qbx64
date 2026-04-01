#!/usr/bin/env pwsh
# PowerShell test runner - cross-platform equivalent of run_tests.sh

param(
    [string]$Category = "",
    [string]$TestName = ""
)

$SCRIPT_DIR = Split-Path $PSCommandPath -Parent
$ROOT_DIR = Split-Path $SCRIPT_DIR -Parent
$QB64_PATH = Join-Path $ROOT_DIR "qbx64"

if (-not (Test-Path $QB64_PATH)) {
    # Try with .exe on Windows
    $QB64_PATH = Join-Path $ROOT_DIR "qbx64.exe"
    if (-not (Test-Path $QB64_PATH)) {
        Write-Error "QB64 compiler not found at expected location"
        exit 1
    }
}

Write-Host "Running tests with QB64: $QB64_PATH"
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

if ($COMPILE_RESULT -ne 0) { exit $COMPILE_RESULT }
exit $QBASIC_RESULT
