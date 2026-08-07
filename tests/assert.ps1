#!/usr/bin/env pwsh
# PowerShell test runner wrapper.
#
# The bash assert.sh provides $?, state, and helper functions to sourced test
# scripts because shell functions inherit the caller's $? at entry. PowerShell
# functions reset $?/$LASTEXITCODE semantics, so the .ps1 test scripts are
# self-contained and handle their own pass/fail counting. This wrapper simply
# runs the requested test script and exits with the same exit code, mirroring
# the way run_tests.sh invokes assert.sh.

param(
    [Parameter(Mandatory = $true)]
    [string]$TestScript,

    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]]$Args
)

$SCRIPT_DIR = Split-Path $PSCommandPath -Parent
. (Join-Path $SCRIPT_DIR 'colors.ps1')

& $TestScript @Args
exit $LASTEXITCODE
