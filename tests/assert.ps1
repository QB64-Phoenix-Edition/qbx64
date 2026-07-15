#!/usr/bin/env pwsh
# Cross-platform test assertion framework for PowerShell

param(
    [Parameter(Mandatory = $true)]
    [string]$TestScript,
    
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]]$Args
)

# Source colors definitions
. (Join-Path (Split-Path $TestScript -Parent) 'colors.ps1')

# Export test framework state
$TEST_COUNT = 0
$TOTAL_RESULT = 0
$PREFIX = ''
$TESTCASE = ''

function assert_success_named {
    param(
        [string]$NAME = '',
        [string]$ERRORMSG = '',
        [scriptblock]$ErrorCommand = $null,
        [parameter(ValueFromRemainingArguments = $true)][string[]]$ErrorArgs
    )
    
    $RESULT = if ($?) { 0 } else { 1 }
    $script:TEST_COUNT++
    
    $output = "$PREFIX`: $TEST_COUNT"
    if ($TESTCASE) { $output += "`: $TESTCASE" }
    if ($NAME) { $output += "`: $NAME" }
    
    if ($RESULT -eq 0) {
        Write-Host "$output`: $GREEN PASS!$RESET"
    }
    else {
        Write-Host "$output`: $RED FAILURE!$RESET" -NoNewline
        if ($ERRORMSG) {
            Write-Host " - $ERRORMSG"
        }
        else {
            Write-Host ''
        }
        
        $script:TOTAL_RESULT++
        
        if ($ErrorCommand -or $ErrorArgs) {
            if ($ErrorCommand) {
                & $ErrorCommand
            }
            if ($ErrorArgs) {
                & $ErrorArgs
            }
        }
    }
}

function assert_success {
    param(
        [string]$ERRORMSG = '',
        [scriptblock]$ErrorCommand = $null,
        [parameter(ValueFromRemainingArguments = $true)][string[]]$ErrorArgs
    )
    
    assert_success_named '' $ERRORMSG $ErrorCommand $ErrorArgs
}

function assert_ignored {
    $script:TEST_COUNT++
    Write-Host "$PREFIX`: $TEST_COUNT`: $TESTCASE`: $YELLOW IGNORED!$RESET"
}

function cp_if_exists {
    param([string]$Source, [string]$Dest)
    if (Test-Path $Source) {
        Copy-Item $Source $Dest -Force
    }
}

# Source the actual test script
$ScriptContent = Get-Content $TestScript -Raw
$ScriptBlock = [scriptblock]::Create($ScriptContent)
& $ScriptBlock @Args

exit $TOTAL_RESULT
