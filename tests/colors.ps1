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

# Robust cross-platform OS detection. Works on PowerShell 5.1 and PowerShell 7+.
function Get-CIOS {
    $os = $env:CI_OS
    if ($os) { return $os }

    if ($IsWindows -or ($env:OS -eq 'Windows_NT')) { return 'win' }
    if ($IsLinux) { return 'lnx' }
    if ($IsMacOS) { return 'osx' }

    # Fallback for Windows PowerShell 5.1 / older .NET where the automatic
    # platform variables are not available.
    try {
        $platform = [System.Environment]::OSVersion.Platform
        if ($platform -eq [System.PlatformID]::Win32NT) { return 'win' }
    } catch {}

    try {
        $uname = & uname -s 2>$null
        if ($uname -eq 'Linux') { return 'lnx' }
        if ($uname -eq 'Darwin') { return 'osx' }
    } catch {}

    return ''
}
