[CmdletBinding()]
param(
    [ValidateSet('Demo','Menu','Verify','Tests')][string]$Action = 'Demo',
    [switch]$NoMenu,
    [string]$Compiler = $env:CMS_CC
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version 2
Push-Location $PSScriptRoot
try {
    & "$PSScriptRoot\build.ps1" -Database Local -Compiler $(if ([string]::IsNullOrWhiteSpace($Compiler)) { "C:\msys64\ucrt64\bin\gcc.exe" } else { $Compiler })
    $exe = Join-Path $PSScriptRoot 'build\college_local.exe'
    $lastFile = Join-Path $PSScriptRoot 'build\last-local-db.txt'
    function Invoke-College([string[]]$Arguments) {
        & $exe @Arguments
        if ($LASTEXITCODE -ne 0) { throw "College command failed: $($Arguments -join ' ') (exit $LASTEXITCODE)." }
    }
    if ($Action -eq 'Demo') {
        # Never delete or clear an existing database. Give each demo a separate file.
        $db = Join-Path $PSScriptRoot ('build\college_demo_' + [Guid]::NewGuid().ToString('N') + '.db')
        $env:CMS_SQLITE_PATH = $db
        Write-Host "Fresh local demo database: $db" -ForegroundColor Cyan
        Invoke-College @('init')
        Invoke-College @('demo')
        Invoke-College @('verify')
        Invoke-College @('module-test','all')
        Set-Content -LiteralPath $lastFile -Value $db -Encoding UTF8
        Write-Host 'All 21 module suites completed.' -ForegroundColor Green
        if (-not $NoMenu) { Invoke-College @('menu') }
    }
    else {
        if (-not (Test-Path -LiteralPath $lastFile -PathType Leaf)) { throw "No completed local demo yet. Run .\run-local.cmd first." }
        $db = (Get-Content -LiteralPath $lastFile -TotalCount 1).Trim()
        if (-not (Test-Path -LiteralPath $db -PathType Leaf)) { throw "The previous demo file is missing. Run .\run-local.cmd again." }
        $env:CMS_SQLITE_PATH = $db
        if ($Action -eq 'Menu') { Invoke-College @('menu') }
        if ($Action -eq 'Verify') { Invoke-College @('verify') }
        if ($Action -eq 'Tests') { Invoke-College @('module-test','all') }
    }
}
finally { Pop-Location }

