#!/usr/bin/env pwsh
# PowerShell equivalent of qbasic_tests.sh
# Arg 1: qbc location

param(
    [Parameter(Mandatory=$true)]
    [string]$QB64
)

. (Join-Path $PSScriptRoot "colors.ps1")

$PREFIX = "QBasic"
$ROOT_DIR = Split-Path $PSScriptRoot -Parent
$RESULTS_DIR = Join-Path $ROOT_DIR "tests/results/$PREFIX"
$EXES_DIR = Join-Path $ROOT_DIR "tests/exes/$PREFIX"

New-Item -ItemType Directory -Path $RESULTS_DIR -Force | Out-Null
New-Item -ItemType Directory -Path $EXES_DIR -Force | Out-Null

if ([System.IO.Path]::IsPathRooted($QB64)) {
    $QB64_PATH = $QB64
} else {
    $QB64_PATH = Join-Path $ROOT_DIR $QB64
}

if (-not (Test-Path $QB64_PATH)) {
    Write-Error "QBC compiler not found at: $QB64_PATH"
    exit 1
}

$EXE_SUFFIX = if ($IsWindows) { ".exe" } else { "" }

function cp_if_exists {
    param([string]$Source, [string]$Dest)
    if (Test-Path $Source) {
        Copy-Item $Source $Dest -Force
    }
}

function show_failure {
    param([string]$test)
    $resultFile = Join-Path $RESULTS_DIR "$test-compile_result.txt"
    if (Test-Path $resultFile) {
        Get-Content $resultFile
    }

    $logFile = Join-Path $RESULTS_DIR "$test-compilelog.txt"
    if (Test-Path $logFile) {
        Get-Content $logFile
    } else {
        Write-Host "(no compilelog produced by compiler)"
    }
}

$script:TEST_COUNT = 0
$script:TOTAL_RESULT = 0

$sources = @()
$sources += Get-ChildItem (Join-Path $ROOT_DIR "tests/qbasic_testcases/n54") -Filter *.bas -Recurse -ErrorAction SilentlyContinue
$sources += Get-ChildItem (Join-Path $ROOT_DIR "tests/qbasic_testcases/open_gl") -Filter *.bas -ErrorAction SilentlyContinue
$sources += Get-ChildItem (Join-Path $ROOT_DIR "tests/qbasic_testcases/pete") -Filter *.bas -Recurse -ErrorAction SilentlyContinue
$sources += Get-ChildItem (Join-Path $ROOT_DIR "tests/qbasic_testcases/qb45com") -Filter *.bas -Recurse -ErrorAction SilentlyContinue
$sources += Get-ChildItem (Join-Path $ROOT_DIR "tests/qbasic_testcases/thebob") -Filter *.bas -Recurse -ErrorAction SilentlyContinue
$sources += Get-ChildItem (Join-Path $ROOT_DIR "tests/qbasic_testcases/misc") -Filter *.bas -ErrorAction SilentlyContinue

foreach ($sourceFile in $sources) {
    $test = [System.IO.Path]::GetFileNameWithoutExtension($sourceFile.Name)

    $tempDir = Join-Path $ROOT_DIR "internal/temp"
    if (Test-Path $tempDir) {
        Remove-Item (Join-Path $tempDir "*") -Force -ErrorAction SilentlyContinue
    }

    $compileResult = Join-Path $RESULTS_DIR "$test-compile_result.txt"
    $exePath = Join-Path $EXES_DIR "$test-output$EXE_SUFFIX"

    & $QB64_PATH -x -z1 $sourceFile.FullName -o $exePath 2>&1 | Out-File $compileResult
    $ERR = $LASTEXITCODE

    cp_if_exists (Join-Path $ROOT_DIR "internal/temp/compilelog.txt") (Join-Path $RESULTS_DIR "$test-compilelog.txt")

    $script:TEST_COUNT++
    if ($ERR -eq 0) {
        Write-Host "$PREFIX`: $($script:TEST_COUNT)`: $test`: $GREEN PASS (Compile)!$RESET"
    } else {
        Write-Host "$PREFIX`: $($script:TEST_COUNT)`: $test`: $RED FAILURE!$RESET - Compilation Error:"
        show_failure $test
        $script:TOTAL_RESULT++
    }
}

exit $script:TOTAL_RESULT
