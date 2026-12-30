[CmdletBinding()]
param(
    [ValidateSet('Demo','Menu','Verify','Tests','Init')][string]$Action = 'Demo',
    [switch]$NoMenu,
    [string]$MySqlRoot = $env:CMS_MYSQL_ROOT,
    [string]$MySqlInclude = $env:CMS_MYSQL_INCLUDE,
    [string]$MySqlLib = $env:CMS_MYSQL_LIB,
    [string]$MySqlDllDir = $env:CMS_MYSQL_DLL_DIR,
    [string]$Compiler = $env:CMS_CC
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version 2
Push-Location $PSScriptRoot
$promptedPassword = $false
try {
    & "$PSScriptRoot\build.ps1" -Database MySQL -Compiler $Compiler -MySqlRoot $MySqlRoot -MySqlInclude $MySqlInclude -MySqlLib $MySqlLib -MySqlDllDir $MySqlDllDir
    if (-not $env:CMS_DB_HOST) { $env:CMS_DB_HOST = '127.0.0.1' }
    if (-not $env:CMS_DB_PORT) { $env:CMS_DB_PORT = '3306' }
    if (-not $env:CMS_DB_NAME) { $env:CMS_DB_NAME = 'college_lab' }
    if (-not $env:CMS_DB_USER) { $env:CMS_DB_USER = 'college_app' }
    if ($env:CMS_DB_NAME -notmatch '^college_lab(?:_[A-Za-z0-9_]+)?$') { throw "Use a private lab database named college_lab or college_lab_suffix. This launcher does not operate on unrelated databases." }
    if ($null -eq $env:CMS_DB_PASSWORD) {
        $secret = Read-Host "Enter MySQL password for $($env:CMS_DB_USER)" -AsSecureString
        $ptr = [Runtime.InteropServices.Marshal]::SecureStringToBSTR($secret)
        try { $env:CMS_DB_PASSWORD = [Runtime.InteropServices.Marshal]::PtrToStringBSTR($ptr) }
        finally { [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($ptr) }
        $promptedPassword = $true
    }
    $exe = Join-Path $PSScriptRoot 'build\college_mysql.exe'
    function Invoke-College([string[]]$Arguments) {
        & $exe @Arguments
        if ($LASTEXITCODE -ne 0) { throw "MySQL college command failed: $($Arguments -join ' ') (exit $LASTEXITCODE). Check that the local MySQL server, lab database, matching connector DLLs and credentials are configured." }
    }
    Write-Host "MySQL lab: $($env:CMS_DB_USER)@$($env:CMS_DB_HOST):$($env:CMS_DB_PORT)/$($env:CMS_DB_NAME)" -ForegroundColor Cyan
    if ($Action -eq 'Init') { Invoke-College @('init') }
    if ($Action -eq 'Demo') {
        Write-Host 'Use only a newly created, empty fictional lab database. The demo never clears existing data.'
        $confirm = Read-Host 'Type DEMO to initialize and populate this lab'
        if ($confirm -cne 'DEMO') { Write-Host 'Cancelled.'; return }
        Invoke-College @('init')
        Invoke-College @('demo')
        Invoke-College @('verify')
        Invoke-College @('module-test','all')
        if (-not $NoMenu) { Invoke-College @('menu') }
    }
    if ($Action -eq 'Menu') { Invoke-College @('menu') }
    if ($Action -eq 'Verify') { Invoke-College @('verify') }
    if ($Action -eq 'Tests') { Invoke-College @('module-test','all') }
}
finally {
    if ($promptedPassword) { Remove-Item Env:CMS_DB_PASSWORD -ErrorAction SilentlyContinue }
    Pop-Location
}
