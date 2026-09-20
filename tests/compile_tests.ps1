#!/usr/bin/env pwsh
# PowerShell equivalent of compile_tests.sh
# Arg 1: qbc location
# Arg 2: Optional category to test
# Arg 3: Optional specific tests (glob pattern)

param(
    [Parameter(Mandatory = $true, Position = 0)]
    [string]$QB64,

    [Parameter(Position = 1)]
    [string]$Category = '',

    [Parameter(Position = 2)]
    [string]$TestsToRun = '*.bas'
)

# Sourcing colors
. (Join-Path (Split-Path $PSCommandPath -Parent) 'colors.ps1')

$PREFIX = 'compilation'

# Resolve ROOT_DIR (parent of tests directory)
$ROOT_DIR = Split-Path (Split-Path $PSCommandPath -Parent) -Parent

# Setup results directory
$RESULTS_DIR = Join-Path $ROOT_DIR "tests/results/$PREFIX"
if (-not (Test-Path $RESULTS_DIR)) {
    New-Item -ItemType Directory -Path $RESULTS_DIR -Force | Out-Null
}

# Resolve QB64_PATH
if ([System.IO.Path]::IsPathRooted($QB64)) {
    $QB64_PATH = $QB64
}
else {
    $QB64_PATH = Join-Path $ROOT_DIR $QB64
}

# Allow Windows users to pass 'qbc' while 'qbc.exe' is the actual file.
if (-not (Test-Path $QB64_PATH) -and $QB64_PATH -notmatch '\.exe$') {
    $QB64_PATH = "$QB64_PATH.exe"
}

if (-not (Test-Path $QB64_PATH)) {
    Write-Error "QBC compiler not found at: $QB64_PATH"
    exit 1
}

# Determine test directory
$TEST_DIR = if ($Category) {
    Join-Path $ROOT_DIR "tests/compile_tests/$Category"
}
else {
    Join-Path $ROOT_DIR 'tests/compile_tests'
}

# Helper functions
function show_failure {
    param([string]$Category, [string]$TestName)
    $RESULT_FILE = Join-Path $RESULTS_DIR "$Category-$TestName-compile_result.txt"
    if (Test-Path $RESULT_FILE) {
        Get-Content $RESULT_FILE
    }
    $LOG_FILE = Join-Path $RESULTS_DIR "$Category-$TestName-compilelog.txt"
    if (Test-Path $LOG_FILE) {
        Get-Content $LOG_FILE
    }
    else {
        Write-Host '(no compilelog produced by compiler)'
    }
}

function show_incorrect_result {
    param([string]$Expected, [string]$Got)
    Write-Host "EXPECTED: '$Expected'"
    Write-Host "GOT:      '$Got'"
}

function cp_if_exists {
    param([string]$Source, [string]$Dest)
    if (Test-Path $Source) {
        Copy-Item $Source $Dest -Force
    }
}

function Normalize-LineEndings {
    param([string]$Text)
    if ($null -eq $Text) { return '' }
    # Bash command substitution strips all trailing newlines, so mirror that
    # behavior here to avoid false mismatches on the final newline.
    $Text = $Text -replace "`r`n", "`n"
    return ($Text -replace "`n+$")
}

# Environment detection
$CI_OS = Get-CIOS

$LNX_PREFIX = ''
if ($CI_OS -eq 'lnx') {
    $LNX_PREFIX = 'xvfb-run'
}

# Discover test files
$testFiles = @()
if (Test-Path $TEST_DIR) {
    $testFiles = @(Get-ChildItem -Path $TEST_DIR -Filter $TestsToRun -Recurse | Where-Object { $_.Extension -eq '.bas' })
}

if ($testFiles.Count -eq 0) {
    Write-Host 'No test files found'
    exit 0
}

$TEST_COUNT = 0
$TOTAL_RESULT = 0

