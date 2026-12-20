#requires -Version 5.1
<#
.SYNOPSIS
Hard stop for a testlab install: ends the installer named in install_running.lock together with everything it started.

.DESCRIPTION
The normal way to stop a run is Ctrl+C in its window. This is for a run whose window is gone or stuck: it reads the PID
from <testlab_root>\install_running.lock, kills that process and its whole tree (taskkill /T /F, only that PID), and
removes the lock. Nothing is picked by image name. Without -Root the testlab_root of the config file is used.

    Stop-Testlab.ps1 -ConfigPath C:\WOW\testlab\testlab.config.json
    Stop-Testlab.ps1 -Root C:\WOW\testlab
#>
param(
    [string]$ConfigPath = ".\testlab.config.json",
    [string]$Root = ""
)
$ErrorActionPreference = "Stop"
if ($Root -eq "") {
    if (-not (Test-Path -LiteralPath $ConfigPath -PathType Leaf)) {
        Write-Host "ERROR: no -Root given and the config file was not found: $ConfigPath"
        exit 1
    }
    $cfg = Get-Content -LiteralPath $ConfigPath -Raw | ConvertFrom-Json
    $Root = [string]$cfg.testlab_root
}
$lock = Join-Path $Root "install_running.lock"
if (-not (Test-Path -LiteralPath $lock -PathType Leaf)) {
    Write-Host "No install is running here: there is no lock file at $lock"
    exit 0
}
$ownerPid = 0
foreach ($line in @(Get-Content -LiteralPath $lock)) {
    if ($line -match '^\s*Pid\s*=\s*(\d+)') { $ownerPid = [int]$Matches[1] }
}
if ($ownerPid -le 0) {
    Write-Host "ERROR: the lock file names no PID: $lock (delete it by hand if you are sure nothing runs)"
    exit 1
}
$proc = Get-Process -Id $ownerPid -ErrorAction SilentlyContinue
if ($proc -and @("powershell", "pwsh") -contains $proc.ProcessName) {
    & taskkill.exe /PID $ownerPid /T /F | Out-Null
    Write-Host "Stopped the installer (PID $ownerPid) and everything it started."
} else {
    Write-Host "PID $ownerPid is not a running installer any more; only the lock is removed."
}
Remove-Item -LiteralPath $lock -Force -ErrorAction SilentlyContinue
Write-Host "Lock removed: $lock"
exit 0
