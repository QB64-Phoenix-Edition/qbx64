# PowerShell color definitions for cross-platform use

# Enable ANSI escape sequences on Windows 10+ PowerShell
if ([System.Environment]::OSVersion.Platform -eq 'Win32NT' -and $PSVersionTable.PSVersion.Major -ge 7) {
    $null = [System.Console]::OutputEncoding = [System.Text.UTF8Encoding]::new()
}

# ANSI color codes (match tests/colors.sh)
$GREEN = "`e[1;32m"
$RED = "`e[1;31m"
$YELLOW = "`e[1;33m"
$RESET = "`e[m"

# For systems that don't support ANSI, use empty strings
if (-not $env:TERM) {
    $GREEN = ''
    $RED = ''
    $YELLOW = ''
    $RESET = ''
}