# Run each test
foreach ($testFile in $testFiles) {
    $testDir = $testFile.DirectoryName
    $testCategory = $testFile.Directory.Name
    $testName = $testFile.BaseName
    $TESTCASE = "$testCategory/$testName"

    Write-Host "[$([datetime]::Now.ToString('HH:mm:ss'))] $PREFIX`: STARTING`: $TESTCASE"

    $EXE = Join-Path $RESULTS_DIR "$testCategory-$testName - output"
    if ($CI_OS -eq 'win') {
        $EXE += '.exe'
    }

    # Determine test type (success vs. error)
    $testType = 'success'
    $errFile = Join-Path $testDir "$testName.err"
    if (Test-Path $errFile) {
        $testType = 'error'
    }

    # Remove existing executable
    if (Test-Path "$EXE*") {
        Remove-Item -Path "$EXE*" -Force -Recurse -ErrorAction SilentlyContinue
    }

    # Get compiler flags
    $compilerFlags = @()
    $flagFile = Join-Path $testDir "$testName.flags"
    if (Test-Path $flagFile) {
        $flagContent = Get-Content $flagFile -Raw
        $compilerFlags = @($flagContent -split '\s+' | Where-Object { $_ })
    }

    # Check for secondary translation units (.modules)
    $extraModules = @()
    $modulesFile = Join-Path $testDir "$testName.modules"
    if (Test-Path $modulesFile) {
        $modulesContent = Get-Content $modulesFile -Raw
        $extraModules = @($modulesContent -split '\s+' | Where-Object { $_ })
    }

    # Check for compile-from-base
    $compileFromBase = Test-Path (Join-Path $testDir "$testName.compile-from-base")

    $compileResultOutput = Join-Path $RESULTS_DIR "$testCategory-$testName-compile_result.txt"

    # Run compilation and preserve generated C++ next to test output.
    # The primary test file is passed first so it acts as the main module (inputPaths[0]),
    # followed by secondary translation units (@extraModules) and compiler flags (@compilerFlags).
    if ($compileFromBase) {
        & $QB64_PATH -f:OptimizeCppProgram=true -f:StripDebugSymbols=false -q -m -x -z1 $testFile.FullName @extraModules @compilerFlags -o $EXE 2>&1 | Out-File $compileResultOutput
    }
    else {
        Push-Location $testDir
        & $QB64_PATH -f:OptimizeCppProgram=true -f:StripDebugSymbols=false -q -m -x -z1 $testFile.Name @extraModules @compilerFlags -o $EXE 2>&1 | Out-File $compileResultOutput
        Pop-Location
    }

    $ERR = $LASTEXITCODE

    if ($testType -eq 'success') {
        $skipRun = $false
        $testResult = ''

        # Check compilation success
        if ($ERR -eq 0) {
            $TEST_COUNT++
            Write-Host "$PREFIX`: $TEST_COUNT`: $TESTCASE`: $GREEN PASS (compilation)!$RESET"
        }
        else {
            $TEST_COUNT++
            Write-Host "$PREFIX`: $TEST_COUNT`: $TESTCASE`: $RED FAILURE!$RESET - Compilation Error:"
            show_failure $testCategory $testName
            $TOTAL_RESULT++
            $skipRun = $true
        }

        # Check executable exists
        if (Test-Path $EXE) {
            $TEST_COUNT++
            Write-Host "$PREFIX`: $TEST_COUNT`: $TESTCASE`: $GREEN PASS (exe exists)!$RESET"
        }
        else {
            $TEST_COUNT++
            Write-Host "$PREFIX`: $TEST_COUNT`: $TESTCASE`: $RED FAILURE!$RESET - Executable does not exist!"
            $TOTAL_RESULT++
            $skipRun = $true
        }

        # Check for output file
        $outputFile = Join-Path $testDir "$testName.output"
        if (-not (Test-Path $outputFile)) {
            Write-Host '(Skipping run test - no .output file)'
            continue
        }

        $expectedResult = Normalize-LineEndings (Get-Content $outputFile -Raw)

        # Run the executable only if we have a chance of success
        if (-not $skipRun) {
            Push-Location $testDir
            $env:QB64PE_LOG_HANDLERS = 'file'
            $env:QB64PE_LOG_SCOPES = 'qb64,libqb,libqb-image,libqb-audio'
            $env:QB64PE_LOG_FILE_PATH = Join-Path $RESULTS_DIR "$testCategory-$testName-log.txt"

            if ($LNX_PREFIX) {
                $testResult = & $LNX_PREFIX $EXE $RESULTS_DIR "$testCategory-$testName" 2>&1 | Out-String
            }
            else {
                $testResult = & $EXE $RESULTS_DIR "$testCategory-$testName" 2>&1 | Out-String
            }
            $ERR = $LASTEXITCODE

            Pop-Location

            $testResult = Normalize-LineEndings $testResult
        }
        else {
            $ERR = 1
        }

        # Save output (empty if we skipped the run)
        $testResult | Out-File (Join-Path $RESULTS_DIR "$testCategory-$testName-run-output.txt")

        # Check execution success
        $TEST_COUNT++
        if ($ERR -eq 0) {
            Write-Host "$PREFIX`: $TEST_COUNT`: $TESTCASE`: $GREEN PASS (Run)!$RESET"
        }
        else {
            Write-Host "$PREFIX`: $TEST_COUNT`: $TESTCASE`: $RED FAILURE!$RESET - Execution Error:"
            if (-not $skipRun) { Write-Host $testResult }
            $TOTAL_RESULT++
        }

        # Check output match
        $TEST_COUNT++
        if ($testResult -eq $expectedResult) {
            Write-Host "$PREFIX`: $TEST_COUNT`: $TESTCASE`: $GREEN PASS (Result)!$RESET"
        }
        else {
            Write-Host "$PREFIX`: $TEST_COUNT`: $TESTCASE`: $RED FAILURE!$RESET - Result is wrong:"
            show_incorrect_result $expectedResult $testResult
            $TOTAL_RESULT++
        }
    }
    else {
        # Error test - expect compilation to fail
        if ($ERR -ne 0) {
            $TEST_COUNT++
            Write-Host "$PREFIX`: $TEST_COUNT`: $TESTCASE`: $GREEN PASS (Compile Error)!$RESET"
        }
        else {
            $TEST_COUNT++
            Write-Host "$PREFIX`: $TEST_COUNT`: $TESTCASE`: $RED FAILURE!$RESET - Compilation Success, was expecting error:"
            show_failure $testCategory $testName
            $TOTAL_RESULT++
        }

        if (Test-Path $EXE) {
            $TEST_COUNT++
            Write-Host "$PREFIX`: $TEST_COUNT`: $TESTCASE`: $RED FAILURE!$RESET - Executable exists, it should not!"
            $TOTAL_RESULT++
        }
        else {
            $TEST_COUNT++
            Write-Host "$PREFIX`: $TEST_COUNT`: $TESTCASE`: $GREEN PASS (exe not exists)!$RESET"
        }

        # Compare error output
        $expectedErr = Normalize-LineEndings (Get-Content (Join-Path (Split-Path $testFile -Parent) "$testName.err") -Raw)
        $actualErr = Normalize-LineEndings (Get-Content $compileResultOutput -Raw)

        $TEST_COUNT++
        if ($actualErr -eq $expectedErr) {
            Write-Host "$PREFIX`: $TEST_COUNT`: $TESTCASE`: $GREEN PASS (Error)!$RESET"
        }
        else {
            Write-Host "$PREFIX`: $TEST_COUNT`: $TESTCASE`: $RED FAILURE!$RESET - Error output differs:"
            show_incorrect_result $expectedErr $actualErr
            $TOTAL_RESULT++
        }
    }
}

exit $TOTAL_RESULT
