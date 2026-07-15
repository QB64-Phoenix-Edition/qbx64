#!/usr/bin/env pwsh
# Generic formatter test suite (PowerShell).
# Tests that encoded binary BASIC files decode and format correctly.
# Covers QB45, PDS71, GW-BASIC, VBDOS1, and any other binary format.

param(
    [string]$Compiler = './qbc'
)

$ROOT_DIR = Split-Path $PSScriptRoot -Parent
$RESULTS_DIR = Join-Path $ROOT_DIR 'tests/results/formatter'

# Create results directory
if (-not (Test-Path $RESULTS_DIR)) {
    New-Item -ItemType Directory -Path $RESULTS_DIR -Force | Out-Null
}

# Verify compiler exists
if (-not (Test-Path $Compiler)) {
    if (Test-Path "$Compiler.exe") {
        $Compiler = "$Compiler.exe"
    }
    else {
        Write-Error "Compiler not found: $Compiler"
        exit 1
    }
}

$testCount = 0
$passCount = 0
$failCount = 0

# Discover all formats under encoded/
$encodedBase = Join-Path $ROOT_DIR 'tests/qbasic_testcases/special/encoded'
Get-ChildItem -Path $encodedBase -Directory | ForEach-Object {
    $format = $_.Name
    $formatDir = $_.FullName
    $asciiBaseDir = Join-Path $ROOT_DIR 'tests/qbasic_testcases/special/ascii' $format
    
    if (-not (Test-Path $asciiBaseDir)) {
        Write-Warning "No ASCII reference directory for format: $format"
        return
    }
    
    # Process each encoded file in this format
    Get-ChildItem -Path $formatDir -Filter '*.BAS' | ForEach-Object {
        $encodedFile = $_.FullName
        $testName = $_.BaseName
        $asciiFile = Join-Path $asciiBaseDir "$testName.BAS"
        $outputFile = Join-Path $RESULTS_DIR "${format}_${testName}-format.bas"
        $resultFile = Join-Path $RESULTS_DIR "${format}_${testName}_result.txt"
        
        # Skip if no reference ASCII file exists
        if (-not (Test-Path $asciiFile)) {
            Write-Host "SKIP: $format/$testName (no reference ASCII file)"
            return
        }
        
        $testCount++
        
        # Run the formatter
        $output = & $Compiler -q -y $encodedFile -o $outputFile 2>&1
        if ($LASTEXITCODE -ne 0) {
            Write-Host "FAIL: $format/$testName (compiler error)"
            $output | Out-File -Encoding UTF8 -FilePath $resultFile
            Write-Host ($output | Select-Object -First 10 | ConvertTo-String)
            $failCount++
            return
        }
        
        # Compare to reference
        $match = (Get-FileHash $outputFile).Hash -eq (Get-FileHash $asciiFile).Hash
        if ($match) {
            Write-Host "PASS: $format/$testName"
            $passCount++
        }
        else {
            Write-Host "FAIL: $format/$testName (output mismatch)"
            $failCount++
            
            # Generate diff output
            $diffOutput = @()
            $diffOutput += '=== Expected vs Actual ==='
            
            # Simple binary comparison message
            $outSize = (Get-Item $outputFile).Length
            $refSize = (Get-Item $asciiFile).Length
            $diffOutput += "Output size: $outSize bytes"
            $diffOutput += "Reference size: $refSize bytes"
            
            $diffOutput | Out-File -Encoding UTF8 -FilePath $resultFile
            Get-Content $resultFile | Write-Host
        }
    }
}

Write-Host ''
Write-Host "Summary: $passCount/$testCount passed"

if ($failCount -gt 0) {
    exit 1
}
