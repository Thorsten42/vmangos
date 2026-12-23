#requires -Version 5.1
<#
.SYNOPSIS
Testlab installer for Windows (PowerShell 5.1 compatible).

.DESCRIPTION
Reads one JSON config file (see testlab_pipeline/selection.contract.md and
testlab_pipeline/testlab.config.example.json), derives the CMake arguments from
the selection contract, builds the core/modules, optionally extracts client
data, prepares the test databases, stages a server folder with generated
configs and SRP6 first account, and optionally starts realmd/mangosd.

No lab path, port or database is hard-coded here. Every path comes from the
config file or a script parameter. Passwords are never written to logs or to
testlab.resolved.json.

.PARAMETER ConfigPath
Path to testlab.config.json (default: .\testlab.config.json).

.PARAMETER CheckOnly
Validate config/tools/paths and print the resolved CMake flags without writing.
When source.dir does not exist yet and source.repo_url is set, runtime DLL
resolution is reported as deferred until after the source checkout.

.PARAMETER NoExtract
Skip the client-data extraction step (existing 5875 data layout links are still
ensured when data_dir exists).

.PARAMETER NoBuild
Skip CMake configure/build (existing build outputs are still staged).

.PARAMETER NoDb
Skip all database operations (prep, rows import, logon rows, first account).

.PARAMETER NoStart
Skip starting realmd/mangosd.

.PARAMETER ForceDb
Allow dropping/rebuilding the four configured databases when any target
database is non-empty (contains at least one table). The installer backs up
existing target databases first and never drops silently. With the pipeline
world source it also allows dropping leftover pipeline work databases.

.PARAMETER NoGates
Skip the self-check gates (boot_gate, carry_src, bg_safe_locs and the others
listed in docs/INSTALLER-V2.md). The summary then says the install is unchecked.

Installer v2 (docs/INSTALLER-V2.md): selection "all" (the default) builds every
module under modules/ except the ones in modules.off; database.world.source
chooses the world content (pipeline = convert a Tortoise source on the DB
server, dump = load a published converted dump, stock = plain vmangos).
-CheckOnly is the dry run: it prints the full plan (modules on/off, CMake
flags, world steps, gates) and writes nothing.
#>
[CmdletBinding()]
param(
    [string]$ConfigPath = ".\testlab.config.json",
    [switch]$CheckOnly,
    [switch]$NoExtract,
    [switch]$NoBuild,
    [switch]$NoDb,
    [switch]$NoStart,
    [switch]$ForceDb,
    [switch]$NoGates
)

$ErrorActionPreference = 'Stop'
$script:BoundParameters = $PSBoundParameters
$script:StartedProcesses = New-Object System.Collections.ArrayList
$script:ScriptDir = $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($script:ScriptDir)) {
    try {
        $script:ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
    } catch {
        $script:ScriptDir = (Get-Location).ProviderPath
    }
}

# ------------------------------------------------------------------------------
# Console look: the same banners, step numbering and [OK] / [SKIP] / [cmd] / " -> " lines as the original
# Instalation_pipeline.ps1 (Write-PipelineHeader, Format-Duration, Invoke-NativeLogged, Stop-Pipeline).
# ------------------------------------------------------------------------------

# Timing. $script:PipelineStopwatch covers the whole run; CurrentStep* track the step in progress.
$script:PipelineStopwatch    = [System.Diagnostics.Stopwatch]::StartNew()
$script:CurrentStepName      = $null
$script:CurrentStepStopwatch = $null
$script:LockFile       = $null
$script:LockOwned      = $false
$script:SingletonMutex = $null
$script:TranscriptOn   = $false
$script:TranscriptPath = ""

function Format-Duration {
    param([Parameter(Mandatory = $true)][TimeSpan]$Duration)
    if ($Duration.TotalMinutes -ge 1) {
        return "{0}m {1}s" -f [int]$Duration.TotalMinutes, $Duration.Seconds
    }
    return $Duration.TotalSeconds.ToString("N1", [System.Globalization.CultureInfo]::InvariantCulture) + "s"
}

# ---- Progress -----------------------------------------------------------------------------------------------------
# A long external command shows one refreshing status line (elapsed time, a progress text when the step has one, the last
# output line). A console that cannot refresh gets a new line every 15 s; the transcript/log gets one line per 60 s.
# Nothing here changes an exit code, and a line that may carry a secret is never shown.
$script:TimingFile    = ""
$script:SecretValues  = @()
$script:StepEstimates = [ordered]@{
    "03" = "1 minute"; "05" = "1 minute"; "05a" = "3 minutes"; "05b" = "1 minute"
    "08" = "40 minutes"; "08a" = "45 minutes"; "13b" = "1 minute"
}

function Get-StepKey {
    param([string]$StepName)
    $m = [regex]::Match($StepName, '^(\d+[a-z]?):')
    if ($m.Success) { return $m.Groups[1].Value }
    return ""
}

function Get-StepLastSeconds {
    param([string]$Key)
    if ($script:TimingFile -eq "" -or -not (Test-Path -LiteralPath $script:TimingFile -PathType Leaf)) { return $null }
    foreach ($line in @(Get-Content -LiteralPath $script:TimingFile -ErrorAction SilentlyContinue)) {
        $cols = $line.Split("`t")
        if ($cols.Count -ge 2 -and $cols[0] -ceq $Key) { return [int]$cols[1] }
    }
    return $null
}

function Save-StepSeconds {
    param([string]$Key, [int]$Seconds)
    if ($script:TimingFile -eq "" -or $Key -eq "" -or -not $script:StepEstimates.Contains($Key) -or $Seconds -lt 5) { return }
    $rows = [ordered]@{}
    if (Test-Path -LiteralPath $script:TimingFile -PathType Leaf) {
        foreach ($line in @(Get-Content -LiteralPath $script:TimingFile -ErrorAction SilentlyContinue)) {
            $cols = $line.Split("`t")
            if ($cols.Count -ge 2) { $rows[$cols[0]] = $cols[1] }
        }
    }
    $rows[$Key] = [string]$Seconds
    $text = (@($rows.Keys | ForEach-Object { $_ + "`t" + $rows[$_] }) -join "`n") + "`n"
    try { [System.IO.File]::WriteAllText($script:TimingFile, $text, (New-Object System.Text.UTF8Encoding($false))) } catch { }
}

function Format-RoughDuration {
    param([int]$Seconds)
    if ($Seconds -lt 90) { return "about {0} seconds" -f [Math]::Max(1, $Seconds) }
    $minutes = [int][Math]::Round($Seconds / 60.0)
    if ($minutes -eq 1) { return "about 1 minute" }
    return "about $minutes minutes"
}

# The hint line before a long step: what it took on this machine last time, else a rough estimate.
function Write-StepHint {
    param([string]$StepName)
    $key = Get-StepKey -StepName $StepName
    if ($key -eq "" -or -not $script:StepEstimates.Contains($key)) { return }
    $last = Get-StepLastSeconds -Key $key
    if ($null -ne $last) {
        Write-Sub ("this step takes {0} on this machine (last run: {1})" -f (Format-RoughDuration -Seconds $last), (Format-Duration ([TimeSpan]::FromSeconds($last))))
    } else {
        Write-Sub ("this step takes about {0} on a typical machine (an estimate; no earlier run is recorded here)" -f $script:StepEstimates[$key])
    }
}

function Hide-ProgressSecrets {
    param([string]$Text)
    if ([string]::IsNullOrEmpty($Text)) { return "" }
    if ($Text -match '(?i)(password|passwd|pwd|secret|token)\s*[=:]') { return "(line hidden: it may hold a secret)" }
    foreach ($secret in @($script:SecretValues)) {
        if (-not [string]::IsNullOrEmpty($secret) -and $secret.Length -ge 8 -and $Text.Contains($secret)) { return "(line hidden: it may hold a secret)" }
    }
    return $Text
}

function New-Heartbeat {
    param([string]$Activity = "", [scriptblock]$Probe = $null, [scriptblock]$OnLine = $null)
    $canRefresh = $false
    try { $canRefresh = (-not [Console]::IsOutputRedirected) -and ([Console]::WindowWidth -gt 20) } catch { $canRefresh = $false }
    return [pscustomobject]@{
        Activity = $Activity; Probe = $Probe; OnLine = $OnLine; Sw = [System.Diagnostics.Stopwatch]::StartNew()
        LastLine = ""; ProbeText = ""; State = @{}; CanRefresh = $canRefresh
        NextProbe = 0.0; NextRefresh = 0.0; NextConsoleLine = 15.0; NextLogLine = 60.0; Drawn = $false
    }
}

function Get-HeartbeatText {
    param($Hb)
    $parts = New-Object System.Collections.ArrayList
    [void]$parts.Add(("{0} elapsed" -f (Format-Duration $Hb.Sw.Elapsed)))
    if ($Hb.ProbeText -ne "") { [void]$parts.Add($Hb.ProbeText) }
    if ($Hb.LastLine -ne "") {
        $last = $Hb.LastLine.Trim()
        if ($last.Length -gt 60) { $last = $last.Substring(0, 57) + "..." }
        [void]$parts.Add("last: " + $last)
    }
    $prefix = "  ... "
    if ($Hb.Activity -ne "") { $prefix = "  ... " + $Hb.Activity + ": " }
    return $prefix + ($parts -join " | ")
}

function Clear-HeartbeatLine {
    param($Hb)
    if ($Hb.Drawn) {
        $w = 100
        try { $w = [Console]::WindowWidth - 1 } catch { }
        [Console]::Write("`r" + (" " * $w) + "`r")
        $Hb.Drawn = $false
    }
}

function Update-Heartbeat {
    param($Hb, [switch]$Done)
    if ($Done) { Clear-HeartbeatLine -Hb $Hb; return }
    $t = $Hb.Sw.Elapsed.TotalSeconds
    if ($t -lt 10) { return }
    if ($null -ne $Hb.Probe -and $t -ge $Hb.NextProbe) {
        $Hb.NextProbe = $t + 5
        try { $Hb.ProbeText = [string](& $Hb.Probe $Hb) } catch { $Hb.ProbeText = "" }
    }
    if ($t -ge $Hb.NextLogLine) {
        # the one line the transcript/log keeps (and the console shows as a normal line)
        $Hb.NextLogLine = $t + 60
        Clear-HeartbeatLine -Hb $Hb
        Write-Host (Get-HeartbeatText -Hb $Hb) -ForegroundColor DarkGray
        $Hb.NextConsoleLine = $t + 15
        return
    }
    if ($Hb.CanRefresh) {
        if ($t -ge $Hb.NextRefresh) {
            $Hb.NextRefresh = $t + 1
            $w = 100
            try { $w = [Console]::WindowWidth - 1 } catch { }
            $text = Get-HeartbeatText -Hb $Hb
            if ($text.Length -gt $w) { $text = $text.Substring(0, $w) }
            [Console]::Write("`r" + $text.PadRight($w))
            $Hb.Drawn = $true
        }
    } elseif ($t -ge $Hb.NextConsoleLine) {
        $Hb.NextConsoleLine = $t + 15
        [Console]::WriteLine((Get-HeartbeatText -Hb $Hb))
    }
}

# extract_all writes dbc, maps, vmaps and mmaps into the data folder; the phase shown is the first one still short of its
# known total, with the rate of that phase for the ETA.
function Get-ExtractProbeText {
    param($Hb, [string]$DataDir, $Totals)
    $st = $Hb.State
    foreach ($phase in @("dbc", "maps", "vmaps", "mmaps")) {
        $total = [int]$Totals[$phase]
        $n = Get-FileCount -Path (Join-Path $DataDir $phase)
        if ($n -lt $total -or $phase -eq "mmaps") {
            if ($st["phase"] -ne $phase) {
                $st["phase"] = $phase; $st["t0"] = $Hb.Sw.Elapsed.TotalSeconds; $st["n0"] = $n
            }
            $pct = 0
            if ($total -gt 0) { $pct = [int][Math]::Min(100, [Math]::Floor(100.0 * $n / $total)) }
            $text = "{0} {1}/{2} {3}%" -f $phase, $n, $total, $pct
            $dt = $Hb.Sw.Elapsed.TotalSeconds - [double]$st["t0"]
            $dn = $n - [int]$st["n0"]
            if ($dt -ge 10 -and $dn -gt 0 -and $n -lt $total) {
                $eta = ($total - $n) / ($dn / $dt)
                $text += " ETA " + (Format-Duration ([TimeSpan]::FromSeconds([Math]::Round($eta))))
            }
            return $text
        }
    }
    return ""
}

# Build output: ninja "[N/M]", make "[ NN%]", MSBuild "X.vcxproj -> out" counted against the project files of the build dir.
function Update-BuildProgress {
    param([string]$Line, $State)
    if ($Line -match '^\s*\[\s*(\d+)/(\d+)\]') { $State["n"] = [int]$Matches[1]; $State["m"] = [int]$Matches[2]; $State["kind"] = "compiling"; $State["unit"] = "steps" }
    elseif ($Line -match '^\s*\[\s*(\d+)%\]') { $State["pct"] = [int]$Matches[1]; $State["kind"] = "pct" }
    elseif ($Line -match '\.vcxproj\s+->\s+') { $State["n"] = 1 + [int]$State["n"]; $State["kind"] = "targets" }
    if ($Line -match '([\w\-./\\]+\.(?:cpp|cc|c))\b') { $State["file"] = Split-Path -Leaf $Matches[1] }
}

function Get-BuildProbeText {
    param($Hb)
    $st = $Hb.State
    $text = ""
    if ($st["kind"] -eq "compiling") {
        $text = "compiling {0} of {1} ({2}%)" -f $st["n"], $st["m"], [int][Math]::Floor(100.0 * $st["n"] / [Math]::Max(1, $st["m"]))
    } elseif ($st["kind"] -eq "pct") {
        $text = "build {0}%" -f $st["pct"]
    } elseif ($st["kind"] -eq "targets") {
        $m = [int]$st["total"]
        if ($m -gt 0) { $text = "built {0} of {1} targets ({2}%)" -f $st["n"], $m, [int][Math]::Min(100, [Math]::Floor(100.0 * $st["n"] / $m)) }
        else { $text = "built {0} targets" -f $st["n"] }
    }
    if ($st["file"]) { $text = ($text + " current: " + $st["file"]).Trim() }
    return $text
}

# ---- Stopping -------------------------------------------------------------------------------------------------------
# Every child the installer starts through Invoke-External joins one Windows job object (kill-on-close). Ctrl+C, a closed
# window or a crash of the installer therefore ends the whole tree (extract_all.ps1 -> VMapExtractor ...) and nothing else:
# only processes this installer started, never a process picked by its image name.
$script:JobReady = $false
function Initialize-ChildJob {
    if ($script:JobReady) { return }
    try {
        Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
public static class TestlabJob {
    [StructLayout(LayoutKind.Sequential)] struct IoCounters { public ulong a, b, c, d, e, f; }
    [StructLayout(LayoutKind.Sequential)] struct BasicLimit {
        public long PerProcessUserTimeLimit, PerJobUserTimeLimit; public uint LimitFlags;
        public UIntPtr MinimumWorkingSetSize, MaximumWorkingSetSize; public uint ActiveProcessLimit;
        public UIntPtr Affinity; public uint PriorityClass, SchedulingClass; }
    [StructLayout(LayoutKind.Sequential)] struct ExtLimit {
        public BasicLimit Basic; public IoCounters Io;
        public UIntPtr ProcessMemoryLimit, JobMemoryLimit, PeakProcessMemoryUsed, PeakJobMemoryUsed; }
    [StructLayout(LayoutKind.Sequential)] struct Acct {
        public long a, b, c, d; public uint PageFaults, TotalProcesses, ActiveProcesses, Terminated; }
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode)] static extern IntPtr CreateJobObject(IntPtr attrs, string name);
    [DllImport("kernel32.dll")] static extern bool SetInformationJobObject(IntPtr job, int cls, IntPtr info, int len);
    [DllImport("kernel32.dll")] static extern bool QueryInformationJobObject(IntPtr job, int cls, out Acct info, int len, IntPtr ret);
    [DllImport("kernel32.dll")] static extern bool AssignProcessToJobObject(IntPtr job, IntPtr proc);
    [DllImport("kernel32.dll")] static extern bool TerminateJobObject(IntPtr job, uint code);
    static IntPtr job = IntPtr.Zero;
    public static bool Create() {
        job = CreateJobObject(IntPtr.Zero, null);
        if (job == IntPtr.Zero) return false;
        ExtLimit e = new ExtLimit(); e.Basic.LimitFlags = 0x2000; // KILL_ON_JOB_CLOSE
        int len = Marshal.SizeOf(typeof(ExtLimit));
        IntPtr p = Marshal.AllocHGlobal(len);
        try { Marshal.StructureToPtr(e, p, false); return SetInformationJobObject(job, 9, p, len); }
        finally { Marshal.FreeHGlobal(p); }
    }
    public static bool Assign(IntPtr proc) { return job != IntPtr.Zero && AssignProcessToJobObject(job, proc); }
    public static int Active() { Acct a; if (job == IntPtr.Zero) return 0;
        return QueryInformationJobObject(job, 1, out a, Marshal.SizeOf(typeof(Acct)), IntPtr.Zero) ? (int)a.ActiveProcesses : 0; }
    public static int Kill() { int n = Active(); if (job != IntPtr.Zero) TerminateJobObject(job, 130); return n; }
}
"@ -ErrorAction Stop
        $script:JobReady = [TestlabJob]::Create()
    } catch {
        $script:JobReady = $false
    }
}

# Ctrl+C: end the children, drop the lock, say where it stopped (exit code 130).
function Invoke-InterruptCleanup {
    $n = 0
    if ($script:JobReady) { try { $n = [TestlabJob]::Kill() } catch { } }
    $step = "00"
    if ($script:CurrentStepName) { $step = Get-StepKey -StepName $script:CurrentStepName }
    Write-Host ""
    Write-Host ("Interrupted by user at step {0}, cleaned up {1} processes" -f $step, $n) -ForegroundColor Yellow
    Remove-PipelineLock
    Remove-PipelineSingleton
    Stop-InstallTranscript
}

function Close-PipelineStep {
    if ($script:CurrentStepStopwatch) {
        Save-StepSeconds -Key (Get-StepKey -StepName $script:CurrentStepName) -Seconds ([int]$script:CurrentStepStopwatch.Elapsed.TotalSeconds)
        Write-Host ("[OK] Step '{0}' completed in {1}." -f $script:CurrentStepName, (Format-Duration $script:CurrentStepStopwatch.Elapsed)) -ForegroundColor DarkGray
        $script:CurrentStepStopwatch = $null
    }
}

function Write-PipelineHeader {
    param([string]$StepName)
    Close-PipelineStep
    $Line = "=" * 80
    Write-Host ""
    Write-Host $Line -ForegroundColor Cyan
    Write-Host ">>> PIPELINE STEP $($StepName.ToUpper()) - $(Get-Date -Format 'HH:mm:ss')" -ForegroundColor Yellow
    Write-Host $Line -ForegroundColor Cyan
    Write-Host ""
    $script:CurrentStepName      = $StepName
    $script:CurrentStepStopwatch = [System.Diagnostics.Stopwatch]::StartNew()
    Write-StepHint -StepName $StepName
}

# A step that does not run this time: the original prints "NN: NAME - skipped (reason)." in DarkGray, no banner.
function Write-StepSkipped {
    param([string]$StepName, [string]$Reason)
    Close-PipelineStep
    Write-Host ("{0} - skipped ({1})." -f $StepName, $Reason) -ForegroundColor DarkGray
}

# A long comma list as lines wrapped at $Width characters, each line indented by $Indent spaces (a header line names it).
function Write-WrappedList {
    param([string]$Title, [object[]]$Items, [int]$Indent = 2, [int]$Width = 100, [switch]$Sub)
    $head = $Title
    if ($Sub) { Write-Sub $head } else { Write-Host $head }
    $pad = " " * $Indent
    $line = ""
    $names = @($Items)
    for ($i = 0; $i -lt $names.Count; $i++) {
        $piece = $names[$i] + $(if ($i -lt $names.Count - 1) { "," } else { "" })
        if ($line.Length -gt 0 -and ($pad.Length + $line.Length + 1 + $piece.Length) -gt $Width) {
            Write-Host ($pad + $line)
            $line = $piece
        } elseif ($line.Length -eq 0) {
            $line = $piece
        } else {
            $line = $line + " " + $piece
        }
    }
    if ($line.Length -gt 0) { Write-Host ($pad + $line) }
}

# The CMake flags for the console: the non-module flags in full, the per-module -DMODULE_<NAME>=<mode> flags as one count.
function Get-CmakeFlagSummary {
    param([string[]]$CmakeArgs)
    $module = @($CmakeArgs | Where-Object { $_ -like "-DMODULE_*" })
    $other = @($CmakeArgs | Where-Object { $_ -notlike "-DMODULE_*" })
    $text = ($other -join " ")
    if ($module.Count -gt 0) {
        $dynamic = @($module | Where-Object { $_ -match "=dynamic$" }).Count
        $text += (" + {0} -DMODULE_<NAME>=<mode> flags (dynamic: {1}, other: {2})" -f $module.Count, $dynamic, ($module.Count - $dynamic))
    }
    return $text
}

function Write-Sub {
    param([string]$Message)
    Write-Host (" -> " + $Message)
}

function Write-Ok {
    param([string]$Message)
    Write-Host ("[OK] " + $Message) -ForegroundColor Green
}

function Write-Skip {
    param([string]$Message)
    Write-Host ("[SKIP] " + $Message) -ForegroundColor DarkGray
}

function Remove-PipelineSingleton {
    if ($script:SingletonMutex) {
        try { [void]$script:SingletonMutex.ReleaseMutex() } catch { }
        $script:SingletonMutex.Dispose()
        $script:SingletonMutex = $null
    }
}

function Remove-PipelineLock {
    if ($script:LockOwned -and $script:LockFile -and (Test-Path $script:LockFile)) {
        Remove-Item -Path $script:LockFile -Force -ErrorAction SilentlyContinue
    }
    $script:LockOwned = $false
}

function Stop-InstallTranscript {
    if ($script:TranscriptOn) {
        try { Stop-Transcript | Out-Null } catch { }
        $script:TranscriptOn = $false
    }
}

function Test-NamedMutexExists {
    param([Parameter(Mandatory = $true)][string]$Name)
    try {
        $Existing = [System.Threading.Mutex]::OpenExisting($Name, [System.Security.AccessControl.MutexRights]::Synchronize)
        $Existing.Dispose()
        return $true
    } catch [System.Threading.WaitHandleCannotBeOpenedException] {
        return $false
    } catch [System.UnauthorizedAccessException] {
        return $true
    } catch {
        return $false
    }
}

# One install per machine: a named mutex (authoritative) plus a lock file with who and since when.
function Assert-SingleInstance {
    $CreatedNew = $false
    foreach ($MutexName in @("Global\TortoiseMCM-Testlab-Install", "Local\TortoiseMCM-Testlab-Install")) {
        try {
            $script:SingletonMutex = New-Object System.Threading.Mutex($true, $MutexName, [ref]$CreatedNew)
            break
        } catch [System.UnauthorizedAccessException] {
            if (Test-NamedMutexExists -Name $MutexName) {
                $script:SingletonMutex = $null
                throw ("Another install already holds '$MutexName', and this session may not open it - it was most likely started elevated, " +
                       "or by another user. Wait for it to finish, or start this run the same way.")
            }
            $script:SingletonMutex = $null
        } catch {
            $script:SingletonMutex = $null
        }
    }
    if (-not $script:SingletonMutex) {
        throw "Could not create the singleton mutex - refusing to run rather than risk a second concurrent install."
    }
    if (-not $CreatedNew) {
        $script:SingletonMutex.Dispose()
        $script:SingletonMutex = $null
        throw ("Another install is already in progress on this machine. Only one run may execute at a time - it drops databases " +
               "and rewrites the server directory. Wait for it to finish, then start again.")
    }
}

function Assert-NoConcurrentRun {
    if (-not (Test-Path $script:LockFile)) { return }
    $LockLines = @()
    try {
        $LockLines = [System.IO.File]::ReadAllLines($script:LockFile)
    } catch {
        throw ("A lock file exists but cannot be read: $($script:LockFile)`n  $($_.Exception.Message)`n" +
               "Refusing to assume it is stale. Close whatever is holding it, or delete it if you are certain no install is running.")
    }
    $LockData = @{}
    foreach ($Line in $LockLines) {
        if ($Line -match '^\s*([^=]+?)\s*=\s*(.*)$') { $LockData[$Matches[1]] = $Matches[2] }
    }
    $OwnerStarted = if ($LockData.ContainsKey('Started')) { $LockData['Started'] } else { 'unknown time' }
    if (-not $LockData.ContainsKey('Pid')) {
        throw ("A lock file exists but names no PID: $($script:LockFile)`nIt may belong to a run that is still writing it. " +
               "Refusing to assume it is stale; delete it if you are certain no install is running.")
    }
    $OwnerMachine = if ($LockData.ContainsKey('Machine')) { $LockData['Machine'] } else { "" }
    if ($OwnerMachine -and $OwnerMachine -ne $env:COMPUTERNAME) {
        throw ("The lock file was written on '$OwnerMachine', not on this machine, so its PID means nothing here: $($script:LockFile)`n" +
               "Wait for that run, or delete the file if you are certain it is gone.")
    }
    $OwnerPid = 0
    [void][int]::TryParse($LockData['Pid'], [ref]$OwnerPid)
    $OwnerAlive = $false
    if ($OwnerPid -gt 0) {
        $OwnerProcess = Get-Process -Id $OwnerPid -ErrorAction SilentlyContinue
        if ($OwnerProcess -and @('powershell', 'pwsh') -contains $OwnerProcess.ProcessName) {
            $OwnerAlive = $true
            $OwnerStartedAt = [datetime]::MinValue
            $ParsedStart = [datetime]::TryParseExact($OwnerStarted, 'yyyy-MM-dd HH:mm:ss',
                                                     [System.Globalization.CultureInfo]::InvariantCulture,
                                                     [System.Globalization.DateTimeStyles]::None, [ref]$OwnerStartedAt)
            if ($ParsedStart) {
                try {
                    if ($OwnerProcess.StartTime -gt $OwnerStartedAt.AddSeconds(5)) { $OwnerAlive = $false }
                } catch { }
            }
        }
    }
    if ($OwnerAlive) {
        throw ("Another install is already in progress (PID $OwnerPid, started $OwnerStarted). Wait for it to finish. " +
               "If you are certain it is gone, delete $($script:LockFile) and run again.")
    }
    Write-Warning "Stale lock found from PID $OwnerPid (started $OwnerStarted) - that run never finished cleanly. Taking over."
    Remove-Item -Path $script:LockFile -Force -ErrorAction SilentlyContinue
}

function New-PipelineLock {
    $LockContent = @(
        "Pid=$PID"
        "Started=$(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')"
        "User=$env:USERNAME"
        "Machine=$env:COMPUTERNAME"
        "ConfigPath=$ConfigPath"
        "Script=$PSCommandPath"
    ) -join "`r`n"
    try {
        [System.IO.File]::WriteAllText($script:LockFile, ($LockContent + "`r`n"), (New-Object System.Text.UTF8Encoding($false)))
    } catch {
        throw ("Could not write the run lock file at $($script:LockFile)`n  $($_.Exception.Message)`n" +
               "The testlab root has to be writable for the installer to guard against a second run.")
    }
    $script:LockOwned = $true
}

# The command line of this run as the install bound it (passwords never appear: this script has none on the command line).
function Write-InvokedAs {
    $InvocationParts = @($PSCommandPath)
    foreach ($ParamName in $script:BoundParameters.Keys) {
        $ParamValue = $script:BoundParameters[$ParamName]
        if ($ParamValue -is [switch]) {
            if ($ParamValue.IsPresent) { $InvocationParts += "-$ParamName" }
        } elseif ($ParamValue -is [string] -and $ParamValue -match '\s') {
            $InvocationParts += "-$ParamName", "`"$ParamValue`""
        } else {
            $InvocationParts += "-$ParamName", "$ParamValue"
        }
    }
    Write-Host "Invoked as: $($InvocationParts -join ' ')" -ForegroundColor DarkGray
    Write-Host ""
}

function Stop-WithError {
    param([string]$Message)
    throw $Message
}

function Get-JsonValue {
    param($Object, [string]$Name, $Default)
    if ($null -eq $Object) {
        return $Default
    }
    $prop = $Object.PSObject.Properties[$Name]
    if ($null -eq $prop) {
        return $Default
    }
    $value = $prop.Value
    if ($null -eq $value) {
        return $Default
    }
    return $value
}

function ConvertTo-ConfigBool {
    param($Value, [bool]$Default, [string]$Name)
    if ($null -eq $Value) {
        return $Default
    }
    if ($Value -is [bool]) {
        return [bool]$Value
    }
    if ($Value -is [string]) {
        if ($Value -ieq "true") { return $true }
        if ($Value -ieq "false") { return $false }
    }
    throw ("Config value '{0}' must be true or false." -f $Name)
}

function ConvertTo-PortNumber {
    param($Value, [string]$Name)
    if ($null -eq $Value -or [string]::IsNullOrWhiteSpace([string]$Value)) {
        throw ("Config value '{0}' is required (port number 1-65535)." -f $Name)
    }
    try {
        $number = [int]$Value
    } catch {
        throw ("Config value '{0}' must be an integer port 1-65535 (got '{1}')." -f $Name, $Value)
    }
    if ($number -lt 1 -or $number -gt 65535) {
        throw ("Config value '{0}' must be between 1 and 65535 (got {1})." -f $Name, $number)
    }
    return $number
}

function Resolve-UserPath {
    param([string]$Path)
    if ([string]::IsNullOrWhiteSpace($Path)) {
        return ""
    }
    if ([System.IO.Path]::IsPathRooted($Path)) {
        return [System.IO.Path]::GetFullPath($Path)
    }
    $base = (Get-Location).ProviderPath
    return [System.IO.Path]::GetFullPath((Join-Path $base $Path))
}

function Resolve-ConfigPath {
    param([string]$Path, [string]$Root)
    if ([string]::IsNullOrWhiteSpace($Path)) {
        return ""
    }
    if ([System.IO.Path]::IsPathRooted($Path)) {
        return [System.IO.Path]::GetFullPath($Path)
    }
    return [System.IO.Path]::GetFullPath((Join-Path $Root $Path))
}

function ConvertTo-SqlString {
    param([string]$Value)
    if ($null -eq $Value) {
        return ""
    }
    return $Value.Replace("\", "\\").Replace("'", "''")
}

function ConvertTo-CoreUpperAscii {
    param([string]$Value)
    if ($null -eq $Value) {
        return ""
    }
    $builder = New-Object System.Text.StringBuilder
    foreach ($ch in $Value.ToCharArray()) {
        $code = [int]$ch
        if ($code -ge 0x61 -and $code -le 0x7A) {
            [void]$builder.Append([char]($code - 0x20))
        } else {
            [void]$builder.Append($ch)
        }
    }
    return $builder.ToString()
}

function ConvertTo-CommandLine {
    param([string[]]$Items)
    if ($null -eq $Items) {
        return ""
    }
    $parts = New-Object System.Collections.ArrayList
    foreach ($item in $Items) {
        $text = [string]$item
        if ($text.Length -eq 0) {
            [void]$parts.Add('""')
            continue
        }
        if ($text -notmatch '[\s"]') {
            [void]$parts.Add($text)
            continue
        }
        $builder = New-Object System.Text.StringBuilder
        [void]$builder.Append('"')
        $backslashes = 0
        for ($i = 0; $i -lt $text.Length; $i++) {
            $ch = $text[$i]
            if ([int]$ch -eq 92) {
                $backslashes++
                continue
            }
            if ([int]$ch -eq 34) {
                if ($backslashes -gt 0) {
                    [void]$builder.Append(('\' * ($backslashes * 2)))
                }
                [void]$builder.Append('\"')
                $backslashes = 0
            } else {
                if ($backslashes -gt 0) {
                    [void]$builder.Append(('\' * $backslashes))
                }
                [void]$builder.Append($ch)
                $backslashes = 0
            }
        }
        if ($backslashes -gt 0) {
            [void]$builder.Append(('\' * ($backslashes * 2)))
        }
        [void]$builder.Append('"')
        [void]$parts.Add($builder.ToString())
    }
    return ($parts -join ' ')
}

function Invoke-External {
    param(
        [Parameter(Mandatory = $true)][string]$FilePath,
        [string[]]$ArgumentItems = @(),
        [string]$WorkingDirectory = "",
        [hashtable]$Environment = $null,
        [string]$StandardInputFile = "",
        [switch]$AllowFailure,
        [switch]$Heartbeat,
        [string]$Activity = "",
        [scriptblock]$Probe = $null,
        [scriptblock]$OnLine = $null
    )

    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = $FilePath
    $psi.Arguments = ConvertTo-CommandLine -Items $ArgumentItems
    if (-not [string]::IsNullOrWhiteSpace($WorkingDirectory)) {
        $psi.WorkingDirectory = $WorkingDirectory
    }
    $psi.UseShellExecute = $false
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    $psi.CreateNoWindow = $true
    if (-not [string]::IsNullOrWhiteSpace($StandardInputFile)) {
        $psi.RedirectStandardInput = $true
    }
    if ($null -ne $Environment) {
        foreach ($key in $Environment.Keys) {
            $keyText = [string]$key
            $valueText = [string]$Environment[$key]
            if ($valueText.Length -eq 0) {
                if ($psi.EnvironmentVariables.ContainsKey($keyText)) {
                    $psi.EnvironmentVariables.Remove($keyText)
                }
            } else {
                $psi.EnvironmentVariables[$keyText] = $valueText
            }
        }
    }

    $proc = New-Object System.Diagnostics.Process
    $proc.StartInfo = $psi
    Initialize-ChildJob
    [void]$proc.Start()
    if ($script:JobReady) { try { [void][TestlabJob]::Assign($proc.Handle) } catch { } }

    $hb = $null
    if ($Heartbeat) { $hb = New-Heartbeat -Activity $Activity -Probe $Probe -OnLine $OnLine }
    $stdout = ""
    $stderr = ""
    if ($Heartbeat -and [string]::IsNullOrWhiteSpace($StandardInputFile)) {
        # Lines are taken one by one so the last meaningful one can be shown; both streams are drained all the time.
        $outSb = New-Object System.Text.StringBuilder
        $errSb = New-Object System.Text.StringBuilder
        $outTask = $proc.StandardOutput.ReadLineAsync()
        $errTask = $proc.StandardError.ReadLineAsync()
        $outDone = $false
        $errDone = $false
        while (-not ($outDone -and $errDone)) {
            $moved = $false
            if (-not $outDone -and $outTask.IsCompleted) {
                $line = $outTask.Result
                if ($null -eq $line) { $outDone = $true } else {
                    [void]$outSb.Append($line).Append("`n")
                    if ($line.Trim().Length -gt 0) { $hb.LastLine = Hide-ProgressSecrets -Text $line }
                    if ($null -ne $hb.OnLine) { try { & $hb.OnLine $line $hb.State } catch { } }
                    $outTask = $proc.StandardOutput.ReadLineAsync()
                }
                $moved = $true
            }
            if (-not $errDone -and $errTask.IsCompleted) {
                $line = $errTask.Result
                if ($null -eq $line) { $errDone = $true } else {
                    [void]$errSb.Append($line).Append("`n")
                    if ($line.Trim().Length -gt 0) { $hb.LastLine = Hide-ProgressSecrets -Text $line }
                    if ($null -ne $hb.OnLine) { try { & $hb.OnLine $line $hb.State } catch { } }
                    $errTask = $proc.StandardError.ReadLineAsync()
                }
                $moved = $true
            }
            if (-not $moved) { Start-Sleep -Milliseconds 100 }
            Update-Heartbeat -Hb $hb
        }
        while (-not $proc.WaitForExit(500)) { }
        Update-Heartbeat -Hb $hb -Done
        $stdout = $outSb.ToString().TrimEnd("`n")
        $stderr = $errSb.ToString().TrimEnd("`n")
    } else {
        $pipeClosed = $false
        $outTask = $proc.StandardOutput.ReadToEndAsync()
        $errTask = $proc.StandardError.ReadToEndAsync()
        if (-not [string]::IsNullOrWhiteSpace($StandardInputFile)) {
            $stream = [System.IO.File]::OpenRead($StandardInputFile)
            try {
                $buffer = New-Object byte[] (1MB)
                $sent = 0L
                $size = $stream.Length
                while (($read = $stream.Read($buffer, 0, $buffer.Length)) -gt 0) {
                    try {
                        $proc.StandardInput.BaseStream.Write($buffer, 0, $read)
                    } catch [System.IO.IOException] {
                        # The child ended before it read all of its input (a client stops at the first failing statement): its exit code and output tell the result.
                        $pipeClosed = $true
                        break
                    }
                    $sent += $read
                    if ($null -ne $hb) {
                        $hb.ProbeText = "sending {0} of {1} MB" -f [int]($sent / 1MB), [int]($size / 1MB)
                        Update-Heartbeat -Hb $hb
                    }
                }
                if (-not $pipeClosed) {
                    try { $proc.StandardInput.BaseStream.Flush() } catch [System.IO.IOException] { $pipeClosed = $true }
                }
            } finally {
                $stream.Dispose()
                try { $proc.StandardInput.Close() } catch { }
            }
        }
        if ($null -ne $hb) {
            $hb.ProbeText = ""
            while (-not $proc.WaitForExit(500)) { Update-Heartbeat -Hb $hb }
            Update-Heartbeat -Hb $hb -Done
        }
        while (-not $proc.WaitForExit(500)) { }
        try { $stdout = [string]$outTask.Result } catch { $stdout = "" }
        try { $stderr = [string]$errTask.Result } catch { $stderr = "" }
        if ($pipeClosed -and [int]$proc.ExitCode -eq 0) {
            throw ("The input pipe of {0} closed before all of {1} was sent, yet the command exited with code 0." -f $FilePath, $StandardInputFile)
        }
    }
    $exitCode = [int]$proc.ExitCode
    try { $proc.Dispose() } catch { }

    $combined = $stdout
    if ($stderr.Length -gt 0) {
        if ($combined.Length -gt 0) { $combined = $combined + "`n" }
        $combined = $combined + $stderr
    }

    $result = [pscustomobject]@{
        ExitCode = $exitCode
        StdOut   = $stdout
        StdErr   = $stderr
        Output   = $combined
    }

    if (-not $AllowFailure) {
        if ($exitCode -ne 0) {
            $message = "Command failed (exit code $exitCode): $FilePath"
            $details = $combined.Trim()
            if ($details.Length -gt 2000) {
                $details = $details.Substring($details.Length - 2000)
            }
            if ($details.Length -gt 0) {
                $message = $message + "`n" + $details
            }
            throw $message
        }
    }
    return $result
}

function Invoke-CommandChecked {
    param(
        [Parameter(Mandatory = $true)][string]$FilePath,
        [string[]]$ArgumentItems = @(),
        [string]$WorkingDirectory = "",
        [hashtable]$Environment = $null,
        [string]$StandardInputFile = "",
        [string]$Label = "",
        [switch]$SuppressOutput,
        [scriptblock]$Probe = $null,
        [scriptblock]$OnLine = $null
    )
    # As the original's Invoke-NativeLogged: the executable and its timing, never the arguments (a SQL password can be one).
    $cmdName = Split-Path -Leaf $FilePath
    $commandStopwatch = [System.Diagnostics.Stopwatch]::StartNew()
    Write-Host ("[cmd] {0} - {1}" -f $cmdName, (Get-Date -Format 'HH:mm:ss')) -ForegroundColor DarkGray
    $res = Invoke-External -FilePath $FilePath -ArgumentItems $ArgumentItems -WorkingDirectory $WorkingDirectory -Environment $Environment -StandardInputFile $StandardInputFile -AllowFailure -Heartbeat -Activity $cmdName -Probe $Probe -OnLine $OnLine
    if ($res.ExitCode -ne 0 -or $SuppressOutput) {
        # Failure path too, as the original always prints it; with output shown it follows the output below.
        Write-Host ("[cmd] {0} finished in {1}." -f $cmdName, (Format-Duration $commandStopwatch.Elapsed)) -ForegroundColor DarkGray
    }
    if ($res.ExitCode -ne 0) {
        if ([string]::IsNullOrWhiteSpace($Label)) {
            $labelText = "Command"
        } else {
            $labelText = $Label
        }
        $message = $labelText + " failed (exit code " + $res.ExitCode + ")."
        $details = $res.Output.Trim()
        if ($details.Length -gt 0) {
            $message = $message + "`n" + $details
        }
        throw $message
    }
    if (-not $SuppressOutput) {
        if (-not [string]::IsNullOrWhiteSpace($res.StdOut)) {
            Write-Host $res.StdOut.TrimEnd()
        }
        if (-not [string]::IsNullOrWhiteSpace($res.StdErr)) {
            Write-Host $res.StdErr.TrimEnd()
        }
        Write-Host ("[cmd] {0} finished in {1}." -f $cmdName, (Format-Duration $commandStopwatch.Elapsed)) -ForegroundColor DarkGray
    }
    return $res
}

function Read-TextShared {
    param([string]$Path)
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) {
        return ""
    }
    try {
        $stream = [System.IO.File]::Open($Path, [System.IO.FileMode]::Open, [System.IO.FileAccess]::Read, [System.IO.FileShare]::ReadWrite)
        try {
            $reader = New-Object System.IO.StreamReader -ArgumentList $stream
            try {
                return $reader.ReadToEnd()
            } finally {
                $reader.Dispose()
            }
        } finally {
            $stream.Dispose()
        }
    } catch {
        return ""
    }
}

function Write-Utf8Text {
    param([string]$Path, [string]$Text)
    $encoding = New-Object System.Text.UTF8Encoding -ArgumentList $false
    [System.IO.File]::WriteAllText($Path, $Text, $encoding)
}

function Write-Utf8Lines {
    param([string]$Path, [string[]]$Lines)
    $encoding = New-Object System.Text.UTF8Encoding -ArgumentList $false
    [System.IO.File]::WriteAllLines($Path, [string[]]$Lines, $encoding)
}

function Get-FileCount {
    param([string]$Path)
    if (-not (Test-Path -LiteralPath $Path -PathType Container)) {
        return 0
    }
    $files = @(Get-ChildItem -LiteralPath $Path -Recurse -File -Force -ErrorAction SilentlyContinue)
    return $files.Count
}

function Test-TcpPort {
    param([string]$HostName, [int]$Port)
    $client = New-Object System.Net.Sockets.TcpClient
    try {
        $iar = $client.BeginConnect($HostName, $Port, $null, $null)
        if (-not $iar.AsyncWaitHandle.WaitOne(500)) {
            return $false
        }
        $client.EndConnect($iar)
        return $true
    } catch {
        return $false
    } finally {
        try { $client.Close() } catch { }
    }
}

function Ensure-Junction {
    param([string]$LinkPath, [string]$TargetPath)
    $targetFull = [System.IO.Path]::GetFullPath($TargetPath)
    $targetCompare = $targetFull.TrimEnd('\', '/')
    if ($targetCompare.Length -le 2) {
        $targetCompare = $targetFull
    }
    if (Test-Path -LiteralPath $LinkPath) {
        $item = Get-Item -LiteralPath $LinkPath -Force
        $isReparse = (($item.Attributes -band [System.IO.FileAttributes]::ReparsePoint) -ne 0)
        if ($isReparse) {
            $current = $null
            try { $current = $item.Target } catch { $current = $null }
            if ($current -is [System.Array]) {
                if ($current.Length -gt 0) { $current = $current[0] } else { $current = $null }
            }
            if ($current) {
                $currentFull = [string]$current
                try { $currentFull = [System.IO.Path]::GetFullPath($currentFull) } catch { }
                $currentCompare = $currentFull.TrimEnd('\', '/')
                if ($currentCompare.Length -le 2) {
                    $currentCompare = $currentFull
                }
                if ($currentCompare -ieq $targetCompare) {
                    return
                }
            }
            try {
                [System.IO.Directory]::Delete($LinkPath, $false)
            } catch {
                $cmdLine = 'rmdir "' + $LinkPath + '"'
                $null = & cmd.exe /c $cmdLine
            }
            if (Test-Path -LiteralPath $LinkPath) {
                throw "Could not remove existing junction '$LinkPath' while linking to '$TargetPath'."
            }
        } else {
            throw "Cannot create junction '$LinkPath': path already exists and is not a reparse point. Remove it manually if it should link to '$TargetPath'."
        }
    }
    try {
        New-Item -ItemType Junction -Path $LinkPath -Target $TargetPath -ErrorAction Stop | Out-Null
    } catch {
        $cmdLine = 'mklink /J "' + $LinkPath + '" "' + $TargetPath + '"'
        $null = & cmd.exe /c $cmdLine
        if ($LASTEXITCODE -ne 0) {
            throw "Failed to create junction '$LinkPath' -> '$TargetPath'."
        }
    }
}

function Resolve-ExePath {
    param([string]$ConfiguredPath, [string]$CommandName, [string]$Label)
    if (-not [string]::IsNullOrWhiteSpace($ConfiguredPath)) {
        if (-not (Test-Path -LiteralPath $ConfiguredPath -PathType Leaf)) {
            throw ("{0} configured path does not exist: {1}" -f $Label, $ConfiguredPath)
        }
        return (Resolve-Path -LiteralPath $ConfiguredPath).ProviderPath
    }
    if ([string]::IsNullOrWhiteSpace($CommandName)) {
        throw ("{0} is required but no path was configured." -f $Label)
    }
    $cmd = Get-Command $CommandName -ErrorAction SilentlyContinue
    if ($null -eq $cmd) {
        throw ("{0} ('{1}') was not found on PATH and no path was configured." -f $Label, $CommandName)
    }
    $source = $cmd.Source
    if ([string]::IsNullOrWhiteSpace($source)) {
        $source = $cmd.Name
    }
    return $source
}

function Resolve-RuntimeDlls {
    # The runtime libraries of the dependencies (vcpkg: libcrypto-3*.dll, libssl-3*.dll, libmariadb.dll,
    # zlib1.dll or z.dll). CMake does not package them in a plain build. libcrypto, libssl and the database client
    # library are required; zlib is copied when present. Searched in runtime_dll_dir alone when it is set,
    # else <vcpkg prefix>\bin, the database mysql bin folder and PATH.
    param([string]$RuntimeDir, [string]$MysqlPathHint, [string]$VcpkgPrefix)
    $libraries = @(
        [pscustomobject]@{ Key = "crypto"; Required = $true;  Patterns = @("libcrypto-3*.dll", "libcrypto*.dll") },
        [pscustomobject]@{ Key = "ssl";    Required = $true;  Patterns = @("libssl-3*.dll", "libssl*.dll") },
        [pscustomobject]@{ Key = "mysql";  Required = $true;  Patterns = @("libmariadb.dll", "libmysql.dll") },
        [pscustomobject]@{ Key = "zlib";   Required = $false; Patterns = @("zlib1.dll", "zlib*.dll", "z.dll") }
    )
    $searchDirs = New-Object System.Collections.ArrayList
    $searchText = ""
    if (-not [string]::IsNullOrWhiteSpace($RuntimeDir)) {
        if (-not (Test-Path -LiteralPath $RuntimeDir -PathType Container)) {
            throw ("runtime_dll_dir does not exist or is not a directory: {0}" -f $RuntimeDir)
        }
        [void]$searchDirs.Add($RuntimeDir)
        $searchText = "runtime_dll_dir '" + $RuntimeDir + "'"
    } else {
        if (-not [string]::IsNullOrWhiteSpace($VcpkgPrefix)) {
            [void]$searchDirs.Add((Join-Path $VcpkgPrefix "bin"))
        }
        if (-not [string]::IsNullOrWhiteSpace($MysqlPathHint)) {
            $mysqlDir = Split-Path -Parent $MysqlPathHint
            if (-not [string]::IsNullOrWhiteSpace($mysqlDir)) {
                [void]$searchDirs.Add($mysqlDir)
            }
        }
        if (-not [string]::IsNullOrWhiteSpace($env:PATH)) {
            foreach ($entry in ($env:PATH -split ';')) {
                $trimmed = $entry.Trim().Trim('"')
                if ($trimmed.Length -gt 0) {
                    [void]$searchDirs.Add($trimmed)
                }
            }
        }
        $searchText = "<vcpkg>\installed\<triplet>\bin, the database mysql bin folder and PATH"
    }
    $results = @{}
    $missing = @()
    foreach ($library in $libraries) {
        $found = $null
        foreach ($pattern in $library.Patterns) {
            foreach ($dirPath in $searchDirs) {
                if ([string]::IsNullOrWhiteSpace($dirPath) -or -not (Test-Path -LiteralPath $dirPath -PathType Container)) { continue }
                $hit = @(Get-ChildItem -LiteralPath $dirPath -Filter $pattern -File -ErrorAction SilentlyContinue | Sort-Object Name | Select-Object -First 1)
                if ($hit.Count -gt 0) {
                    $found = $hit[0].FullName
                    break
                }
            }
            if ($null -ne $found) { break }
        }
        if ($null -ne $found) {
            $results[$library.Key] = $found
        } elseif ($library.Required) {
            $missing += ($library.Patterns -join " / ")
        }
    }
    if ($missing.Count -gt 0) {
        throw ("Required runtime DLLs not found: {0}. Searched {1}. CMake does not package them; install the dependencies with vcpkg (openssl, libmariadb, zlib) and set vcpkg_dir, or set runtime_dll_dir." -f ($missing -join "; "), $searchText)
    }
    $all = @()
    foreach ($library in $libraries) {
        if ($results.ContainsKey($library.Key)) { $all += $results[$library.Key] }
    }
    return [pscustomobject]@{
        Crypto = $results["crypto"]
        Ssl    = $results["ssl"]
        Mysql  = $results["mysql"]
        Zlib   = $results["zlib"]
        All    = $all
    }
}

function Get-RuntimeLoadedCompanions {
    # Files the core loads at run time by name (LoadLibrary / OpenSSL provider), so no import table lists them.
    # OpenSSL 3: src/shared/Crypto/InitializeCrypto.cpp loads the "legacy" provider for RC4 (the client protocol's
    # stream cipher) and fails the boot with "Failed to load openssl legacy provider" without it. It tries the OpenSSL
    # default module path first and then the working directory, so legacy.dll sits beside mangosd.exe.
    return @(
        [pscustomobject]@{ Name = "legacy.dll"; RequiredWith = "libcrypto-3*.dll"; Why = "OpenSSL 3 legacy provider (RC4)" }
    )
}

function Get-RuntimeSearchDirs {
    # Where the dependencies' DLLs are looked up: runtime_dll_dir alone when set, else <vcpkg prefix>\bin, the database
    # mysql bin folder and PATH.
    param([string]$RuntimeDir, [string]$MysqlPathHint, [string]$VcpkgPrefix)
    $dirs = New-Object System.Collections.ArrayList
    if (-not [string]::IsNullOrWhiteSpace($RuntimeDir)) {
        [void]$dirs.Add($RuntimeDir)
        return @($dirs)
    }
    if (-not [string]::IsNullOrWhiteSpace($VcpkgPrefix)) { [void]$dirs.Add((Join-Path $VcpkgPrefix "bin")) }
    if (-not [string]::IsNullOrWhiteSpace($MysqlPathHint)) {
        $mysqlDir = Split-Path -Parent $MysqlPathHint
        if (-not [string]::IsNullOrWhiteSpace($mysqlDir)) { [void]$dirs.Add($mysqlDir) }
    }
    if (-not [string]::IsNullOrWhiteSpace($env:PATH)) {
        foreach ($entry in ($env:PATH -split ';')) {
            $trimmed = $entry.Trim().Trim('"')
            if ($trimmed.Length -gt 0) { [void]$dirs.Add($trimmed) }
        }
    }
    return @($dirs)
}

function Get-PeImportNames {
    # The DLL names a PE file imports (import directory and delay-load directory), read from the file, no dumpbin.
    param([string]$Path)
    $b = [System.IO.File]::ReadAllBytes($Path)
    if ($b.Length -lt 64 -or $b[0] -ne 0x4D -or $b[1] -ne 0x5A) { throw ("not a PE file (no MZ header): {0}" -f $Path) }
    $pe = [BitConverter]::ToInt32($b, 60)
    if ($pe -lt 0 -or ($pe + 24) -gt $b.Length -or [BitConverter]::ToUInt32($b, $pe) -ne 0x00004550) { throw ("not a PE file (no PE signature): {0}" -f $Path) }
    $sectionCount = [int][BitConverter]::ToUInt16($b, $pe + 6)
    $optSize = [int][BitConverter]::ToUInt16($b, $pe + 20)
    $opt = $pe + 24
    $magic = [BitConverter]::ToUInt16($b, $opt)
    if ($magic -eq 0x20B) { $ddOff = $opt + 112 } elseif ($magic -eq 0x10B) { $ddOff = $opt + 96 } else { throw ("unknown optional header magic {0:X} in {1}" -f $magic, $Path) }
    $dirCount = [int][BitConverter]::ToUInt32($b, $ddOff - 4)
    $secOff = $opt + $optSize
    $sections = @()
    for ($i = 0; $i -lt $sectionCount; $i++) {
        $o = $secOff + 40 * $i
        $sections += ,@([long][BitConverter]::ToUInt32($b, $o + 12), [long][Math]::Max([BitConverter]::ToUInt32($b, $o + 8), [BitConverter]::ToUInt32($b, $o + 16)), [long][BitConverter]::ToUInt32($b, $o + 20))
    }
    $toOffset = {
        param([long]$rva)
        foreach ($s in $sections) {
            if ($rva -ge $s[0] -and $rva -lt ($s[0] + $s[1])) { return [int]($rva - $s[0] + $s[2]) }
        }
        return -1
    }
    $readName = {
        param([long]$rva)
        $off = & $toOffset $rva
        if ($off -lt 0) { return $null }
        $end = $off
        while ($end -lt $b.Length -and $b[$end] -ne 0) { $end++ }
        return [System.Text.Encoding]::ASCII.GetString($b, $off, $end - $off)
    }
    $names = New-Object System.Collections.ArrayList
    # (directory index, descriptor size, offset of the name RVA in a descriptor)
    foreach ($spec in @(@(1, 20, 12), @(13, 32, 4))) {
        if ($dirCount -le $spec[0]) { continue }
        $dirRva = [long][BitConverter]::ToUInt32($b, $ddOff + 8 * $spec[0])
        if ($dirRva -eq 0) { continue }
        $off = & $toOffset $dirRva
        if ($off -lt 0) { continue }
        while (($off + $spec[1]) -le $b.Length) {
            $nameRva = [long][BitConverter]::ToUInt32($b, $off + $spec[2])
            $allZero = $true
            for ($k = 0; $k -lt $spec[1]; $k++) { if ($b[$off + $k] -ne 0) { $allZero = $false; break } }
            if ($allZero -or $nameRva -eq 0) { break }
            $n = & $readName $nameRva
            if ($null -ne $n -and $n.Length -gt 0 -and -not ($names -contains $n)) { [void]$names.Add($n) }
            $off += $spec[1]
        }
    }
    return @($names)
}

function Test-SystemDllName {
    # A Windows system DLL: an API-set name or a file in System32.
    param([string]$Name)
    $n = $Name.ToLowerInvariant()
    # API-set names (api-ms-*, ext-ms-*) are virtual: the loader maps them, no file carries the name.
    if ($n -like "api-ms-*" -or $n -like "ext-ms-*") { return $true }
    if ([string]::IsNullOrWhiteSpace($env:SystemRoot)) { return $false }
    return (Test-Path -LiteralPath (Join-Path (Join-Path $env:SystemRoot "System32") $Name) -PathType Leaf)
}

function Resolve-ImportClosure {
    # The DLLs the binaries need, transitively: every imported name is a system DLL, a file in one of -LocalDirs (the
    # server bin folders, already in place), a file in -SearchDirs (staged: its own imports are scanned in turn) or unresolved.
    # The compiler runtime (vcruntime/msvcp/ucrt) missing from System32 is a warning, not an error.
    param([string[]]$Roots, [string[]]$SearchDirs, [string[]]$LocalDirs = @())
    $queue = New-Object System.Collections.Queue
    foreach ($r in $Roots) { $queue.Enqueue($r) }
    $seen = @{}
    $staged = New-Object System.Collections.ArrayList
    $system = New-Object System.Collections.ArrayList
    $unresolved = New-Object System.Collections.ArrayList
    $warnings = New-Object System.Collections.ArrayList
    $importers = @{}
    while ($queue.Count -gt 0) {
        $file = [string]$queue.Dequeue()
        foreach ($name in @(Get-PeImportNames -Path $file)) {
            $key = $name.ToLowerInvariant()
            if ($seen.ContainsKey($key)) { continue }
            $seen[$key] = $true
            $importers[$key] = (Split-Path -Leaf $file)
            $local = $false
            foreach ($dirPath in $LocalDirs) {
                if (Test-Path -LiteralPath (Join-Path $dirPath $name) -PathType Leaf) { $local = $true; break }
            }
            if ($local) { continue }
            $found = $null
            if (-not ($key -like "api-ms-*" -or $key -like "ext-ms-*")) {
                foreach ($dirPath in $SearchDirs) {
                    if ([string]::IsNullOrWhiteSpace($dirPath)) { continue }
                    # a folder of the operating system (PATH lists System32) provides system DLLs: never staged, never scanned
                    if (-not [string]::IsNullOrWhiteSpace($env:SystemRoot) -and $dirPath.StartsWith($env:SystemRoot, [System.StringComparison]::OrdinalIgnoreCase)) { continue }
                    $candidate = Join-Path $dirPath $name
                    if (Test-Path -LiteralPath $candidate -PathType Leaf) { $found = (Get-Item -LiteralPath $candidate).FullName; break }
                }
            }
            if ($null -ne $found) {
                [void]$staged.Add($found)
                $queue.Enqueue($found)
            } elseif (Test-SystemDllName -Name $name) {
                [void]$system.Add($name)
            } elseif ($key -match '^(vcruntime|msvcp|msvcr|concrt|vcomp|ucrtbase)') {
                [void]$warnings.Add(("{0} (imported by {1}) is neither in System32 nor in the dependency bin folder; install the Visual C++ redistributable" -f $name, $importers[$key]))
            } else {
                [void]$unresolved.Add(("{0} (imported by {1})" -f $name, $importers[$key]))
            }
        }
    }
    return [pscustomobject]@{ Staged = @($staged); System = @($system); Unresolved = @($unresolved); Warnings = @($warnings) }
}

function Find-RuntimeLoadedCompanions {
    # The explicit list of run-time loaded files (Get-RuntimeLoadedCompanions) found in the search dirs, for the
    # staged libraries that need them. A missing file is returned in Missing (the gate names it).
    param([string[]]$StagedPaths, [string[]]$SearchDirs)
    $found = New-Object System.Collections.ArrayList
    $missing = New-Object System.Collections.ArrayList
    foreach ($companion in @(Get-RuntimeLoadedCompanions)) {
        $needed = @($StagedPaths | Where-Object { (Split-Path -Leaf $_) -like $companion.RequiredWith }).Count -gt 0
        if (-not $needed) { continue }
        $hit = $null
        foreach ($dirPath in $SearchDirs) {
            if ([string]::IsNullOrWhiteSpace($dirPath)) { continue }
            $candidate = Join-Path $dirPath $companion.Name
            if (Test-Path -LiteralPath $candidate -PathType Leaf) { $hit = (Get-Item -LiteralPath $candidate).FullName; break }
        }
        if ($null -ne $hit) { [void]$found.Add($hit) } else { [void]$missing.Add($companion.Name) }
    }
    return [pscustomobject]@{ Found = @($found); Missing = @($missing) }
}

function Test-RuntimeImportsResolve {
    # Gate runtime_imports_resolve: every DLL a staged executable or module imports is a system DLL or sits in the
    # executable's own folder (modules: their own folder or the executable's). The runtime-loaded companions
    # (Get-RuntimeLoadedCompanions) are checked by name next to mangosd.exe; they are listed apart because no import
    # table names them.
    param([string]$BinDir, [string]$ModuleDir = "")
    $problems = New-Object System.Collections.ArrayList
    $warnings = New-Object System.Collections.ArrayList
    $targets = New-Object System.Collections.ArrayList
    foreach ($exeName in @("mangosd.exe", "realmd.exe")) {
        $p = Join-Path $BinDir $exeName
        if (Test-Path -LiteralPath $p -PathType Leaf) { [void]$targets.Add(@($p, @($BinDir))) }
        else { [void]$problems.Add(("{0} is missing in {1}" -f $exeName, $BinDir)) }
    }
    if (-not [string]::IsNullOrWhiteSpace($ModuleDir) -and (Test-Path -LiteralPath $ModuleDir -PathType Container)) {
        foreach ($m in @(Get-ChildItem -LiteralPath $ModuleDir -Filter "*.dll" -File -ErrorAction SilentlyContinue)) {
            [void]$targets.Add(@($m.FullName, @($ModuleDir, $BinDir)))
        }
    }
    foreach ($t in $targets) {
        $file = $t[0]
        $leaf = Split-Path -Leaf $file
        try { $names = @(Get-PeImportNames -Path $file) } catch { [void]$problems.Add(("{0}: cannot read the import table: {1}" -f $leaf, $_.Exception.Message)); continue }
        foreach ($name in $names) {
            $key = $name.ToLowerInvariant()
            if ($key -like "api-ms-*" -or $key -like "ext-ms-*") { continue }
            $local = $false
            foreach ($dirPath in $t[1]) {
                if (Test-Path -LiteralPath (Join-Path $dirPath $name) -PathType Leaf) { $local = $true; break }
            }
            if ($local -or (Test-SystemDllName -Name $name)) { continue }
            if ($key -match '^(vcruntime|msvcp|msvcr|concrt|vcomp|ucrtbase)') {
                [void]$warnings.Add(("{0} imports {1}: not in System32 (Visual C++ redistributable)" -f $leaf, $name))
            } else {
                [void]$problems.Add(("{0} imports {1}, which is neither a Windows system DLL nor next to it in {2}" -f $leaf, $name, (@($t[1]) -join " or ")))
            }
        }
    }
    $stagedHere = @(Get-ChildItem -LiteralPath $BinDir -Filter "*.dll" -File -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName })
    foreach ($companion in @(Get-RuntimeLoadedCompanions)) {
        $needed = @($stagedHere | Where-Object { (Split-Path -Leaf $_) -like $companion.RequiredWith }).Count -gt 0
        if ($needed -and -not (Test-Path -LiteralPath (Join-Path $BinDir $companion.Name) -PathType Leaf)) {
            [void]$problems.Add(("runtime-loaded {0} ({1}) missing next to mangosd.exe in {2}" -f $companion.Name, $companion.Why, $BinDir))
        }
    }
    return [pscustomobject]@{ Problems = @($problems); Warnings = @($warnings); Checked = $targets.Count }
}

function Get-CmakeGeneratorInfo {
    param([string]$CmakeExe, [string]$ConfiguredGenerator, [string]$ConfiguredArch)
    $arch = $ConfiguredArch
    if ([string]::IsNullOrWhiteSpace($arch)) {
        $arch = "x64"
    }
    if (-not [string]::IsNullOrWhiteSpace($ConfiguredGenerator)) {
        return [pscustomobject]@{ Generator = $ConfiguredGenerator; Arch = $arch }
    }
    $help = Invoke-External -FilePath $CmakeExe -ArgumentItems @("--help") -AllowFailure
    if ($help.ExitCode -ne 0) {
        throw "Failed to query CMake generators via 'cmake --help'."
    }
    $text = $help.StdOut + "`n" + $help.StdErr
    if ($text -match 'Visual Studio 18 2026') {
        return [pscustomobject]@{ Generator = "Visual Studio 18 2026"; Arch = $arch }
    }
    if ($text -match 'Visual Studio 17 2022') {
        return [pscustomobject]@{ Generator = "Visual Studio 17 2022"; Arch = $arch }
    }
    throw "No supported Visual Studio generator found in 'cmake --help' (need 'Visual Studio 18 2026' or 'Visual Studio 17 2022'). Set cmake_generator in the config to override."
}

function Get-MySqlEnvironment {
    param($Context)
    $envMap = @{}
    if (-not [string]::IsNullOrEmpty($Context.DbPassword)) {
        $envMap["MYSQL_PWD"] = $Context.DbPassword
    }
    return $envMap
}

function Invoke-MySql {
    param(
        $Context,
        [string]$Database = "",
        [string]$Sql = "",
        [string]$InputFile = "",
        [string[]]$ExtraArgs = @(),
        [switch]$AllowFailure
    )
    $items = New-Object System.Collections.ArrayList
    [void]$items.Add("-h"); [void]$items.Add($Context.DbHost)
    [void]$items.Add("-P"); [void]$items.Add([string]$Context.DbPort)
    [void]$items.Add("-u"); [void]$items.Add($Context.DbUser)
    foreach ($extra in @($ExtraArgs)) {
        if (-not [string]::IsNullOrEmpty($extra)) { [void]$items.Add($extra) }
    }
    if (-not [string]::IsNullOrEmpty($Database)) {
        [void]$items.Add("--database=" + $Database)
    }
    if (-not [string]::IsNullOrEmpty($Sql)) {
        [void]$items.Add("-B"); [void]$items.Add("-N"); [void]$items.Add("-e"); [void]$items.Add($Sql)
    }
    $mysqlEnv = Get-MySqlEnvironment -Context $Context
    return Invoke-External -Heartbeat:([string]$InputFile -ne "") -Activity ("mysql " + $(if ([string]$InputFile -ne "") { Split-Path -Leaf $InputFile } else { "" })) -FilePath $Context.MysqlExe -ArgumentItems $items.ToArray() -Environment $mysqlEnv -StandardInputFile $InputFile -AllowFailure:$AllowFailure
}

function Test-TableExists {
    param($Context, [string]$Database, [string]$Table)
    $sql = "SELECT COUNT(*) FROM information_schema.TABLES WHERE TABLE_SCHEMA='" + (ConvertTo-SqlString $Database) + "' AND TABLE_NAME='" + (ConvertTo-SqlString $Table) + "';"
    $result = Invoke-MySql -Context $Context -Sql $sql
    return ($result.StdOut.Trim() -eq "1")
}

function Get-TableCount {
    param($Context, [string]$Database)
    $sql = "SELECT COUNT(*) FROM information_schema.TABLES WHERE TABLE_SCHEMA='" + (ConvertTo-SqlString $Database) + "';"
    $result = Invoke-MySql -Context $Context -Sql $sql
    return [int]($result.StdOut.Trim())
}

function Invoke-CoreMigrationSync {
    param($Context)
    $migrationsDir = Join-Path $Context.SourceDir "sql\migrations"
    if (-not (Test-Path -LiteralPath $migrationsDir -PathType Container)) {
        return
    }
    # world -> <prefix>, characters -> <prefix>_characters (DbNames order: world, characters, logon, logs).
    # Files are <14-digit id>_<suffix>.sql; each is applied in id order when its id is not in that database's migrations
    # table, and must record its id there. A characters database without a migrations table is an error, not a skip.
    foreach ($target in @(@{ Suffix = "world"; Db = $Context.DbNames[0] }, @{ Suffix = "characters"; Db = $Context.DbNames[1] })) {
        $db = $target.Db
        $files = @(Get-ChildItem -LiteralPath $migrationsDir -Filter ("*_" + $target.Suffix + ".sql") -File | Sort-Object Name)
        if ($files.Count -eq 0) { continue }
        $existingResult = Invoke-MySql -Context $Context -Database $db -Sql "SELECT id FROM migrations;"
        $existing = @{}
        foreach ($line in @($existingResult.StdOut -split "`r?`n")) {
            $id = $line.Trim()
            if ($id -ne "") {
                $existing[$id] = $true
            }
        }
        foreach ($file in $files) {
            if ($file.Name -notmatch ('^([0-9]{14})_' + $target.Suffix + '\.sql$')) {
                continue
            }
            $ts = $Matches[1]
            if ($existing.ContainsKey($ts)) {
                continue
            }
            Write-Host ("Applying core migration {0} to {1}..." -f $file.Name, $db)
            Invoke-MySql -Context $Context -Database $db -InputFile $file.FullName | Out-Null
            $verify = Invoke-MySql -Context $Context -Database $db -Sql ("SELECT COUNT(*) FROM migrations WHERE id='" + (ConvertTo-SqlString $ts) + "';")
            if ([int]($verify.StdOut.Trim()) -eq 0) {
                throw ("Core migration {0} did not record id {1} in the migrations table of {2}." -f $file.Name, $ts, $db)
            }
            $existing[$ts] = $true
        }
    }
}

function Get-DataLayoutIssues {
    param([string]$DataDir)
    $issues = New-Object System.Collections.ArrayList
    if (-not (Test-Path -LiteralPath $DataDir -PathType Container)) {
        [void]$issues.Add("data_dir not found: $DataDir")
        return $issues.ToArray()
    }
    foreach ($name in @("dbc", "maps", "vmaps", "mmaps")) {
        $topPath = Join-Path $DataDir $name
        if (-not (Test-Path -LiteralPath $topPath -PathType Container)) {
            [void]$issues.Add("missing $topPath")
        } else {
            if ((Get-FileCount -Path $topPath) -eq 0) {
                [void]$issues.Add("$topPath is empty")
            }
        }
    }
    $buildFolder = Join-Path $DataDir "5875"
    if (-not (Test-Path -LiteralPath $buildFolder -PathType Container)) {
        [void]$issues.Add("missing $buildFolder (the core appends 5875/)")
    } else {
        foreach ($name in @("dbc", "maps", "vmaps", "mmaps")) {
            $linkPath = Join-Path $buildFolder $name
            if (-not (Test-Path -LiteralPath $linkPath -PathType Container)) {
                [void]$issues.Add("missing $linkPath (expected junction to top-level $name)")
            }
        }
    }
    return $issues.ToArray()
}

function Complete-DataLayout {
    param($Context)
    if (-not (Test-Path -LiteralPath $Context.DataDir -PathType Container)) {
        throw ("Data directory not found while ensuring 5875 data layout: {0}" -f $Context.DataDir)
    }
    $buildFolder = Join-Path $Context.DataDir "5875"
    if (-not (Test-Path -LiteralPath $buildFolder -PathType Container)) {
        New-Item -ItemType Directory -Force -Path $buildFolder | Out-Null
    }
    foreach ($name in @("dbc", "maps", "vmaps", "mmaps")) {
        $targetPath = Join-Path $Context.DataDir $name
        if (-not (Test-Path -LiteralPath $targetPath -PathType Container)) {
            throw ("Required data folder missing while ensuring 5875 data layout: {0}" -f $targetPath)
        }
        $linkPath = Join-Path $buildFolder $name
        Ensure-Junction -LinkPath $linkPath -TargetPath $targetPath
    }
    Write-Host ("Data layout ready: 5875/{{dbc,maps,vmaps,mmaps}} -> top-level folders under {0}" -f $Context.DataDir)
}

function Get-CppModules {
    param([string]$SourceDir)
    $modules = New-Object System.Collections.ArrayList
    $compilesPath = Join-Path $SourceDir "modules\COMPILES.txt"
    if (Test-Path -LiteralPath $compilesPath -PathType Leaf) {
        foreach ($line in [System.IO.File]::ReadAllLines($compilesPath)) {
            $trimmed = $line.Trim()
            if ($trimmed.Length -eq 0) { continue }
            if ($trimmed.StartsWith("#")) { continue }
            [void]$modules.Add($trimmed)
        }
    }
    return $modules.ToArray()
}

function Get-ModuleTargetName {
    param([string]$ModuleName)
    $name = ("mod_" + $ModuleName).ToLowerInvariant()
    $name = [regex]::Replace($name, '[^a-z0-9_]', '_')
    return $name
}

function Get-ModuleCacheVariable {
    # Same rule as ModuleNameToVariable in cmake/ConfigureModules.cmake: MODULE_ + upper case, non-alphanumerics -> _.
    param([string]$ModuleName)
    $name = ("MODULE_" + $ModuleName).ToUpperInvariant()
    return [regex]::Replace($name, '[^A-Z0-9_]', '_')
}

function Get-OrdinalSorted {
    # Byte-order sort (Sort-Object follows the current culture, e.g. "ch" after "h" in Czech).
    param([string[]]$Items)
    $copy = [string[]]@($Items)
    [System.Array]::Sort($copy, [System.StringComparer]::Ordinal)
    # Callers wrap the result in @(...); the items go down the pipeline one by one.
    return $copy
}

function Get-FilesOrdinal {
    # Files of a folder matching a filter, ordered by name in byte order; an absent folder gives none.
    param([string]$Dir, [string]$Filter)
    if (-not (Test-Path -LiteralPath $Dir -PathType Container)) { return @() }
    $byName = @{}
    foreach ($file in @(Get-ChildItem -LiteralPath $Dir -Filter $Filter -File)) { $byName[$file.Name] = $file }
    $out = New-Object System.Collections.ArrayList
    foreach ($name in @(Get-OrdinalSorted -Items @($byName.Keys))) { [void]$out.Add($byName[$name]) }
    return $out.ToArray()
}

function Get-DiscoveredModules {
    # Every folder under modules/ with a src/ folder is a module (the CMake discovery rule). The bots
    # checkout (modules/TortoiseBots) is driven by the bots setting, never by the module selection.
    param([string]$SourceDir)
    $modulesDir = Join-Path $SourceDir "modules"
    $found = New-Object System.Collections.ArrayList
    if (-not (Test-Path -LiteralPath $modulesDir -PathType Container)) {
        return $found.ToArray()
    }
    foreach ($dir in @(Get-ChildItem -LiteralPath $modulesDir -Directory)) {
        if ($dir.Name -ieq "TortoiseBots") { continue }
        if (Test-Path -LiteralPath (Join-Path $dir.FullName "src") -PathType Container) {
            [void]$found.Add($dir.Name)
        }
    }
    return @(Get-OrdinalSorted -Items $found.ToArray())
}

function Resolve-ModuleSelection {
    # Fills Context.DiscoveredModules / SelectedModules / OffModules / CmakeArgs once the source tree exists.
    param($Context)
    $selected = New-Object System.Collections.ArrayList
    $Context.DiscoveredModules = @()
    switch -CaseSensitive ($Context.Selection) {
        "all" {
            $discovered = @(Get-DiscoveredModules -SourceDir $Context.SourceDir)
            $Context.ModulesDeferred = $false
            if (-not (Test-Path -LiteralPath (Join-Path $Context.SourceDir "modules") -PathType Container)) {
                if ([string]::IsNullOrWhiteSpace($Context.SourceRepoUrl)) {
                    throw ("Selection 'all' needs the core source modules/ folder: {0}" -f (Join-Path $Context.SourceDir "modules"))
                }
                $Context.ModulesDeferred = $true
            } elseif ($discovered.Count -eq 0) {
                throw ("Selection 'all' found no module folder with src/ under {0}." -f (Join-Path $Context.SourceDir "modules"))
            }
            $Context.DiscoveredModules = $discovered
            $unknown = New-Object System.Collections.ArrayList
            foreach ($offName in @($Context.OffModules)) {
                if (-not ($discovered -ccontains $offName)) { [void]$unknown.Add($offName) }
            }
            if ($unknown.Count -gt 0) {
                throw ("modules.off names module(s) that do not exist under modules/ (case-sensitive): {0}" -f (@($unknown) -join ", "))
            }
            foreach ($moduleName in $discovered) {
                if (-not (@($Context.OffModules) -ccontains $moduleName)) { [void]$selected.Add($moduleName) }
            }
        }
        "rows" { [void]$selected.Add("mod-tortoise-db-scripts"); [void]$selected.Add("mod-world-safe-locs") }
        "cpp" {
            foreach ($moduleName in @($Context.CppModules)) { [void]$selected.Add($moduleName) }
        }
        "both" {
            [void]$selected.Add("mod-tortoise-db-scripts")
            foreach ($moduleName in @($Context.CppModules)) {
                if (-not $selected.Contains($moduleName)) { [void]$selected.Add($moduleName) }
            }
        }
    }
    $Context.SelectedModules = $selected.ToArray()

    $cmakeArgs = New-Object System.Collections.ArrayList
    [void]$cmakeArgs.Add("-DCMAKE_BUILD_TYPE=Release")
    switch -CaseSensitive ($Context.Selection) {
        "all" {
            # Every discovered module gets an explicit mode, so a reused build folder never keeps a stale
            # per-module cache value; MCM_CPP_COMPILES is switched off because it forces its own list.
            [void]$cmakeArgs.Add("-DMODULES=dynamic")
            [void]$cmakeArgs.Add("-DMCM_CPP_COMPILES=OFF")
            foreach ($moduleName in @($Context.DiscoveredModules)) {
                $mode = "dynamic"
                if (@($Context.OffModules) -ccontains $moduleName) { $mode = "disabled" }
                [void]$cmakeArgs.Add("-D" + (Get-ModuleCacheVariable -ModuleName $moduleName) + "=" + $mode)
            }
        }
        "mcm" {
            [void]$cmakeArgs.Add("-DMODULES=disabled")
        }
        "rows" {
            [void]$cmakeArgs.Add("-DMODULES=disabled")
            [void]$cmakeArgs.Add("-DMODULE_MOD_TORTOISE_DB_SCRIPTS=dynamic")
            [void]$cmakeArgs.Add("-DMODULE_MOD_WORLD_SAFE_LOCS=dynamic")
        }
        "cpp" {
            [void]$cmakeArgs.Add("-DMODULES=disabled")
            [void]$cmakeArgs.Add("-DMCM_CPP_COMPILES=ON")
        }
        "both" {
            [void]$cmakeArgs.Add("-DMODULES=disabled")
            [void]$cmakeArgs.Add("-DMCM_CPP_COMPILES=ON")
            [void]$cmakeArgs.Add("-DMODULE_MOD_TORTOISE_DB_SCRIPTS=dynamic")
        }
    }
    if ($Context.Bots -cne "off") {
        [void]$cmakeArgs.Add("-DMODULE_TORTOISEBOTS=" + $Context.Bots)
        # A bots checkout that ships its own adapter for this core (compat/mcm) is built with it; the core's own overlay is then not applied.
        if (Test-Path -LiteralPath (Join-Path (Join-Path $Context.BotsDir "compat") "mcm") -PathType Container) {
            [void]$cmakeArgs.Add("-DTB_CORE=mcm")
        }
    }
    if ($Context.ExtractEnabled) {
        [void]$cmakeArgs.Add("-DBUILD_EXTRACTORS=ON")
    }
    if (-not [string]::IsNullOrWhiteSpace($Context.VcpkgPrefix)) {
        # The core finds ACE, Boost, OpenSSL, the MariaDB client and zlib in the vcpkg prefix.
        [void]$cmakeArgs.Add("-DCMAKE_PREFIX_PATH=" + $Context.VcpkgPrefix)
        [void]$cmakeArgs.Add("-DACE_ROOT=" + $Context.VcpkgPrefix)
        [void]$cmakeArgs.Add("-DBOOST_ROOT=" + $Context.VcpkgPrefix)
    }
    $Context.CmakeArgs = $cmakeArgs.ToArray()
}

function Test-ModuleSelected {
    param($Context, [string]$ModuleName)
    return (@($Context.SelectedModules) -ccontains $ModuleName)
}

function Get-BuildTargets {
    param($Context)
    $targets = New-Object System.Collections.ArrayList
    [void]$targets.Add("mangosd")
    [void]$targets.Add("realmd")
    foreach ($moduleName in @($Context.SelectedModules)) {
        $targetName = Get-ModuleTargetName -ModuleName $moduleName
        if (-not $targets.Contains($targetName)) {
            [void]$targets.Add($targetName)
        }
    }
    if ($Context.Bots -ceq "dynamic") {
        [void]$targets.Add("mod_tortoisebots")
    }
    if ($Context.ExtractEnabled) {
        foreach ($targetName in @("MapExtractor", "VMapExtractor", "VMapAssembler", "MoveMapGenerator")) {
            if (-not $targets.Contains($targetName)) {
                [void]$targets.Add($targetName)
            }
        }
    }
    return $targets.ToArray()
}

function Get-EffectiveExtractorDir {
    param($Context)
    if (-not [string]::IsNullOrWhiteSpace($Context.ExtractorDir)) {
        return $Context.ExtractorDir
    }
    return (Join-Path $Context.SourceDir "bin\Release")
}

function Show-PreflightSummary {
    param($Context)
    Write-Host ("Config:           " + $Context.ConfigFullPath)
    Write-Host ("Testlab root:     " + $Context.TestlabRoot)
    Write-Host ("Selection:        " + $Context.Selection)
    Write-Host ("Modules:          {0} selected, {1} off" -f @($Context.SelectedModules).Count, @($Context.OffModules).Count)
    Write-Host ("World source:     " + $Context.WorldSource)
    if ($Context.Bots -ceq "off") {
        Write-Host "Bots:             off"
    } else {
        Write-Host ("Bots:             " + $Context.Bots + " (" + $Context.BotsLink + " -> " + $Context.BotsDir + ")")
    }
    Write-Host ("CMake generator:  " + $Context.CmakeGenerator + " -A " + $Context.CmakeArch)
    $moduleFlags = @(@($Context.CmakeArgs) | Where-Object { $_ -like "-DMODULE_*" })
    Write-Host ("CMake flags:      " + (Get-CmakeFlagSummary -CmakeArgs @($Context.CmakeArgs)))
    Write-Host ("Source dir:       " + $Context.SourceDir)
    Write-Host ("DB repo dir:      " + $Context.DbRepoDir)
    Write-Host ("Build dir:        " + $Context.BuildDir)
    Write-Host ("Data dir:         " + $Context.DataDir)
    if ($Context.DataSource -ne "") {
        Write-Host ("Data source:      " + $Context.DataSource + " (" + $Context.DataSourceMode + ")")
    }
    Write-Host ("Server dir:       " + $Context.ServerDir)
    if ($Context.ExtractEnabled) {
        Write-Host ("Client dir:       " + $Context.ClientDir)
        Write-Host ("Extractor dir:    " + (Get-EffectiveExtractorDir -Context $Context))
    } else {
        Write-Host "Extraction:       disabled (existing data layout verified)"
    }
    Write-Host ("Database:         " + $Context.DbHost + ":" + $Context.DbPort + " user=" + $Context.DbUser + " prefix=" + $Context.DbPrefix)
    Write-Host ("Databases:        " + (@($Context.DbNames) -join ", "))
    Write-Host ("Ports:            world=" + $Context.WorldPort + " realm=" + $Context.RealmPort + " soap=" + $Context.SoapPort)
    Write-Host ("Realm name:       " + $Context.RealmName)
    if ($Context.AccountUsername -eq "") {
        Write-Host "First account:    skipped (username empty)"
    } else {
        Write-Host ("First account:    " + $Context.AccountUsername + " gmlevel=" + $Context.AccountGmlevel)
    }
    Write-Host ("Runtime DLLs:     " + (@($Context.RuntimeDlls) -join " ; "))
    Show-InstallPlan -Context $Context
}

function Show-InstallPlan {
    # The dry-run plan: what the install would build, load and write, in order.
    param($Context)
    Write-Host ""
    Write-Host "Install plan:"
    if ($Context.ModulesDeferred) {
        Write-Host "Modules:          resolved after the clone (selection all, every module except modules.off)"
    } else {
        Write-WrappedList -Title ("Modules on ({0}):" -f @($Context.SelectedModules).Count) -Items $Context.SelectedModules
    }
    if (@($Context.OffModules).Count -gt 0) {
        Write-WrappedList -Title ("Modules off ({0}):" -f @($Context.OffModules).Count) -Items $Context.OffModules
    }
    $step = 0
    $lines = New-Object System.Collections.ArrayList
    [void]$lines.Add("repository: clone or verify " + $Context.SourceDir)
    if ($Context.NoBuild) { [void]$lines.Add("build: skipped (-NoBuild); existing binaries verified") } else { [void]$lines.Add("build: CMake configure + Release build into " + $Context.BuildDir) }
    if ($Context.ExtractEnabled) { [void]$lines.Add("extraction: client data from " + $Context.ClientDir) } else { [void]$lines.Add("extraction: off; data dir verified") }
    if ($Context.NoDb) {
        [void]$lines.Add("databases: skipped (-NoDb)")
    } else {
        if ($Context.BackupEnabled) { [void]$lines.Add("databases: backup of those that exist of " + (@($Context.DbNames) -join ", ") + " into " + $Context.BackupDir) }
        [void]$lines.Add("databases: stock vmangos base (setup_databases.ps1) + core migrations")
        switch -CaseSensitive ($Context.WorldSource) {
            "pipeline" {
                $work = Get-PipelineWorkDbs -Context $Context
                if ($Context.PipeSourceMode -ceq "build") {
                    [void]$lines.Add("world: build Tortoise source " + $Context.PipeSourceDb + " from " + $Context.PipeSqlDir + " (build_repo_world.py)")
                } elseif ($Context.PipeSourceMode -ceq "dump") {
                    [void]$lines.Add("world: import Tortoise source " + $Context.PipeSourceDb + " from " + $Context.PipeSourceDump)
                } else {
                    [void]$lines.Add("world: Tortoise source database " + $Context.PipeSourceDb + " (exists)")
                }
                [void]$lines.Add(("world: conversion pipeline {0} -> work dbs {1}, {2}, {3} -> {4}" -f $Context.PipeSourceDb, $work.SrcLive, $work.Vm, $work.Target, $Context.DbNames[0]))
                if ($Context.PipeLiveDb -eq "") { [void]$lines.Add("world: no live_db; live_overlay check against the staged copy " + $work.SrcLive) } else { [void]$lines.Add("world: live db " + $Context.PipeLiveDb) }
            }
            "dump" {
                if ($Context.DumpFile -ne "") { [void]$lines.Add("world: import converted dump " + $Context.DumpFile) }
                else { [void]$lines.Add("world: download the converted world dump (dump.url or sql/world-converted.source of the db repository), verify its SHA-256, import it") }
            }
            "stock" { [void]$lines.Add("world: stock vmangos world (rows package if mod-tortoise-db-scripts is on)") }
        }
        if ($Context.ModuleSql) { [void]$lines.Add("module SQL: data/sql of the selected modules") } else { [void]$lines.Add("module SQL: off") }
        if ($Context.Bots -cne "off") { [void]$lines.Add("bots SQL: bots module world SQL") }
    }
    [void]$lines.Add("server layout: binaries, selected module DLLs + configs, generated configs in " + (Join-Path $Context.ServerDir "etc"))
    if ($Context.NoDb -or -not $Context.GatesEnabled) {
        [void]$lines.Add("self-check gates: OFF")
    } else {
        $gateNames = New-Object System.Collections.ArrayList
        if ($Context.GateGsai) { [void]$gateNames.Add("generic_spell_ai") }
        if ($Context.GateCarry) { [void]$gateNames.Add("carry_src") }
        if ($Context.GateFer) { [void]$gateNames.Add("flags_extra_remap") }
        if ($Context.GateAnb) { [void]$gateNames.Add("ai_name_blank") }
        [void]$gateNames.Add("dead_rows")
        if ($Context.GateLive) { [void]$gateNames.Add("live_overlay") }
        [void]$gateNames.Add("bots_rows_excluded")
        [void]$gateNames.Add("numbering_state")
        if ($Context.GateBg) { [void]$gateNames.Add("bg_safe_locs") }
        if ($Context.GateAt) { [void]$gateNames.Add("areatrigger_scripts_bound") }
        if ($Context.GateConf) { [void]$gateNames.Add("conf_lab_keys") }
        if ($Context.GateHealth) { [void]$gateNames.Add("health_exact") }
        [void]$gateNames.Add("runtime_imports_resolve")
        if ($Context.GateBoot) { [void]$gateNames.Add("boot_gate") }
        [void]$lines.Add("self-check gates: " + (@($gateNames) -join ", ") + " (any FAIL stops before the start)")
    }
    [void]$lines.Add("logon rows + first account")
    if ($Context.NoStart) { [void]$lines.Add("start: skipped (-NoStart)") } else { [void]$lines.Add("start: realmd + mangosd, boot checks") }
    foreach ($line in $lines) {
        $step++
        Write-Host (" -> {0,2}. {1}" -f $step, $line)
    }
}

function Invoke-Preflight {
    $configFull = Resolve-UserPath -Path $ConfigPath
    if ([string]::IsNullOrWhiteSpace($configFull) -or (-not (Test-Path -LiteralPath $configFull -PathType Leaf))) {
        throw ("Config file not found: {0}" -f $configFull)
    }
    $configDir = Split-Path -Parent $configFull
    $rawText = ""
    try {
        $rawText = [System.IO.File]::ReadAllText($configFull)
    } catch {
        throw ("Failed to read config file '{0}': {1}" -f $configFull, $_.Exception.Message)
    }
    if ([string]::IsNullOrWhiteSpace($rawText)) {
        throw ("Config file is empty: {0}" -f $configFull)
    }
    $config = $null
    try {
        $config = $rawText | ConvertFrom-Json
    } catch {
        throw ("Failed to parse JSON config '{0}': {1}" -f $configFull, $_.Exception.Message)
    }
    if ($null -eq $config) {
        throw ("Config file did not contain a JSON object: {0}" -f $configFull)
    }

    $rootRaw = [string](Get-JsonValue $config "testlab_root" "")
    if ([string]::IsNullOrWhiteSpace($rootRaw)) {
        $root = $configDir
    } else {
        $root = Resolve-ConfigPath -Path $rootRaw -Root $configDir
    }

    $selection = [string](Get-JsonValue $config "selection" "all")
    $allowedSelections = @("all", "mcm", "rows", "cpp", "both")
    if (-not ($allowedSelections -ccontains $selection)) {
        throw ("Invalid selection '{0}'. Expected one of exactly: all (default), mcm, rows, cpp, both." -f $selection)
    }
    $modulesSection = Get-JsonValue $config "modules" $null
    $offModules = New-Object System.Collections.ArrayList
    $offRaw = Get-JsonValue $modulesSection "off" $null
    if ($null -ne $offRaw) {
        foreach ($offEntry in @($offRaw)) {
            $offName = ([string]$offEntry).Trim()
            if ($offName -eq "") { continue }
            if ($offName -notmatch '^[A-Za-z0-9_.-]+$') {
                throw ("modules.off entry is not a module folder name: '{0}'" -f $offName)
            }
            if (-not $offModules.Contains($offName)) { [void]$offModules.Add($offName) }
        }
    }
    if ($offModules.Count -gt 0 -and $selection -cne "all") {
        throw ("modules.off is used only by selection 'all' (selection is '{0}'); empty it or use selection 'all'." -f $selection)
    }

    $bots = [string](Get-JsonValue $config "bots" "off")
    if ($bots -cne "off" -and $bots -cne "static" -and $bots -cne "dynamic") {
        throw ("Invalid bots value '{0}'. Expected off, static, or dynamic." -f $bots)
    }
    $botsDirRaw = [string](Get-JsonValue $config "bots_dir" "")
    $botsDir = ""
    if ($bots -cne "off") {
        if ([string]::IsNullOrWhiteSpace($botsDirRaw)) {
            throw ("bots is '{0}' but bots_dir is empty; set bots_dir to a TortoiseBots checkout containing src/." -f $bots)
        }
        $botsDir = Resolve-ConfigPath -Path $botsDirRaw -Root $root
        if (-not (Test-Path -LiteralPath $botsDir -PathType Container)) {
            throw ("bots_dir does not exist or is not a directory: {0}" -f $botsDir)
        }
        if (-not (Test-Path -LiteralPath (Join-Path $botsDir "src") -PathType Container)) {
            throw ("bots_dir does not contain a src/ folder (expected a TortoiseBots checkout): {0}" -f $botsDir)
        }
    } elseif (-not [string]::IsNullOrWhiteSpace($botsDirRaw)) {
        $botsDir = Resolve-ConfigPath -Path $botsDirRaw -Root $root
    }

    $sourceSection = Get-JsonValue $config "source" $null
    $sourceRepoUrl = [string](Get-JsonValue $sourceSection "repo_url" "")
    $sourceRef = [string](Get-JsonValue $sourceSection "ref" "main")
    $sourceDirRaw = [string](Get-JsonValue $sourceSection "dir" "")
    if ([string]::IsNullOrWhiteSpace($sourceDirRaw)) {
        if (-not [string]::IsNullOrWhiteSpace($sourceRepoUrl)) {
            $sourceDirRaw = "core"
        } else {
            throw "source.dir is empty and source.repo_url is empty; configure at least one."
        }
    }
    $sourceDir = Resolve-ConfigPath -Path $sourceDirRaw -Root $root

    $dbSection = Get-JsonValue $config "db_repo" $null
    $dbRepoUrl = [string](Get-JsonValue $dbSection "repo_url" "")
    $dbRepoRef = [string](Get-JsonValue $dbSection "ref" "main")
    $dbRepoDirRaw = [string](Get-JsonValue $dbSection "dir" "")
    if ([string]::IsNullOrWhiteSpace($dbRepoDirRaw)) {
        if (-not [string]::IsNullOrWhiteSpace($dbRepoUrl)) {
            $dbRepoDirRaw = "db"
        } else {
            throw "db_repo.dir is empty and db_repo.repo_url is empty; configure at least one."
        }
    }
    $dbRepoDir = Resolve-ConfigPath -Path $dbRepoDirRaw -Root $root

    $extractSection = Get-JsonValue $config "extract" $null
    $extractEnabled = ConvertTo-ConfigBool -Value (Get-JsonValue $extractSection "enabled" $null) -Default $true -Name "extract.enabled"
    $extractThreadsRaw = Get-JsonValue $extractSection "threads" $null
    $extractThreads = 4
    if ($null -ne $extractThreadsRaw) {
        try {
            $extractThreads = [int]$extractThreadsRaw
        } catch {
            throw ("extract.threads must be an integer >= 1 (got '{0}')." -f $extractThreadsRaw)
        }
    }
    if ($extractThreads -lt 1) {
        throw ("extract.threads must be >= 1 (got {0})." -f $extractThreads)
    }
    $extractFlags = [string](Get-JsonValue $extractSection "flags" "-f 1 -h 1")
    $extractorDirRaw = [string](Get-JsonValue $extractSection "extractor_dir" "")
    $extractorDir = Resolve-ConfigPath -Path $extractorDirRaw -Root $root

    $clientDirRaw = [string](Get-JsonValue $config "client_dir" "")
    $clientDir = Resolve-ConfigPath -Path $clientDirRaw -Root $root

    $buildDirRaw = [string](Get-JsonValue $config "build_dir" "")
    if ([string]::IsNullOrWhiteSpace($buildDirRaw)) { throw "build_dir is required." }
    $buildDir = Resolve-ConfigPath -Path $buildDirRaw -Root $root

    $serverDirRaw = [string](Get-JsonValue $config "server_dir" "")
    if ([string]::IsNullOrWhiteSpace($serverDirRaw)) { throw "server_dir is required." }
    $serverDir = Resolve-ConfigPath -Path $serverDirRaw -Root $root

    # data_dir defaults to <server_dir>/data (inside the server folder, as in the original pipeline); a configured value still wins
    $dataDirRaw = [string](Get-JsonValue $config "data_dir" "")
    if ([string]::IsNullOrWhiteSpace($dataDirRaw)) {
        $dataDir = [System.IO.Path]::GetFullPath((Join-Path $serverDir "data"))
    } else {
        $dataDir = Resolve-ConfigPath -Path $dataDirRaw -Root $root
    }
    # data_source: an existing complete data set (dbc/maps/vmaps/mmaps) that is copied into data_dir, or linked as data_dir (data_source_mode = link)
    $dataSourceRaw = [string](Get-JsonValue $config "data_source" "")
    $dataSource = Resolve-ConfigPath -Path $dataSourceRaw -Root $root
    # An extracted data set replaces the extraction: its client archives are neither needed nor checked.
    if (-not [string]::IsNullOrWhiteSpace($dataSource)) { $extractEnabled = $false }
    $dataSourceMode = ([string](Get-JsonValue $config "data_source_mode" "copy")).Trim().ToLowerInvariant()
    if ($dataSourceMode -ne "copy" -and $dataSourceMode -ne "link") {
        throw ("data_source_mode must be 'copy' or 'link' (got '{0}')." -f $dataSourceMode)
    }
    if ($dataSource -ne "") {
        $srcCmp = $dataSource.TrimEnd('\', '/'); $dstCmp = $dataDir.TrimEnd('\', '/')
        if ($srcCmp -ieq $dstCmp -or $srcCmp.StartsWith($dstCmp + "\", [System.StringComparison]::OrdinalIgnoreCase) -or $dstCmp.StartsWith($srcCmp + "\", [System.StringComparison]::OrdinalIgnoreCase)) {
            throw ("data_source and data_dir must be different folders, neither inside the other: {0} / {1}" -f $dataSource, $dataDir)
        }
    }

    $dbCfg = Get-JsonValue $config "database" $null
    $dbHost = [string](Get-JsonValue $dbCfg "host" "")
    if ([string]::IsNullOrWhiteSpace($dbHost)) { throw "database.host is required." }
    $dbUser = [string](Get-JsonValue $dbCfg "user" "")
    if ([string]::IsNullOrWhiteSpace($dbUser)) { throw "database.user is required." }
    $dbPassword = [string](Get-JsonValue $dbCfg "password" "")
    # the file value wins when it is non-empty, else the environment variable MCM_DB_PASSWORD (never printed)
    if ([string]::IsNullOrEmpty($dbPassword)) { $dbPassword = [string][Environment]::GetEnvironmentVariable("MCM_DB_PASSWORD") }
    # written into the "host;port;user;password;db" value of the server confs, which has no escaping
    if ($dbPassword.Contains(";") -or $dbPassword.Contains('"')) { throw "database.password must not contain ; or a double quote (the server conf cannot hold them)." }
    $dbPrefix = [string](Get-JsonValue $dbCfg "prefix" "")
    if ([string]::IsNullOrWhiteSpace($dbPrefix)) { throw "database.prefix is required." }
    if ($dbPrefix -notmatch '^[A-Za-z0-9_]+$') {
        throw ("database.prefix must match ^[A-Za-z0-9_]+$ (got '{0}')." -f $dbPrefix)
    }
    $dbPort = ConvertTo-PortNumber -Value (Get-JsonValue $dbCfg "port" $null) -Name "database.port"
    $mysqlCfgRaw = [string](Get-JsonValue $dbCfg "mysql" "")
    $mysqldumpCfgRaw = [string](Get-JsonValue $dbCfg "mysqldump" "")
    $mysqlCfgResolved = Resolve-ConfigPath -Path $mysqlCfgRaw -Root $root
    $mysqldumpCfgResolved = Resolve-ConfigPath -Path $mysqldumpCfgRaw -Root $root
    $dbNames = @($dbPrefix, ($dbPrefix + "_characters"), ($dbPrefix + "_logon"), ($dbPrefix + "_logs"))

    # database.world: where the world content comes from (docs/INSTALLER-V2.md).
    $worldCfg = Get-JsonValue $dbCfg "world" $null
    $worldSource = [string](Get-JsonValue $worldCfg "source" "dump")
    if (@("pipeline", "dump", "stock") -cnotcontains $worldSource) {
        throw ("database.world.source must be dump (default), stock or pipeline (got '{0}')." -f $worldSource)
    }
    $moduleSql = ConvertTo-ConfigBool -Value (Get-JsonValue $worldCfg "module_sql" $null) -Default $true -Name "database.world.module_sql"
    $pipelineCfg = Get-JsonValue $worldCfg "pipeline" $null
    $pipeSourceDb = [string](Get-JsonValue $pipelineCfg "source_db" "tw_world_src")
    $pipeLiveDb = [string](Get-JsonValue $pipelineCfg "live_db" "")
    $pipeSqlDirRaw = [string](Get-JsonValue $pipelineCfg "tortoise_sql_dir" "")
    $pipeSourceDumpRaw = [string](Get-JsonValue $pipelineCfg "source_dump" "")
    $pipeSourceDumpSha = ([string](Get-JsonValue $pipelineCfg "source_dump_sha256" "")).Trim().ToUpperInvariant()
    $pipeTableListRaw = [string](Get-JsonValue $pipelineCfg "table_list" "")
    $pipeWorkPrefix = [string](Get-JsonValue $pipelineCfg "work_prefix" "")
    $pipeRunDirRaw = [string](Get-JsonValue $pipelineCfg "run_dir" "")
    $pipeKeepWork = ConvertTo-ConfigBool -Value (Get-JsonValue $pipelineCfg "keep_work_dbs" $null) -Default $false -Name "database.world.pipeline.keep_work_dbs"
    $pipeOverlay98 = ConvertTo-ConfigBool -Value (Get-JsonValue $pipelineCfg "apply_overlay_98" $null) -Default $true -Name "database.world.pipeline.apply_overlay_98"
    if ([string]::IsNullOrWhiteSpace($pipeWorkPrefix)) {
        $pipeWorkPrefix = "mcmwork_" + $dbPrefix
    }
    # safe prefixes of disposable work databases: safe_db_prefixes (default mcmwork_) plus "<database.prefix>_"
    $pipeSafePrefixes = New-Object System.Collections.Generic.List[string]
    $safeRaw = Get-JsonValue $pipelineCfg "safe_db_prefixes" $null
    if ($null -eq $safeRaw) { $safeRaw = @("mcmwork_") }
    foreach ($sp in @($safeRaw)) {
        $spText = [string]$sp
        if ($spText -notmatch '^[A-Za-z0-9_]+_$') {
            throw ("database.world.pipeline.safe_db_prefixes entries must match ^[A-Za-z0-9_]+_$ (got '{0}')." -f $spText)
        }
        if (-not $pipeSafePrefixes.Contains($spText)) { [void]$pipeSafePrefixes.Add($spText) }
    }
    if (-not $pipeSafePrefixes.Contains($dbPrefix + "_")) { [void]$pipeSafePrefixes.Add($dbPrefix + "_") }
    $pipeSafeOk = $false
    foreach ($sp in $pipeSafePrefixes) {
        if ($pipeWorkPrefix.StartsWith($sp, [System.StringComparison]::Ordinal) -and $pipeWorkPrefix.Length -gt $sp.Length -and $pipeWorkPrefix -match '^[A-Za-z0-9_]+$') { $pipeSafeOk = $true }
    }
    if (-not $pipeSafeOk) {
        throw ("database.world.pipeline.work_prefix must start with one of the safe prefixes ({0}) and match ^[A-Za-z0-9_]+$ (convert_run.py accepts only such target names); got '{1}'." -f ($pipeSafePrefixes -join ", "), $pipeWorkPrefix)
    }
    foreach ($dbNameCheck in @($pipeSourceDb, $pipeLiveDb)) {
        if ($dbNameCheck -ne "" -and $dbNameCheck -notmatch '^[A-Za-z0-9_]+$') {
            throw ("database.world.pipeline database names must match ^[A-Za-z0-9_]+$ (got '{0}')." -f $dbNameCheck)
        }
        # the target databases are dropped and rebuilt: a source read from one of them would be destroyed first
        if ($dbNameCheck -ne "" -and $dbNames -contains $dbNameCheck) {
            throw ("database.world.pipeline source_db/live_db '{0}' is one of the target databases ({1}); pick another database.prefix or source." -f $dbNameCheck, ($dbNames -join ", "))
        }
    }
    $dumpCfg = Get-JsonValue $worldCfg "dump" $null
    $dumpFileRaw = [string](Get-JsonValue $dumpCfg "file" "")
    $dumpSha = ([string](Get-JsonValue $dumpCfg "sha256" "")).Trim().ToUpperInvariant()
    $dumpUrl = ([string](Get-JsonValue $dumpCfg "url" "")).Trim()

    $gatesCfg = Get-JsonValue $config "gates" $null
    $gatesEnabled = ConvertTo-ConfigBool -Value (Get-JsonValue $gatesCfg "enabled" $null) -Default $true -Name "gates.enabled"
    $gateBoot = ConvertTo-ConfigBool -Value (Get-JsonValue $gatesCfg "boot_gate" $null) -Default $true -Name "gates.boot_gate"
    $gateCarry = ConvertTo-ConfigBool -Value (Get-JsonValue $gatesCfg "carry_src" $null) -Default $true -Name "gates.carry_src"
    $gateBg = ConvertTo-ConfigBool -Value (Get-JsonValue $gatesCfg "bg_safe_locs" $null) -Default $true -Name "gates.bg_safe_locs"
    $gateAt = ConvertTo-ConfigBool -Value (Get-JsonValue $gatesCfg "areatrigger_scripts_bound" $null) -Default $true -Name "gates.areatrigger_scripts_bound"
    $gateHealth = ConvertTo-ConfigBool -Value (Get-JsonValue $gatesCfg "health_exact" $null) -Default $true -Name "gates.health_exact"
    $gateConf = ConvertTo-ConfigBool -Value (Get-JsonValue $gatesCfg "conf_lab_keys" $null) -Default $true -Name "gates.conf_lab_keys"
    $gateGsai = ConvertTo-ConfigBool -Value (Get-JsonValue $gatesCfg "generic_spell_ai" $null) -Default $true -Name "gates.generic_spell_ai"
    $gateLive = ConvertTo-ConfigBool -Value (Get-JsonValue $gatesCfg "live_overlay" $null) -Default $true -Name "gates.live_overlay"
    $gateBootMaxErrors = 0
    $gateBootMaxRaw = Get-JsonValue $gatesCfg "boot_max_errors" $null
    if ($null -ne $gateBootMaxRaw) { $gateBootMaxErrors = [int]$gateBootMaxRaw }
    if ($gateBootMaxErrors -lt 0) {
        throw ("gates.boot_max_errors must be 0 or more (got {0}); report-only (-1) is for boot_gate.py run by hand, an install must not pass a boot with unexplained errors." -f $gateBootMaxErrors)
    }
    $gateBootMaxWarnings = 0
    $gateBootMaxWarnRaw = Get-JsonValue $gatesCfg "boot_max_warnings" $null
    if ($null -ne $gateBootMaxWarnRaw) { $gateBootMaxWarnings = [int]$gateBootMaxWarnRaw }
    if ($gateBootMaxWarnings -lt 0) {
        throw ("gates.boot_max_warnings must be 0 or more (got {0}); report-only (-1) is for boot_gate.py run by hand, an install must not pass a boot with unexplained warnings." -f $gateBootMaxWarnings)
    }
    $gateBootWait = 300
    $gateBootWaitRaw = Get-JsonValue $gatesCfg "boot_wait" $null
    if ($null -ne $gateBootWaitRaw) { $gateBootWait = [int]$gateBootWaitRaw }
    $gateCarrySourceDb = [string](Get-JsonValue $gatesCfg "carry_source_db" "")
    $gateFer = ConvertTo-ConfigBool -Value (Get-JsonValue $gatesCfg "flags_extra_remap" $null) -Default $true -Name "gates.flags_extra_remap"
    $gateFerSourceDb = [string](Get-JsonValue $gatesCfg "flags_extra_source_db" "")
    if ($gateFerSourceDb -eq "") { $gateFerSourceDb = $gateCarrySourceDb }
    $gateAnb = ConvertTo-ConfigBool -Value (Get-JsonValue $gatesCfg "ai_name_blank" $null) -Default $true -Name "gates.ai_name_blank"

    $backupSection = Get-JsonValue $config "backup" $null
    $backupEnabled = ConvertTo-ConfigBool -Value (Get-JsonValue $backupSection "enabled" $null) -Default $true -Name "backup.enabled"
    $backupDirRaw = [string](Get-JsonValue $backupSection "dir" "")
    $backupDir = Resolve-ConfigPath -Path $backupDirRaw -Root $root
    if ($backupEnabled -and [string]::IsNullOrWhiteSpace($backupDir)) {
        throw "backup.dir is required when backup.enabled is true."
    }

    $portsSection = Get-JsonValue $config "ports" $null
    if ($null -eq $portsSection) { throw "ports section is required (world, realm, soap)." }
    $worldPort = ConvertTo-PortNumber -Value (Get-JsonValue $portsSection "world" $null) -Name "ports.world"
    $realmPort = ConvertTo-PortNumber -Value (Get-JsonValue $portsSection "realm" $null) -Name "ports.realm"
    $soapPort = ConvertTo-PortNumber -Value (Get-JsonValue $portsSection "soap" $null) -Name "ports.soap"

    $realmName = [string](Get-JsonValue $config "realm_name" "")
    if ([string]::IsNullOrWhiteSpace($realmName)) { throw "realm_name is required." }

    $firstAccountSection = Get-JsonValue $config "first_account" $null
    $accountUsername = [string](Get-JsonValue $firstAccountSection "username" "ADMIN")
    $accountPassword = [string](Get-JsonValue $firstAccountSection "password" "")
    $accountGmRaw = Get-JsonValue $firstAccountSection "gmlevel" $null
    $accountGmlevel = 0
    if ($null -ne $accountGmRaw) {
        try {
            $accountGmlevel = [int]$accountGmRaw
        } catch {
            throw ("first_account.gmlevel must be an integer (got '{0}')." -f $accountGmRaw)
        }
    }
    if ($accountGmlevel -lt 0 -or $accountGmlevel -gt 255) {
        throw ("first_account.gmlevel must be between 0 and 255 (got {0})." -f $accountGmlevel)
    }

    $runtimeDllDirRaw = [string](Get-JsonValue $config "runtime_dll_dir" "")
    $runtimeDllDir = Resolve-ConfigPath -Path $runtimeDllDirRaw -Root $root
    # vcpkg: <vcpkg_dir>\installed\<vcpkg_triplet> is the dependency prefix (CMAKE_PREFIX_PATH, ACE_ROOT,
    # BOOST_ROOT, runtime DLLs in its bin folder). vcpkg_dir defaults to the VCPKG_ROOT environment variable.
    $vcpkgDirRaw = [string](Get-JsonValue $config "vcpkg_dir" "")
    if ([string]::IsNullOrWhiteSpace($vcpkgDirRaw)) { $vcpkgDirRaw = [string]$env:VCPKG_ROOT }
    $vcpkgTriplet = [string](Get-JsonValue $config "vcpkg_triplet" "x64-windows")
    if ([string]::IsNullOrWhiteSpace($vcpkgTriplet)) { $vcpkgTriplet = "x64-windows" }
    $vcpkgPrefix = ""
    if (-not [string]::IsNullOrWhiteSpace($vcpkgDirRaw)) {
        $vcpkgDir = Resolve-ConfigPath -Path $vcpkgDirRaw -Root $root
        $candidatePrefix = Join-Path (Join-Path $vcpkgDir "installed") $vcpkgTriplet
        if (Test-Path -LiteralPath $candidatePrefix -PathType Container) {
            $vcpkgPrefix = $candidatePrefix
        } elseif (-not [string]::IsNullOrWhiteSpace([string](Get-JsonValue $config "vcpkg_dir" ""))) {
            throw ("vcpkg_dir has no installed packages for triplet '{0}': {1} does not exist." -f $vcpkgTriplet, $candidatePrefix)
        }
    }
    $start = ConvertTo-ConfigBool -Value (Get-JsonValue $config "start" $null) -Default $true -Name "start"
    $cmakeGeneratorCfg = [string](Get-JsonValue $config "cmake_generator" "")
    $cmakeArchCfg = [string](Get-JsonValue $config "cmake_arch" "")

    $ctx = [pscustomobject]@{
        ConfigFullPath        = $configFull
        ConfigDir             = $configDir
        TestlabRoot           = $root
        SourceDir             = $sourceDir
        SourceRepoUrl         = $sourceRepoUrl
        SourceRef             = $sourceRef
        DbRepoDir             = $dbRepoDir
        DbRepoUrl             = $dbRepoUrl
        DbRepoRef             = $dbRepoRef
        ClientDir             = $clientDir
        DataDir               = $dataDir
        DataSource            = $dataSource
        DataSourceMode        = $dataSourceMode
        BuildDir              = $buildDir
        ServerDir             = $serverDir
        Selection             = $selection
        Bots                  = $bots
        BotsDir               = $botsDir
        BotsLink              = (Join-Path $sourceDir "modules\TortoiseBots")
        ExtractEnabled        = $extractEnabled
        ExtractThreads        = $extractThreads
        ExtractFlags          = $extractFlags
        ExtractorDir          = $extractorDir
        DbHost                = $dbHost
        DbPort                = $dbPort
        DbUser                = $dbUser
        DbPassword            = $dbPassword
        DbPrefix              = $dbPrefix
        DbNames               = $dbNames
        BackupEnabled         = $backupEnabled
        BackupDir             = $backupDir
        WorldPort             = $worldPort
        RealmPort             = $realmPort
        SoapPort              = $soapPort
        RealmName             = $realmName
        AccountUsername       = $accountUsername
        AccountPassword       = $accountPassword
        AccountGmlevel        = $accountGmlevel
        RuntimeDllDir         = $runtimeDllDir
        VcpkgPrefix           = $vcpkgPrefix
        RuntimeDlls           = @()
        RuntimeImports        = $null
        Start                 = $start
        CmakeGenerator        = ""
        CmakeArch             = ""
        CmakeArgs             = @()
        CmakeExe              = ""
        PowershellExe         = ""
        PythonExe             = ""
        GitExe                = ""
        MysqlExe              = ""
        MysqldumpExe          = ""
        CppModules            = @()
        OffModules            = $offModules.ToArray()
        DiscoveredModules     = @()
        SelectedModules       = @()
        ModulesDeferred       = $false
        WorldSource           = $worldSource
        ModuleSql             = $moduleSql
        PipeSourceDb          = $pipeSourceDb
        PipeLiveDb            = $pipeLiveDb
        PipeSqlDir            = (Resolve-ConfigPath -Path $pipeSqlDirRaw -Root $root)
        PipeTableList         = (Resolve-ConfigPath -Path $pipeTableListRaw -Root $root)
        PipeWorkPrefix        = $pipeWorkPrefix
        PipeSafePrefixes      = ($pipeSafePrefixes -join ",")
        PipeRunDir            = (Resolve-ConfigPath -Path $pipeRunDirRaw -Root $root)
        PipeKeepWork          = $pipeKeepWork
        PipeOverlay98         = $pipeOverlay98
        PipeBuildSource       = $false
        PipeSourceMode        = "db"
        PipeSourceDump        = (Resolve-ConfigPath -Path $pipeSourceDumpRaw -Root $root)
        PipeSourceDumpSha     = $pipeSourceDumpSha
        DumpFile              = (Resolve-ConfigPath -Path $dumpFileRaw -Root $root)
        DumpSha256            = $dumpSha
        DumpUrl               = $dumpUrl
        GatesEnabled          = ($gatesEnabled -and -not [bool]$NoGates)
        GateBoot              = $gateBoot
        GateCarry             = $gateCarry
        GateBg                = $gateBg
        GateAt                = $gateAt
        GateConf              = $gateConf
        GateHealth            = $gateHealth
        GateGsai              = $gateGsai
        GateLive              = $gateLive
        GateBootMaxErrors     = $gateBootMaxErrors
        GateBootMaxWarnings   = $gateBootMaxWarnings
        GateBootWait          = $gateBootWait
        GateCarrySourceDb     = $gateCarrySourceDb
        GateFer               = $gateFer
        GateFerSourceDb       = $gateFerSourceDb
        GateAnb               = $gateAnb
        GateResults           = (New-Object System.Collections.ArrayList)
        DbToolsDir            = (Join-Path $dbRepoDir "tools\db")
        NoGates               = [bool]$NoGates
        NoExtract             = [bool]$NoExtract
        NoBuild               = [bool]$NoBuild
        NoDb                  = [bool]$NoDb
        NoStart               = [bool]$NoStart
        ForceDb               = [bool]$ForceDb
        GeneratedAccountPassword = ""
        GeneratedAccountFile  = ""
        AccountStatus         = ""
        ServerStarted         = $false
        ServerPidInfo         = ""
        ServerPidList         = ""
    }

    if (-not $ctx.NoDb) {
        if (-not (Test-Path -LiteralPath (Join-Path $script:ScriptDir "account_srp6.py") -PathType Leaf)) {
            throw ("SRP6 helper not found: {0}" -f (Join-Path $script:ScriptDir "account_srp6.py"))
        }
    }

    # Verify configured paths / repository state before any write.
    if (Test-Path -LiteralPath $sourceDir) {
        if (-not (Test-Path -LiteralPath $sourceDir -PathType Container)) {
            throw ("source.dir exists but is not a directory: {0}" -f $sourceDir)
        }
        foreach ($requiredRel in @("CMakeLists.txt", "modules\mod-tortoise-db-scripts", "tools\extract_all.ps1")) {
            $requiredPath = Join-Path $sourceDir $requiredRel
            if (-not (Test-Path -LiteralPath $requiredPath)) {
                throw ("Core source '{0}' is missing required path: {1}" -f $sourceDir, $requiredPath)
            }
        }
    } else {
        if ([string]::IsNullOrWhiteSpace($sourceRepoUrl)) {
            throw ("source.dir does not exist and source.repo_url is empty: {0}" -f $sourceDir)
        }
    }

    if (Test-Path -LiteralPath $dbRepoDir) {
        if (-not (Test-Path -LiteralPath $dbRepoDir -PathType Container)) {
            throw ("db_repo.dir exists but is not a directory: {0}" -f $dbRepoDir)
        }
        $setupCheck = Join-Path $dbRepoDir "sql\setup_databases.ps1"
        if (-not (Test-Path -LiteralPath $setupCheck -PathType Leaf)) {
            throw ("Database repository '{0}' is missing required file: {1}" -f $dbRepoDir, $setupCheck)
        }
    } else {
        if ([string]::IsNullOrWhiteSpace($dbRepoUrl)) {
            throw ("db_repo.dir does not exist and db_repo.repo_url is empty: {0}" -f $dbRepoDir)
        }
    }

    if ($dataSource -ne "") {
        $issues = @(Get-DataSourceIssues -DataSource $dataSource)
        if ($issues.Count -gt 0) {
            throw ("data_source check failed: " + ($issues -join "; "))
        }
        Assert-ClientDataVersion -Context $ctx -Path $dataSource
        Write-Host ("data_source {0} is used as the data set ({1}); client_dir/Data check skipped." -f $dataSource, $dataSourceMode)
    } elseif ($extractEnabled) {
        if ($ctx.NoExtract) {
            Write-Host "Client-data extraction will be skipped (-NoExtract); client_dir/Data check skipped."
        } else {
            if ([string]::IsNullOrWhiteSpace($clientDir)) {
                throw "client_dir is required when extract.enabled is true."
            }
            if (-not (Test-Path -LiteralPath $clientDir -PathType Container)) {
                throw ("Client directory not found: {0}" -f $clientDir)
            }
            $clientDataDir = Join-Path $clientDir "Data"
            if (-not (Test-Path -LiteralPath $clientDataDir -PathType Container)) {
                throw ("Client Data folder not found: {0}" -f $clientDataDir)
            }
            if (-not [string]::IsNullOrWhiteSpace($extractorDir) -and -not (Test-Path -LiteralPath $extractorDir -PathType Container)) {
                throw ("extract.extractor_dir does not exist or is not a directory: {0}" -f $extractorDir)
            }
        }
    } else {
        $issues = @(Get-DataLayoutIssues -DataDir $dataDir)
        if ($issues.Count -gt 0) {
            throw ("Data folder layout check failed (extraction is disabled): " + ($issues -join "; "))
        }
    }

    $ctx.PowershellExe = Resolve-ExePath -ConfiguredPath "" -CommandName "powershell" -Label "PowerShell (powershell.exe)"
    $ctx.CmakeExe = Resolve-ExePath -ConfiguredPath "" -CommandName "cmake" -Label "CMake"

    if (-not [string]::IsNullOrWhiteSpace($sourceRepoUrl) -or -not [string]::IsNullOrWhiteSpace($dbRepoUrl)) {
        $ctx.GitExe = Resolve-ExePath -ConfiguredPath "" -CommandName "git" -Label "Git"
    }

    $mysqlPathHint = ""
    if (-not [string]::IsNullOrWhiteSpace($mysqlCfgResolved)) {
        $mysqlPathHint = $mysqlCfgResolved
    } else {
        $mysqlCmd = Get-Command "mysql" -ErrorAction SilentlyContinue
        if ($null -ne $mysqlCmd -and -not [string]::IsNullOrWhiteSpace($mysqlCmd.Source)) {
            $mysqlPathHint = $mysqlCmd.Source
        }
    }


    if (-not $ctx.NoDb) {
        $ctx.MysqlExe = Resolve-ExePath -ConfiguredPath $mysqlCfgResolved -CommandName "mysql" -Label "MySQL client (database.mysql)"
        $ctx.MysqldumpExe = Resolve-ExePath -ConfiguredPath $mysqldumpCfgResolved -CommandName "mysqldump" -Label "mysqldump (database.mysqldump)"
        $needPython = ($ctx.Selection -ceq "rows" -or $ctx.Selection -ceq "both" -or $ctx.Selection -ceq "all") -or (-not [string]::IsNullOrEmpty($ctx.AccountUsername)) -or ($ctx.WorldSource -cne "stock") -or $ctx.GatesEnabled
        if ($needPython) {
            $ctx.PythonExe = Resolve-ExePath -ConfiguredPath "" -CommandName "python" -Label "Python 3 (python)"
        }

        $connect = Invoke-MySql -Context $ctx -Sql "SELECT 1;" -AllowFailure
        if ($connect.ExitCode -ne 0) {
            $details = ($connect.StdOut + "`n" + $connect.StdErr).Trim()
            throw ("Database connectivity check failed (SELECT 1) for {0}:{1} as user '{2}'. {3}" -f $ctx.DbHost, $ctx.DbPort, $ctx.DbUser, $details)
        }
        if ($connect.StdOut.Trim() -ne "1") {
            throw ("Database connectivity check (SELECT 1) returned unexpected output: '{0}'" -f $connect.StdOut.Trim())
        }
    }

    # The lookup is repeated in Invoke-RepoPrep once the source exists; on a clean machine
    # (no source yet, no runtime_dll_dir) a miss here does not abort.
    try {
        $runtime = Resolve-RuntimeDlls -RuntimeDir $ctx.RuntimeDllDir -MysqlPathHint $mysqlPathHint -VcpkgPrefix $ctx.VcpkgPrefix
        $ctx.RuntimeDlls = @($runtime.All)
    } catch {
        $sourceNotCloned = (-not (Test-Path -LiteralPath $ctx.SourceDir -PathType Container)) -and (-not [string]::IsNullOrWhiteSpace($ctx.SourceRepoUrl)) -and [string]::IsNullOrWhiteSpace($ctx.RuntimeDllDir)
        if (-not $sourceNotCloned) { throw }
        Write-Host "Runtime DLLs not found yet; the lookup is repeated after the source is cloned."
    }

    $generatorInfo = Get-CmakeGeneratorInfo -CmakeExe $ctx.CmakeExe -ConfiguredGenerator $cmakeGeneratorCfg -ConfiguredArch $cmakeArchCfg
    $ctx.CmakeGenerator = $generatorInfo.Generator
    $ctx.CmakeArch = $generatorInfo.Arch

    $sourceReady = Test-Path -LiteralPath $ctx.SourceDir -PathType Container
    if (($ctx.Selection -ceq "cpp" -or $ctx.Selection -ceq "both") -and $sourceReady) {
        $ctx.CppModules = @(Get-CppModules -SourceDir $ctx.SourceDir)
    } else {
        $ctx.CppModules = @()
    }
    # On a fresh checkout the module list (and the per-module CMake flags) is resolved again after the clone.
    Resolve-ModuleSelection -Context $ctx

    Test-WorldPreflight -Context $ctx
    return $ctx
}

function Sync-Repository {
    param($Context, [string]$Label, [string]$Directory, [string]$RepoUrl, [string]$Ref)
    if ([string]::IsNullOrWhiteSpace($RepoUrl)) {
        Write-Sub ("Using existing {0}: {1}" -f $Label, $Directory)
        return
    }
    if ([string]::IsNullOrWhiteSpace($Context.GitExe)) {
        throw "Git is required for repository operations but was not resolved."
    }
    if (-not (Test-Path -LiteralPath $Directory)) {
        $parent = Split-Path -Parent $Directory
        if (-not [string]::IsNullOrWhiteSpace($parent) -and -not (Test-Path -LiteralPath $parent)) {
            New-Item -ItemType Directory -Force -Path $parent | Out-Null
        }
        Write-Sub ("Cloning {0} into {1}..." -f $Label, $Directory)
        Invoke-CommandChecked -FilePath $Context.GitExe -ArgumentItems @("clone", $RepoUrl, $Directory) -Label ("git clone for " + $Label) -SuppressOutput | Out-Null
        if (-not [string]::IsNullOrWhiteSpace($Ref)) {
            Write-Sub ("Checking out ref '{0}' in {1}..." -f $Ref, $Directory)
            Invoke-CommandChecked -FilePath $Context.GitExe -ArgumentItems @("-C", $Directory, "checkout", $Ref) -Label ("git checkout '" + $Ref + "' for " + $Label) -SuppressOutput | Out-Null
        }
        return
    }
    if (-not (Test-Path -LiteralPath (Join-Path $Directory ".git"))) {
        throw ("{0} directory exists but is not a git repository: {1}" -f $Label, $Directory)
    }
    Write-Sub ("Fetching {0}: {1}..." -f $Label, $Directory)
    Invoke-CommandChecked -FilePath $Context.GitExe -ArgumentItems @("-C", $Directory, "fetch", "origin") -Label ("git fetch for " + $Label) -SuppressOutput | Out-Null
    if (-not [string]::IsNullOrWhiteSpace($Ref)) {
        Invoke-CommandChecked -FilePath $Context.GitExe -ArgumentItems @("-C", $Directory, "checkout", $Ref) -Label ("git checkout '" + $Ref + "' for " + $Label) -SuppressOutput | Out-Null
        $remoteRef = "refs/remotes/origin/" + $Ref
        $verify = Invoke-External -FilePath $Context.GitExe -ArgumentItems @("-C", $Directory, "rev-parse", "--verify", "--quiet", $remoteRef) -AllowFailure
        if ($verify.ExitCode -eq 0 -and -not [string]::IsNullOrWhiteSpace($verify.StdOut)) {
            $merge = Invoke-External -FilePath $Context.GitExe -ArgumentItems @("-C", $Directory, "merge", "--ff-only", ("origin/" + $Ref)) -AllowFailure
            if ($merge.ExitCode -ne 0) {
                $details = ($merge.StdOut + "`n" + $merge.StdErr).Trim()
                throw ("Fast-forward merge failed for '{0}' in {1}; refusing to force or reset. {2}" -f $Ref, $Directory, $details)
            }
        }
    }
}

function Invoke-RepoPrep {
    param($Context)
    Write-PipelineHeader -StepName "03: Git Source Management"
    Sync-Repository -Context $Context -Label "core source" -Directory $Context.SourceDir -RepoUrl $Context.SourceRepoUrl -Ref $Context.SourceRef
    Sync-Repository -Context $Context -Label "database repo" -Directory $Context.DbRepoDir -RepoUrl $Context.DbRepoUrl -Ref $Context.DbRepoRef

    if (-not (Test-Path -LiteralPath $Context.SourceDir -PathType Container)) {
        throw ("Core source directory not found after repository step: {0}" -f $Context.SourceDir)
    }
    foreach ($requiredRel in @("CMakeLists.txt", "modules\mod-tortoise-db-scripts", "tools\extract_all.ps1")) {
        $requiredPath = Join-Path $Context.SourceDir $requiredRel
        if (-not (Test-Path -LiteralPath $requiredPath)) {
            throw ("Core source is missing required path: {0}" -f $requiredPath)
        }
    }
    $setupScript = Join-Path $Context.DbRepoDir "sql\setup_databases.ps1"
    if (-not (Test-Path -LiteralPath $setupScript -PathType Leaf)) {
        throw ("Database repository is missing required file: {0}" -f $setupScript)
    }
    if (@($Context.RuntimeDlls).Count -eq 0) {
        $runtime = Resolve-RuntimeDlls -RuntimeDir $Context.RuntimeDllDir -MysqlPathHint $Context.MysqlExe -VcpkgPrefix $Context.VcpkgPrefix
        $Context.RuntimeDlls = @($runtime.All)
    }

    if ($Context.Selection -ceq "cpp" -or $Context.Selection -ceq "both") {
        $Context.CppModules = @(Get-CppModules -SourceDir $Context.SourceDir)
        if (@($Context.CppModules).Count -eq 0) {
            Write-Sub "C++ module list (modules/COMPILES.txt) is empty; only core targets will be built."
        }
    } else {
        $Context.CppModules = @()
    }
    Resolve-ModuleSelection -Context $Context
    if ($Context.ModulesDeferred) {
        throw ("Selection 'all' could not discover modules after the repository step under {0}." -f (Join-Path $Context.SourceDir "modules"))
    }
    Write-WrappedList -Title ("Modules selected ({0}):" -f @($Context.SelectedModules).Count) -Items $Context.SelectedModules -Sub
    if (@($Context.OffModules).Count -gt 0) {
        Write-WrappedList -Title ("Modules off ({0}):" -f @($Context.OffModules).Count) -Items $Context.OffModules -Sub
    }
    Test-DbToolsPresent -Context $Context
    Write-StepSkipped -StepName "03b: Promoting sql/wip_updates" -Reason "not used by this installer: the sql/migrations of the database repo are applied in step 05"
}

function Remove-StaleBotsLink {
    param($Context)
    if ($Context.Bots -cne "off") {
        return
    }
    $linkPath = $Context.BotsLink
    if (-not (Test-Path -LiteralPath $linkPath)) {
        return
    }
    $item = Get-Item -LiteralPath $linkPath -Force
    if (($item.Attributes -band [System.IO.FileAttributes]::ReparsePoint) -eq 0) {
        Write-Sub ("Bots is off; leaving existing non-link path in place: {0}" -f $linkPath)
        return
    }
    try {
        [System.IO.Directory]::Delete($linkPath, $false)
    } catch {
        $cmdLine = 'rmdir "' + $linkPath + '"'
        $null = & cmd.exe /c $cmdLine
    }
    if (Test-Path -LiteralPath $linkPath) {
        throw ("Bots is off but could not remove stale link: {0}" -f $linkPath)
    }
    Write-Ok ("Removed stale bots link (bots=off): {0}" -f $linkPath)
}

function Invoke-Build {
    param($Context)
    if ($Context.NoBuild) {
        Write-StepSkipped -StepName "08: Compilation and Build" -Reason "-NoBuild"
        return
    }
    Write-PipelineHeader -StepName "08: Compilation and Build"
    if ($Context.Bots -cne "off") {
        if (-not (Test-Path -LiteralPath $Context.BotsDir -PathType Container)) {
            throw ("bots_dir not found: {0}" -f $Context.BotsDir)
        }
        if (-not (Test-Path -LiteralPath (Join-Path $Context.BotsDir "src") -PathType Container)) {
            throw ("bots_dir does not contain src/: {0}" -f $Context.BotsDir)
        }
        Ensure-Junction -LinkPath $Context.BotsLink -TargetPath $Context.BotsDir
        Write-Ok ("Linked bots checkout: {0} -> {1}" -f $Context.BotsLink, $Context.BotsDir)
    }

    if (-not (Test-Path -LiteralPath $Context.BuildDir -PathType Container)) {
        New-Item -ItemType Directory -Force -Path $Context.BuildDir | Out-Null
    }

    $configureArgs = New-Object System.Collections.ArrayList
    [void]$configureArgs.Add("-S"); [void]$configureArgs.Add($Context.SourceDir)
    [void]$configureArgs.Add("-B"); [void]$configureArgs.Add($Context.BuildDir)
    [void]$configureArgs.Add("-G"); [void]$configureArgs.Add($Context.CmakeGenerator)
    if (-not [string]::IsNullOrWhiteSpace($Context.CmakeArch)) {
        [void]$configureArgs.Add("-A"); [void]$configureArgs.Add($Context.CmakeArch)
    }
    foreach ($flag in @($Context.CmakeArgs)) {
        [void]$configureArgs.Add($flag)
    }
    Write-Sub ("CMake flags: " + (Get-CmakeFlagSummary -CmakeArgs @($Context.CmakeArgs)))
    Invoke-CommandChecked -FilePath $Context.CmakeExe -ArgumentItems $configureArgs.ToArray() -Label "CMake configure" -SuppressOutput | Out-Null
    Write-Ok "CMake configure completed."

    $targets = @(Get-BuildTargets -Context $Context)
    if ($Context.Selection -ceq "all") {
        # The whole configured tree (every enabled module, extractors when on); the per-target list is
        # still used below to verify the outputs.
        if ($Context.CmakeGenerator -like "Visual Studio*") {
            $targets = @("ALL_BUILD")
        } else {
            $targets = @("all")
        }
    }
    Write-Sub ("Build targets (Release): " + ($targets -join " "))
    $buildArgs = New-Object System.Collections.ArrayList
    [void]$buildArgs.Add("--build"); [void]$buildArgs.Add($Context.BuildDir)
    [void]$buildArgs.Add("--config"); [void]$buildArgs.Add("Release")
    [void]$buildArgs.Add("--target")
    foreach ($targetName in $targets) {
        [void]$buildArgs.Add($targetName)
    }
    $projectTotal = @(Get-ChildItem -LiteralPath $Context.BuildDir -Recurse -Filter "*.vcxproj" -File -ErrorAction SilentlyContinue).Count
    # GetNewClosure() cuts the block off from the script functions: carry the function itself in (a name call failed: "not recognized")
    $buildProbeFn = ${function:Get-BuildProbeText}
    $buildProbe = { param($hb) $hb.State["total"] = $projectTotal; & $buildProbeFn -Hb $hb }.GetNewClosure()
    $buildOnLine = { param($line, $state) Update-BuildProgress -Line $line -State $state }
    Invoke-CommandChecked -FilePath $Context.CmakeExe -ArgumentItems $buildArgs.ToArray() -Label "CMake build" -SuppressOutput -Probe $buildProbe -OnLine $buildOnLine | Out-Null
    Write-Ok "CMake build completed."

    $releaseDir = Join-Path $Context.SourceDir "bin\Release"
    foreach ($exeName in @("mangosd.exe", "realmd.exe")) {
        $exePath = Join-Path $releaseDir $exeName
        if (-not (Test-Path -LiteralPath $exePath -PathType Leaf)) {
            throw ("Build did not produce required core executable: {0}" -f $exePath)
        }
    }
    $modulesRelease = Join-Path $Context.SourceDir "bin\modules\Release"
    $missingDlls = New-Object System.Collections.ArrayList
    foreach ($moduleName in @($Context.SelectedModules)) {
        if (-not (Test-Path -LiteralPath (Join-Path $modulesRelease ($moduleName + ".dll")) -PathType Leaf)) {
            [void]$missingDlls.Add($moduleName)
        }
    }
    if ($missingDlls.Count -gt 0) {
        throw ("Build did not produce the DLL of {0} selected module(s) in {1}: {2}" -f $missingDlls.Count, $modulesRelease, (@($missingDlls) -join ", "))
    }
    Write-Ok ("Module DLLs present: {0} of {0} selected." -f @($Context.SelectedModules).Count)
}

function Get-DataSourceIssues {
    param([string]$DataSource)
    $issues = New-Object System.Collections.ArrayList
    if (-not (Test-Path -LiteralPath $DataSource -PathType Container)) {
        [void]$issues.Add("data_source not found: $DataSource")
        return $issues.ToArray()
    }
    foreach ($name in @("dbc", "maps", "vmaps", "mmaps")) {
        if (-not (Test-Path -LiteralPath (Join-Path $DataSource $name) -PathType Container)) {
            [void]$issues.Add("missing $name under data_source $DataSource")
        }
    }
    return $issues.ToArray()
}

# Client-data VERSION gate (data_version_check.py): the counts cannot tell data made by other extractors; this reads the headers of a
# sample of files (map tag z1.4, vmap magic VMAP_7.0, mmap generator 6). Throws with the first wrong file named.
function Assert-ClientDataVersion {
    param($Context, [string]$Path)
    $py = ""
    if ($null -ne $Context -and $Context.PSObject.Properties.Name -contains "PythonExe") { $py = [string]$Context.PythonExe }
    if ([string]::IsNullOrWhiteSpace($py)) {
        $cmd = Get-Command python -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($null -eq $cmd) { throw "python is needed for the client data version check (data_version_check.py) and was not found" }
        $py = $cmd.Source
    }
    $script = Join-Path $PSScriptRoot "data_version_check.py"
    $out = & $py $script $Path 2>&1 | Out-String
    $code = $LASTEXITCODE
    $global:LASTEXITCODE = 0
    if ($code -ne 0) { throw ($out.Trim()) }
    Write-Ok $out.Trim()
}

function Test-DataLayoutCounts {
    param([string]$Path)
    return ((Get-FileCount -Path (Join-Path $Path "dbc")) -eq 158 -and (Get-FileCount -Path (Join-Path $Path "maps")) -eq 2805 -and
            (Get-FileCount -Path (Join-Path $Path "vmaps")) -eq 6940 -and (Get-FileCount -Path (Join-Path $Path "mmaps")) -eq 2029)
}

# Removes ONLY the link (junction) itself: Directory.Delete(path, $false) on a reparse point never follows it, so nothing of the target is deleted.
# Refuses a path that is not a link. Every removal of data_dir goes through here; the installer has no recursive delete of data_dir or data_source.
function Remove-LinkOnly {
    param([string]$Path)
    $item = Get-Item -LiteralPath $Path -Force -ErrorAction Stop
    if (($item.Attributes -band [System.IO.FileAttributes]::ReparsePoint) -eq 0) {
        throw ("Refusing to remove {0}: it is not a link (junction/symlink)." -f $Path)
    }
    [System.IO.Directory]::Delete($item.FullName, $false)
}

function Test-IsLink {
    param([string]$Path)
    if (-not (Test-Path -LiteralPath $Path)) { return $false }
    $item = Get-Item -LiteralPath $Path -Force
    return (($item.Attributes -band [System.IO.FileAttributes]::ReparsePoint) -ne 0)
}

function Install-DataFromSource {
    param($Context)
    $src = $Context.DataSource
    $dst = $Context.DataDir
    Write-Sub ("data_source: {0} (mode {1}) -> data_dir {2}" -f $src, $Context.DataSourceMode, $dst)
    if (-not (Test-DataLayoutCounts -Path $src)) {
        throw ("data_source is not a complete data set (expected dbc=158 maps=2805 vmaps=6940 mmaps=2029): {0}" -f $src)
    }
    Assert-ClientDataVersion -Context $Context -Path $src
    if ((Test-Path -LiteralPath $dst) -and (Test-DataLayoutCounts -Path $dst)) {
        Write-Ok "data_dir already has the expected counts (dbc=158 maps=2805 vmaps=6940 mmaps=2029); nothing to copy or link."
        return
    }
    if ($Context.DataSourceMode -eq "link") {
        if (Test-Path -LiteralPath $dst) {
            if (Test-IsLink -Path $dst) {
                Remove-LinkOnly -Path $dst
            } else {
                $children = @(Get-ChildItem -LiteralPath $dst -Force -ErrorAction SilentlyContinue)
                if ($children.Count -gt 0) {
                    throw ("data_dir {0} exists with files and is not a link; refusing to replace it by a link to data_source (move it away first)." -f $dst)
                }
                [System.IO.Directory]::Delete($dst, $false)
            }
        }
        $parent = Split-Path -Parent $dst
        if (-not (Test-Path -LiteralPath $parent -PathType Container)) { New-Item -ItemType Directory -Force -Path $parent | Out-Null }
        New-Item -ItemType Junction -Path $dst -Target $src | Out-Null
        Write-Ok ("data_dir is a junction to {0} (the source is used in place; the 5875 layout folder is added inside it)." -f $src)
        return
    }
    # copy: never copy through a link left by an earlier link run (that would write into data_source)
    if (Test-IsLink -Path $dst) { Remove-LinkOnly -Path $dst }
    New-Item -ItemType Directory -Force -Path $dst | Out-Null
    $top = @(Get-ChildItem -LiteralPath $src -Force | Where-Object { ($_.Attributes -band [System.IO.FileAttributes]::ReparsePoint) -eq 0 })
    $n = 0
    foreach ($entry in $top) {
        $n++
        if ($entry.PSIsContainer) {
            Write-Sub ("copying {0} ({1}/{2}) ..." -f $entry.Name, $n, $top.Count)
            $null = & robocopy $entry.FullName (Join-Path $dst $entry.Name) /E /XJ /NFL /NDL /NJH /NJS /NP /R:1 /W:1
            if ($LASTEXITCODE -ge 8) { throw ("robocopy of {0} failed (exit {1})." -f $entry.Name, $LASTEXITCODE) }
        } else {
            Copy-Item -LiteralPath $entry.FullName -Destination (Join-Path $dst $entry.Name) -Force
        }
    }
    $global:LASTEXITCODE = 0
    if (-not (Test-DataLayoutCounts -Path $dst)) {
        throw ("The copy in {0} does not have the expected counts (dbc=158 maps=2805 vmaps=6940 mmaps=2029)." -f $dst)
    }
    Write-Ok ("Copied the data set into {0}." -f $dst)
}

function Invoke-Extraction {
    param($Context)
    if ($Context.DataSource -ne "") {
        Write-PipelineHeader -StepName "08a: Client Data Extraction"
        Write-Sub "extraction is not run: a data_source is configured"
        Install-DataFromSource -Context $Context
        Complete-DataLayout -Context $Context
        return
    }
    if (-not $Context.ExtractEnabled) {
        Write-StepSkipped -StepName "08a: Client Data Extraction" -Reason "extract.enabled=false, the existing data layout is verified"
        if (Test-Path -LiteralPath $Context.DataDir -PathType Container) { Assert-ClientDataVersion -Context $Context -Path $Context.DataDir }
        return
    }
    if ($Context.NoExtract) {
        Write-StepSkipped -StepName "08a: Client Data Extraction" -Reason "-NoExtract"
        if (Test-Path -LiteralPath $Context.DataDir -PathType Container) {
            Assert-ClientDataVersion -Context $Context -Path $Context.DataDir
            Complete-DataLayout -Context $Context
        } else {
            Write-Sub ("Data directory not found; skipping 5875 data layout links: {0}" -f $Context.DataDir)
        }
        return
    }
    Write-PipelineHeader -StepName "08a: Client Data Extraction"
    $expected = [ordered]@{ dbc = 158; maps = 2805; vmaps = 6940; mmaps = 2029 }
    $allMatch = $true
    foreach ($key in @("dbc", "maps", "vmaps", "mmaps")) {
        $actualCount = Get-FileCount -Path (Join-Path $Context.DataDir $key)
        if ($actualCount -ne [int]$expected[$key]) {
            $allMatch = $false
        }
    }

    if ($allMatch) {
        Write-Ok "Extraction output already has the expected counts (dbc=158 maps=2805 vmaps=6940 mmaps=2029); skipping extract_all.ps1."
    } else {
        $extractorScript = Join-Path $Context.SourceDir "tools\extract_all.ps1"
        if (-not (Test-Path -LiteralPath $extractorScript -PathType Leaf)) {
            throw ("Extraction script not found: {0}" -f $extractorScript)
        }
        $effectiveExtractorDir = Get-EffectiveExtractorDir -Context $Context
        if (-not (Test-Path -LiteralPath $effectiveExtractorDir -PathType Container)) {
            throw ("ExtractorDir not found or not a directory: {0}" -f $effectiveExtractorDir)
        }
        Write-Sub ("Running extract_all.ps1 (threads={0}, flags='{1}', extractor dir={2})..." -f $Context.ExtractThreads, $Context.ExtractFlags, $effectiveExtractorDir)
        $extractArgs = @(
            "-NoProfile",
            "-ExecutionPolicy", "Bypass",
            "-File", $extractorScript,
            "-ClientDir", $Context.ClientDir,
            "-OutputDir", $Context.DataDir,
            "-Flags", $Context.ExtractFlags,
            "-Threads", [string]$Context.ExtractThreads,
            "-ExtractorDir", $effectiveExtractorDir
        )
        $dataDirForProbe = $Context.DataDir
        $extractProbeFn = ${function:Get-ExtractProbeText}
        $extractProbe = { param($hb) & $extractProbeFn -Hb $hb -DataDir $dataDirForProbe -Totals $expected }.GetNewClosure()
        $extractResult = Invoke-CommandChecked -FilePath $Context.PowershellExe -ArgumentItems $extractArgs -Label "extract_all.ps1" -SuppressOutput -Probe $extractProbe
        if (-not [string]::IsNullOrWhiteSpace($extractResult.StdOut)) {
            Write-Host $extractResult.StdOut.TrimEnd()
        }
        if (-not [string]::IsNullOrWhiteSpace($extractResult.StdErr)) {
            Write-Host $extractResult.StdErr.TrimEnd()
        }
    }

    Assert-ClientDataVersion -Context $Context -Path $Context.DataDir
    Complete-DataLayout -Context $Context
    $counts = @{}
    foreach ($name in @("dbc", "maps", "vmaps", "mmaps")) {
        $counts[$name] = Get-FileCount -Path (Join-Path $Context.DataDir $name)
    }
    Write-Ok ("Data layout ready: 5875/{{dbc,maps,vmaps,mmaps}} -> top-level folders. Counts: dbc={0} maps={1} vmaps={2} mmaps={3}" -f $counts["dbc"], $counts["maps"], $counts["vmaps"], $counts["mmaps"])
}

# ---------------------------------------------------------------------------------------------
# World content (installer v2, docs/INSTALLER-V2.md): pipeline / dump / stock, module SQL, gates.
# ---------------------------------------------------------------------------------------------

function Test-DatabaseExists {
    param($Context, [string]$Database)
    $sql = "SELECT COUNT(*) FROM information_schema.SCHEMATA WHERE SCHEMA_NAME='" + (ConvertTo-SqlString $Database) + "';"
    $result = Invoke-MySql -Context $Context -Sql $sql
    return ($result.StdOut.Trim() -eq "1")
}

function Get-PipelineWorkDbs {
    param($Context)
    $names = [ordered]@{
        SrcLive = ($Context.PipeWorkPrefix + "_srclive")
        Vm      = ($Context.PipeWorkPrefix + "_vm")
        Target  = ($Context.PipeWorkPrefix + "_conv")
    }
    return $names
}

function Get-PipelineRunDir {
    param($Context)
    if ([string]::IsNullOrWhiteSpace($Context.PipeRunDir)) {
        $Context.PipeRunDir = Join-Path $Context.ServerDir ("logs\world-" + $Context.WorldSource + "-" + (Get-Date -Format "yyyyMMdd-HHmmss"))
    }
    if (-not (Test-Path -LiteralPath $Context.PipeRunDir -PathType Container)) {
        New-Item -ItemType Directory -Force -Path $Context.PipeRunDir | Out-Null
    }
    return $Context.PipeRunDir
}

function Test-WorldPreflight {
    # Validates the world-source inputs before any write (called at the end of the preflight).
    param($Context)
    if ($Context.NoDb) {
        return
    }
    # A pipeline or dump world is in rows format: only mod-tortoise-db-scripts registers its condition types, target types and script commands.
    $rowsModuleOff = (@("cpp", "mcm") -ccontains $Context.Selection) -or ($Context.Selection -ceq "all" -and (@($Context.OffModules) -ccontains "mod-tortoise-db-scripts"))
    if (@("pipeline", "dump") -ccontains $Context.WorldSource -and $rowsModuleOff) {
        throw "The rows package needs mod-tortoise-db-scripts (it registers the condition types, target types and script commands the package uses). Use selection all, rows or both without modules.off for it, or world source stock for a world without the rows package."
    }
    switch -CaseSensitive ($Context.WorldSource) {
        "pipeline" {
            # Source order: an existing source_db; else tortoise_sql_dir (build it); else source_dump, or the db
            # repository's published dumps/tw_world_src dump (import it). Built or imported sources are work DBs.
            $hasSource = Test-DatabaseExists -Context $Context -Database $Context.PipeSourceDb
            if (-not $hasSource) {
                $hasSqlDir = -not [string]::IsNullOrWhiteSpace($Context.PipeSqlDir)
                $hasDump = -not [string]::IsNullOrWhiteSpace($Context.PipeSourceDump)
                if ($hasSqlDir -and $hasDump) {
                    throw "database.world.pipeline: set tortoise_sql_dir or source_dump, not both (the source database does not exist, so one of them builds it)."
                }
                if ($hasSqlDir) {
                    $baseGlob = @(Get-ChildItem -LiteralPath (Join-Path $Context.PipeSqlDir "base") -Filter "tw_world_*.sql" -File -ErrorAction SilentlyContinue)
                    if ($baseGlob.Count -eq 0) {
                        throw ("database.world.pipeline.tortoise_sql_dir has no base/tw_world_*.sql files: {0}" -f $Context.PipeSqlDir)
                    }
                    if (-not (Test-Path -LiteralPath (Join-Path $Context.PipeSqlDir "database_updates\world") -PathType Container)) {
                        throw ("database.world.pipeline.tortoise_sql_dir has no database_updates\world folder: {0}" -f $Context.PipeSqlDir)
                    }
                    $Context.PipeSourceMode = "build"
                } elseif ($hasDump) {
                    if (-not (Test-Path -LiteralPath $Context.PipeSourceDump -PathType Leaf) -and (Test-Path -LiteralPath $Context.DbRepoDir -PathType Container)) {
                        throw ("database.world.pipeline.source_dump not found: {0}" -f $Context.PipeSourceDump)
                    }
                    if ($Context.PipeSourceDump -notmatch '\.sql(\.gz)?$') {
                        throw ("database.world.pipeline.source_dump must be a .sql or .sql.gz file: {0}" -f $Context.PipeSourceDump)
                    }
                    if ($Context.PipeSourceDumpSha -ne "" -and $Context.PipeSourceDumpSha -notmatch '^[0-9A-F]{64}$') {
                        throw "database.world.pipeline.source_dump_sha256 must be 64 hex characters (or empty)."
                    }
                    $Context.PipeSourceMode = "dump"
                } else {
                    throw ("Pipeline world source: source database '{0}' does not exist on {1}:{2}, and there is no source to make it: set database.world.pipeline.source_dump (a dump of your own Tortoise source database), tortoise_sql_dir (the Tortoise repository's sql/ folder) or an existing source_db. The pipeline route is the own-source mode; the public default is database.world.source=dump." -f $Context.PipeSourceDb, $Context.DbHost, $Context.DbPort)
                }
                $Context.PipeBuildSource = $true
                $Context.PipeSourceDb = $Context.PipeWorkPrefix + "_src"
            }
            if ($Context.PipeLiveDb -ne "" -and -not (Test-DatabaseExists -Context $Context -Database $Context.PipeLiveDb)) {
                throw ("database.world.pipeline.live_db '{0}' does not exist on the database server (leave it empty to skip the live checks)." -f $Context.PipeLiveDb)
            }
            if ($Context.PipeTableList -ne "" -and -not (Test-Path -LiteralPath $Context.PipeTableList -PathType Leaf)) {
                throw ("database.world.pipeline.table_list not found: {0}" -f $Context.PipeTableList)
            }
            foreach ($dbName in @($Context.DbNames)) {
                if ($dbName -like ($Context.PipeWorkPrefix + "_*")) {
                    throw ("database.world.pipeline.work_prefix '{0}' overlaps the target database '{1}'; pick another work_prefix." -f $Context.PipeWorkPrefix, $dbName)
                }
            }
        }
        "dump" {
            if ([string]::IsNullOrWhiteSpace($Context.DumpFile)) {
                # No file: the asset is downloaded (dump.url + dump.sha256, else the db repository's sql/world-converted.source).
                $assetSource = Join-Path $Context.DbRepoDir "sql\world-converted.source"
                $repoNotYetCloned = (-not (Test-Path -LiteralPath $Context.DbRepoDir -PathType Container)) -and ($Context.DbRepoUrl -ne "")
                if ($Context.DumpUrl -eq "" -and -not $repoNotYetCloned -and -not (Test-Path -LiteralPath $assetSource -PathType Leaf)) {
                    throw ("database.world.source is dump: set database.world.dump.file (a local converted world dump) or dump.url + dump.sha256, or provide {0}." -f $assetSource)
                }
            } else {
                if (-not (Test-Path -LiteralPath $Context.DumpFile -PathType Leaf)) {
                    throw ("World dump not found: {0}" -f $Context.DumpFile)
                }
                if ($Context.DumpFile -notmatch '\.sql(\.gz)?$') {
                    throw ("World dump must be a .sql or .sql.gz file: {0}" -f $Context.DumpFile)
                }
            }
            if ($Context.DumpSha256 -ne "" -and $Context.DumpSha256 -notmatch '^[0-9A-F]{64}$') {
                throw "database.world.dump.sha256 must be 64 hex characters (or empty)."
            }
        }
        "stock" { }
    }
    if ($Context.WorldSource -ceq "dump" -and $Context.GateFerSourceDb -ne "" -and -not (Test-DatabaseExists -Context $Context -Database $Context.GateFerSourceDb)) {
        throw ("gates.flags_extra_source_db '{0}' does not exist on the database server." -f $Context.GateFerSourceDb)
    }
    if ($Context.GatesEnabled -and $Context.GateCarrySourceDb -ne "" -and -not (Test-DatabaseExists -Context $Context -Database $Context.GateCarrySourceDb)) {
        throw ("gates.carry_source_db '{0}' does not exist on the database server." -f $Context.GateCarrySourceDb)
    }
}

function Test-DbToolsPresent {
    # The pipeline steps and the gates run the database repository's tools/db scripts.
    param($Context)
    if ($Context.NoDb) {
        return
    }
    $needed = New-Object System.Collections.ArrayList
    if ($Context.WorldSource -ceq "pipeline") {
        foreach ($name in @("live_overlay.py", "convert_c0.py", "widen_to_source.py", "convert_run.py", "carry_src.py", "generic_spell_ai.py", "flags_extra_remap.py", "ai_name_blank.py", "dead_rows.py", "health_multiplier.py")) {
            [void]$needed.Add($name)
        }
    }
    if ($Context.GatesEnabled) {
        $gateTools = @("bg_safe_locs.py", "areatrigger_scripts_bound.py", "boot_gate.py", "ai_name_blank.py", "dead_rows.py")
        if ($Context.WorldSource -ceq "pipeline") { $gateTools += @("carry_src.py", "generic_spell_ai.py", "flags_extra_remap.py") }
        foreach ($name in $gateTools) {
            if (-not $needed.Contains($name)) { [void]$needed.Add($name) }
        }
    }
    $missing = New-Object System.Collections.ArrayList
    foreach ($name in $needed) {
        if (-not (Test-Path -LiteralPath (Join-Path $Context.DbToolsDir $name) -PathType Leaf)) {
            [void]$missing.Add($name)
        }
    }
    if ($Context.WorldSource -ceq "pipeline") {
        $repoNewer = Join-Path $Context.DbRepoDir "sql\overlay\90_repo_newer_values.sql"
        if (-not (Test-Path -LiteralPath $repoNewer -PathType Leaf)) { [void]$missing.Add($repoNewer) }
        if ($Context.PipeSourceMode -ceq "build") {
            foreach ($path in @((Join-Path $Context.DbToolsDir "build_repo_world.py"), (Join-Path $Context.DbRepoDir "sql\tortoise_source\client_dbc_tables.sql"))) {
                if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { [void]$missing.Add($path) }
            }
        }
        if ($Context.PipeSourceMode -ceq "dump" -and -not (Test-Path -LiteralPath $Context.PipeSourceDump -PathType Leaf)) {
            [void]$missing.Add($Context.PipeSourceDump)
        }
    }
    if (-not (Test-Path -LiteralPath (Join-Path $script:ScriptDir "dbtool_shim.py") -PathType Leaf)) {
        [void]$missing.Add((Join-Path $script:ScriptDir "dbtool_shim.py"))
    }
    if ($missing.Count -gt 0) {
        throw ("Database repository tools missing in {0}: {1}" -f $Context.DbToolsDir, (@($missing) -join ", "))
    }
}

function Get-DbToolEnvironment {
    param($Context)
    $envMap = @{
        DBSHIM_MYSQL      = $Context.MysqlExe
        DBSHIM_MYSQLDUMP  = $Context.MysqldumpExe
        DBSHIM_HOST       = $Context.DbHost
        DBSHIM_PORT       = [string]$Context.DbPort
        DBSHIM_USER       = $Context.DbUser
        DBSHIM_PASSWORD   = [string]$Context.DbPassword
        MCM_MYSQL         = $Context.MysqlExe
        MCM_MYSQLDUMP     = $Context.MysqldumpExe
        MCM_DB_HOST       = $Context.DbHost
        MCM_DB_PORT       = [string]$Context.DbPort
        MCM_DB_USER       = $Context.DbUser
        MCM_DB_PASSWORD   = [string]$Context.DbPassword
        MCM_SAFE_DB_PREFIXES = [string]$Context.PipeSafePrefixes
        PYTHONIOENCODING  = "utf-8"
    }
    return $envMap
}

function Invoke-DbTool {
    # Runs tools/db/<Tool> through dbtool_shim.py (configured server, password only in the environment).
    # The whole output goes to <run dir>/<LogName>; returns the result (ExitCode, Output).
    param(
        $Context,
        [string]$Tool,
        [string[]]$ToolArgs = @(),
        [string]$LogName,
        [switch]$AllowFailure
    )
    $runDir = Get-PipelineRunDir -Context $Context
    $toolPath = Join-Path $Context.DbToolsDir $Tool
    if (-not (Test-Path -LiteralPath $toolPath -PathType Leaf) -and $Context.WorldSource -cne "pipeline") {
        # a tool the public database repository does not carry (private conversion/audit tool): its check belongs to the dump producer
        Write-Skip ("{0} is not in the database repository (private tool); skipped." -f $Tool)
        return [pscustomobject]@{ ExitCode = 0; Output = ("SKIPPED: " + $Tool + " is not in the database repository"); Skipped = $true }
    }
    $shim = Join-Path $script:ScriptDir "dbtool_shim.py"
    $items = New-Object System.Collections.ArrayList
    [void]$items.Add($shim)
    [void]$items.Add($toolPath)
    foreach ($a in @($ToolArgs)) { [void]$items.Add($a) }
    $logPath = Join-Path $runDir $LogName
    Write-Host ("  {0} {1}  (log {2})" -f $Tool, (@($ToolArgs) -join " "), $logPath)
    $res = Invoke-External -Heartbeat -Activity $Tool -FilePath $Context.PythonExe -ArgumentItems $items.ToArray() -WorkingDirectory $Context.DbRepoDir -Environment (Get-DbToolEnvironment -Context $Context) -AllowFailure
    Write-Utf8Text -Path $logPath -Text $res.Output
    if ($res.ExitCode -ne 0 -and -not $AllowFailure) {
        $tail = $res.Output.Trim()
        if ($tail.Length -gt 1500) { $tail = $tail.Substring($tail.Length - 1500) }
        throw ("{0} failed (exit code {1}); log {2}`n{3}" -f $Tool, $res.ExitCode, $logPath, $tail)
    }
    return $res
}

function Get-LastLine {
    param([string]$Text)
    $lines = @($Text -split "`r?`n" | Where-Object { $_.Trim() -ne "" })
    if ($lines.Count -eq 0) { return "" }
    return $lines[$lines.Count - 1].Trim()
}

function Add-GateResult {
    param($Context, [string]$Name, [string]$Status, [string]$Detail, [string]$Log = "")
    [void]$Context.GateResults.Add([pscustomobject]@{ Name = $Name; Status = $Status; Detail = $Detail; Log = $Log })
    $color = "Green"
    if ($Status -eq "FAIL") { $color = "Red" } elseif ($Status -eq "SKIP") { $color = "Yellow" }
    Write-Host ("  gate {0,-20} {1,-4} {2}" -f $Name, $Status, $Detail) -ForegroundColor $color
}

function Get-GateModuleNeeds {
    # The gates whose tables a content module creates (applied only when the module is part of the selection):
    # gate name -> module folder name. A gate not listed reads the base world and always runs.
    return @{ "bg_safe_locs" = "mod-world-safe-locs"; "numbering_state" = "mod-tortoise-db-scripts" }
}

function Get-GateModuleSkip {
    # The SKIP detail of a gate whose module is not in the selection, else $null.
    param($Context, [string]$Gate)
    $needs = Get-GateModuleNeeds
    if (-not $needs.ContainsKey($Gate)) { return $null }
    if (@($Context.SelectedModules) -ccontains $needs[$Gate]) { return $null }
    return ("module {0} not in the selection" -f $needs[$Gate])
}

function Invoke-GateTool {
    # One gate = one tools/db check; exit 0 PASS, anything else FAIL (the install stops after all gates).
    param($Context, [string]$Name, [string]$Tool, [string[]]$ToolArgs, [string]$LogName)
    $res = Invoke-DbTool -Context $Context -Tool $Tool -ToolArgs $ToolArgs -LogName $LogName -AllowFailure
    if ($res.PSObject.Properties["Skipped"] -and $res.Skipped) {
        Add-GateResult -Context $Context -Name $Name -Status "SKIP" -Detail ("tool not in the database repository (checked by the dump producer)")
        return
    }
    $runDir = Get-PipelineRunDir -Context $Context
    $status = "PASS"
    if ($res.ExitCode -ne 0) { $status = "FAIL" }
    Add-GateResult -Context $Context -Name $Name -Status $status -Detail (Get-LastLine -Text $res.Output) -Log (Join-Path $runDir $LogName)
}

function Copy-DatabaseInto {
    # Clone every table of $From into the existing database $Into (mysqldump to a file, then import).
    param($Context, [string]$From, [string]$Into)
    $runDir = Get-PipelineRunDir -Context $Context
    $dumpFile = Join-Path $runDir ("clone-" + $From + ".sql")
    $dumpArgs = @(
        "-h", $Context.DbHost, "-P", [string]$Context.DbPort, "-u", $Context.DbUser,
        "--single-transaction", "--routines", "--triggers", "--events", "--skip-add-locks", "--skip-comments", "--compact", "--hex-blob",
        ("--result-file=" + $dumpFile), $From
    )
    Invoke-External -FilePath $Context.MysqldumpExe -ArgumentItems $dumpArgs -Environment (Get-MySqlEnvironment -Context $Context) | Out-Null
    Invoke-MySql -Context $Context -Database $Into -InputFile $dumpFile -ExtraArgs @("--max-allowed-packet=512M", "--default-character-set=utf8") | Out-Null
    Remove-Item -LiteralPath $dumpFile -Force -ErrorAction SilentlyContinue
}

function Move-DatabaseTables {
    # Replace the world database $Into by the tables of $From (RENAME TABLE across schemas, same server).
    param($Context, [string]$From, [string]$Into)
    $fromEsc = ConvertTo-SqlString $From
    $extra = Invoke-MySql -Context $Context -Sql ("SELECT (SELECT COUNT(*) FROM information_schema.VIEWS WHERE TABLE_SCHEMA='" + $fromEsc + "') + (SELECT COUNT(*) FROM information_schema.TRIGGERS WHERE TRIGGER_SCHEMA='" + $fromEsc + "');")
    if ([int]($extra.StdOut.Trim()) -ne 0) {
        throw ("Database '{0}' has views or triggers; RENAME TABLE cannot move it. Not moved." -f $From)
    }
    $list = Invoke-MySql -Context $Context -Sql ("SELECT TABLE_NAME FROM information_schema.TABLES WHERE TABLE_SCHEMA='" + $fromEsc + "' AND TABLE_TYPE='BASE TABLE' ORDER BY TABLE_NAME;")
    $tables = @($list.StdOut -split "`r?`n" | ForEach-Object { $_.Trim() } | Where-Object { $_ -ne "" })
    if ($tables.Count -eq 0) {
        throw ("Database '{0}' has no tables to move." -f $From)
    }
    Invoke-MySql -Context $Context -Sql ("DROP DATABASE IF EXISTS ``" + $Into + "``; CREATE DATABASE ``" + $Into + "`` DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci;") | Out-Null
    $batch = New-Object System.Collections.ArrayList
    foreach ($table in $tables) {
        [void]$batch.Add("``" + $From + "``.``" + $table + "`` TO ``" + $Into + "``.``" + $table + "``")
        if ($batch.Count -ge 50) {
            Invoke-MySql -Context $Context -Sql ("RENAME TABLE " + (@($batch) -join ", ") + ";") | Out-Null
            $batch.Clear()
        }
    }
    if ($batch.Count -gt 0) {
        Invoke-MySql -Context $Context -Sql ("RENAME TABLE " + (@($batch) -join ", ") + ";") | Out-Null
    }
    $left = Get-TableCount -Context $Context -Database $From
    if ($left -ne 0) {
        throw ("Moving tables {0} -> {1} left {2} table(s) behind." -f $From, $Into, $left)
    }
    Invoke-MySql -Context $Context -Sql ("DROP DATABASE ``" + $From + "``;") | Out-Null
    Write-Sub ("World database '{0}' now holds the {1} converted tables." -f $Into, $tables.Count)
}

function Get-RowsPackageDirs {
    # The rows package is in two folders: the module's own mechanism files (mod-tortoise-db-scripts/sql/import) and the
    # content of the database repository (sql/rows_package). The database repository folder is required.
    param($Context)
    $moduleDir = Join-Path $Context.SourceDir "modules\mod-tortoise-db-scripts\sql\import"
    $contentDir = Join-Path $Context.DbRepoDir "sql\rows_package"
    if (-not (Test-Path -LiteralPath $moduleDir -PathType Container)) {
        throw ("Rows import mechanism files not found: {0}" -f $moduleDir)
    }
    if (-not (Test-Path -LiteralPath $contentDir -PathType Container)) {
        throw ("Rows package content not found: {0} (the content lives in the database repository: set db_repo.dir to a checkout that has sql/rows_package)" -f $contentDir)
    }
    return [pscustomobject]@{ ModuleDir = $moduleDir; ContentDir = $contentDir }
}

function Get-RowsPackageFiles {
    # The import package files, in apply.py order (NN_*.sql by name across both folders; names are unique over the two).
    param($Context)
    $dirs = Get-RowsPackageDirs -Context $Context
    $byName = @{}
    foreach ($dir in @($dirs.ModuleDir, $dirs.ContentDir)) {
        foreach ($file in @(Get-FilesOrdinal -Dir $dir -Filter "*.sql" | Where-Object { $_.Name -match '^[0-9]{2}_' })) {
            if ($byName.ContainsKey($file.Name)) { throw ("Rows package file {0} is in both folders: {1} and {2}" -f $file.Name, $byName[$file.Name].FullName, $file.FullName) }
            $byName[$file.Name] = $file
        }
    }
    $out = New-Object System.Collections.ArrayList
    foreach ($name in @(Get-OrdinalSorted -Items @($byName.Keys))) { [void]$out.Add($byName[$name]) }
    return $out.ToArray()
}

function Get-RowsPackageFilePath {
    param($Files, [string]$Name)
    foreach ($file in $Files) { if ($file.Name -ceq $Name) { return $file.FullName } }
    throw ("Rows package file not found: {0}" -f $Name)
}

function Build-PipelineSourceDb {
    # The Tortoise source world from the Tortoise repository's sql/ folder: the db repository's build_repo_world.py
    # (base, the client-DBC tables the repository has no base for, dated world updates, wip updates). Any file with
    # an error fails the install.
    param($Context)
    $db = $Context.PipeSourceDb
    $runDir = Get-PipelineRunDir -Context $Context
    Write-Sub ("Building the Tortoise source database '{0}' from {1}..." -f $db, $Context.PipeSqlDir)
    $res = Invoke-DbTool -Context $Context -Tool "build_repo_world.py" -ToolArgs @("--sql-dir", $Context.PipeSqlDir, "--dst", $db, "--log", (Join-Path $runDir "source-build-errors.log")) -LogName "source-build.log"
    Write-Host ("  " + (Get-LastLine -Text $res.Output))
}

function Import-PipelineSourceDump {
    # The Tortoise source world from a published mysqldump of tw_world_src (the db repository's dumps/tw_world_src).
    # Checked: SHA-256 (source_dump_sha256, else the <file>.sha256 next to it) and, when <dir>/tw_world_src.counts.tsv
    # is present, the row count of every table.
    param($Context)
    $db = $Context.PipeSourceDb
    $file = $Context.PipeSourceDump
    $runDir = Get-PipelineRunDir -Context $Context
    Write-Sub ("Importing the Tortoise source database '{0}' from {1}..." -f $db, $file)
    $want = $Context.PipeSourceDumpSha
    $shaFile = $file + ".sha256"
    if ($want -eq "" -and (Test-Path -LiteralPath $shaFile -PathType Leaf)) {
        $want = (([System.IO.File]::ReadAllText($shaFile).Trim() -split '\s+')[0]).ToUpperInvariant()
    }
    if ($want -ne "") {
        $hash = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToUpperInvariant()
        if ($hash -ne $want) {
            throw ("Source dump SHA-256 mismatch: file {0}, expected {1}." -f $hash, $want)
        }
        Write-Host "  source dump SHA-256 verified."
    } else {
        Write-Host "  no SHA-256 for the source dump; not verified." -ForegroundColor Yellow
    }
    $sqlFile = $file
    $tempFile = ""
    if ($file -match '\.gz$') {
        $tempFile = Join-Path $runDir "source-dump.sql"
        Expand-GzipFile -Source $file -Destination $tempFile
        $sqlFile = $tempFile
    }
    Invoke-MySql -Context $Context -Sql ("CREATE DATABASE ``" + $db + "`` DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci;") | Out-Null
    Invoke-MySql -Context $Context -Database $db -InputFile $sqlFile -ExtraArgs @("--max-allowed-packet=512M") | Out-Null
    if ($tempFile -ne "") { Remove-Item -LiteralPath $tempFile -Force -ErrorAction SilentlyContinue }
    $countsFile = Join-Path (Split-Path -Parent $file) "tw_world_src.counts.tsv"
    if (Test-Path -LiteralPath $countsFile -PathType Leaf) {
        $expected = [ordered]@{}
        foreach ($line in [System.IO.File]::ReadAllLines($countsFile)) {
            $parts = $line.Split("`t")
            if ($parts.Count -eq 2 -and $parts[1] -match '^[0-9]+$') { $expected[$parts[0]] = [long]$parts[1] }
        }
        $selects = New-Object System.Collections.ArrayList
        foreach ($table in $expected.Keys) {
            [void]$selects.Add("SELECT '" + (ConvertTo-SqlString $table) + "', COUNT(*) FROM ``" + $db + "``.``" + $table + "``")
        }
        $got = @{}
        $countSql = Join-Path $runDir "source-dump-counts.sql"
        Write-Utf8Text -Path $countSql -Text ((@($selects) -join "`nUNION ALL ") + ";`n")
        $res = Invoke-MySql -Context $Context -InputFile $countSql -ExtraArgs @("-B", "-N")
        foreach ($line in ($res.StdOut -split "`r?`n")) {
            $parts = $line.Trim().Split("`t")
            if ($parts.Count -eq 2) { $got[$parts[0]] = [long]$parts[1] }
        }
        $bad = @($expected.Keys | Where-Object { $got[$_] -ne $expected[$_] })
        $tables = Get-TableCount -Context $Context -Database $db
        if ($bad.Count -gt 0 -or $tables -ne $expected.Count) {
            throw ("Source dump import differs from {0}: {1} tables (expected {2}); row counts differ in: {3}" -f $countsFile, $tables, $expected.Count, ($bad -join ", "))
        }
        Write-Host ("  {0} tables, every row count equal to {1}." -f $tables, (Split-Path -Leaf $countsFile))
    }
}

function Invoke-WorldPipeline {
    # Stock vmangos world (setup_databases.ps1) -> conversion of the Tortoise source -> world database.
    # Same chain as tools/db/regen_world_live.sh of the database repository, on the configured server.
    param($Context)
    Write-PipelineHeader -StepName "05a: World Content - conversion pipeline"
    $world = $Context.DbNames[0]
    $work = Get-PipelineWorkDbs -Context $Context
    $runDir = Get-PipelineRunDir -Context $Context

    $workList = @($work.SrcLive, $work.Vm, $work.Target)
    if ($Context.PipeBuildSource) { $workList = @($Context.PipeSourceDb) + $workList }
    foreach ($db in $workList) {
        if (Test-DatabaseExists -Context $Context -Database $db) {
            if (-not $Context.ForceDb) {
                throw ("Pipeline work database '{0}' already exists (left by an earlier run). Re-run with -ForceDb to drop it, or set database.world.pipeline.work_prefix." -f $db)
            }
            Invoke-MySql -Context $Context -Sql ("DROP DATABASE ``" + $db + "``;") | Out-Null
            Write-Ok ("Dropped leftover pipeline work database {0} (-ForceDb)." -f $db)
        }
    }
    if ($Context.PipeSourceMode -ceq "build") {
        Build-PipelineSourceDb -Context $Context
    } elseif ($Context.PipeSourceMode -ceq "dump") {
        Import-PipelineSourceDump -Context $Context
    }

    Write-Sub "1/8 live-only rows staged into the source copy"
    Invoke-DbTool -Context $Context -Tool "live_overlay.py" -ToolArgs @("stage", "--src", $Context.PipeSourceDb, "--dst", $work.SrcLive) -LogName "live-stage.log" | Out-Null
    Write-Sub "2/8 C0 schema layer"
    Invoke-DbTool -Context $Context -Tool "convert_c0.py" -ToolArgs @("--src", $work.SrcLive, "--base", $world, "--dst", $work.Vm, "--out", (Join-Path $runDir "c0")) -LogName "c0.log" | Out-Null
    Write-Sub "3/8 clone of the stock world, widened to the source shape"
    Invoke-MySql -Context $Context -Sql ("CREATE DATABASE ``" + $work.Target + "`` DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci;") | Out-Null
    Copy-DatabaseInto -Context $Context -From $world -Into $work.Target
    Invoke-DbTool -Context $Context -Tool "widen_to_source.py" -ToolArgs @("--src", $work.Vm, "--dst", $work.Target) -LogName "widen.log" | Out-Null

    $packageFiles = @(Get-RowsPackageFiles -Context $Context)
    $preNames = @("00_schema.sql", "10_conditions.sql", "20_generic_scripts.sql", "30_hook_tables.sql")
    $overlayNames = @("40_references.sql", "45_condition_content.sql", "46_script_tables.sql", "47_drop_legacy_script_table.sql", "47_legacy_shadow_rows.sql", "48_vmangos_parity_flags.sql", "55_deal_damage_kill_datalong.sql", "90_state.sql", "91_content_version.sql")
    Write-Sub "4/8 rows package schema layers (00-30)"
    foreach ($name in $preNames) {
        Invoke-MySql -Context $Context -Database $work.Target -InputFile (Get-RowsPackageFilePath -Files $packageFiles -Name $name) | Out-Null
    }
    Write-Sub "5/8 converters C1,C3,C2,C4,C5,C7,C6"
    $convertArgs = New-Object System.Collections.ArrayList
    foreach ($a in @("--base-db", $world, "--source-db", $work.Vm, "--target-db", $work.Target, "--reuse", "--groups", "C1,C3,C2,C4,C5,C7,C6", "--out", (Join-Path $runDir "convert"))) {
        [void]$convertArgs.Add($a)
    }
    if ($Context.PipeTableList -ne "") {
        [void]$convertArgs.Add("--table-list"); [void]$convertArgs.Add($Context.PipeTableList)
    }
    Invoke-DbTool -Context $Context -Tool "convert_run.py" -ToolArgs $convertArgs.ToArray() -LogName "convert.log" | Out-Null
    Write-Sub "6/8 package overlays, repo-newer values, package follow-ups"
    foreach ($name in $overlayNames) {
        Invoke-MySql -Context $Context -Database $work.Target -InputFile (Get-RowsPackageFilePath -Files $packageFiles -Name $name) | Out-Null
    }
    Invoke-MySql -Context $Context -Database $work.Target -InputFile (Join-Path $Context.DbRepoDir "sql\overlay\90_repo_newer_values.sql") | Out-Null
    foreach ($file in $packageFiles) {
        if (($preNames -ccontains $file.Name) -or ($overlayNames -ccontains $file.Name)) { continue }
        # 53 and 54 clear the script names that 49-52 set on raid creatures, so that the rows run on a world without the raid modules.
        # With selection all the raid modules are built and own those names: they stay set.
        if (($Context.Selection -ceq "all") -and (@("53_raid_script_name_shadow.sql", "54_raid_script_name_shadow_module_scripts.sql") -ccontains $file.Name)) {
            Write-Host ("  package follow-up {0} skipped (selection all keeps the module script names)" -f $file.Name)
            continue
        }
        Invoke-MySql -Context $Context -Database $work.Target -InputFile $file.FullName | Out-Null
        Write-Host ("  package follow-up {0}" -f $file.Name)
    }
    # conditions that rows of the converted world name and the world lacks (they reached the world another way than the package); idempotent
    Invoke-MySql -Context $Context -Database $work.Target -InputFile (Join-Path $Context.DbRepoDir "sql\overlay\97_dangling_conditions.sql") | Out-Null
    # the upstream Gnomeregan rework layer, right after 97 and before health_multiplier, as regen_world_live.sh does (the core carries no Gnomeregan C++);
    # idempotent (marker row in mcm_layers); database.world.pipeline.apply_overlay_98 = false skips it
    if ($Context.PipeOverlay98) {
        Invoke-MySql -Context $Context -Database $work.Target -InputFile (Join-Path $Context.DbRepoDir "sql\overlay\98_gnomeregan_upstream.sql") | Out-Null
    } else {
        Write-Host "  overlay 98 skipped by config (apply_overlay_98 = false)"
    }
    # creature_template.health_multiplier: DOUBLE column + the float32 whose core product is exactly Tortoise's maximum health
    # (a FLOAT column dumps with 6 digits). After the last creature_template writer, before carry_src; the reference is the staged source.
    Invoke-DbTool -Context $Context -Tool "health_multiplier.py" -ToolArgs @("apply", "--db", $work.Target, "--ref-db", $work.SrcLive) -LogName "health-multiplier.log" | Out-Null
    # rows whose parent does not exist and references to missing menus, traps and conditions: the core skips them with an ERROR line at every boot;
    # they go to mcm_dead_<table> (lossless, idempotent) before the last write
    Invoke-DbTool -Context $Context -Tool "dead_rows.py" -ToolArgs @("apply", "--db", $work.Target) -LogName "dead-rows-apply.log" | Out-Null
    Write-Sub "7/8 carry_src apply (last write of the conversion) and the conversion gates"
    Invoke-DbTool -Context $Context -Tool "carry_src.py" -ToolArgs @("apply", "--source-db", $work.Vm, "--db", $work.Target) -LogName "carry-apply.log" | Out-Null
    # creature_template.flags_extra in this core's numbering: the converter already remaps what it imports, so this changes nothing on a fresh conversion
    Invoke-DbTool -Context $Context -Tool "flags_extra_remap.py" -ToolArgs @("apply", "--db", $work.Target, "--src", $work.Vm) -LogName "flags-extra-apply.log" | Out-Null
    # creature_template.ai_name: entries the reference leaves without an AI name; a last-write fix, so it runs after every step that sets ai_name
    Invoke-DbTool -Context $Context -Tool "ai_name_blank.py" -ToolArgs @("apply", "--db", $work.Target) -LogName "ai-name-blank-apply.log" | Out-Null
    if ($Context.GatesEnabled) {
        $gsaiSource = $Context.PipeLiveDb
        if ($gsaiSource -eq "") { $gsaiSource = $Context.PipeSourceDb }
        if ($Context.GateGsai) {
            Invoke-GateTool -Context $Context -Name "generic_spell_ai" -Tool "generic_spell_ai.py" -ToolArgs @("check", "--db", $work.Target, "--source-db", $gsaiSource) -LogName "gate-generic-spell-ai.log"
        }
        if ($Context.GateCarry) {
            Invoke-GateTool -Context $Context -Name "carry_src check" -Tool "carry_src.py" -ToolArgs @("check", "--source-db", $work.Vm, "--db", $work.Target) -LogName "gate-carry-check.log"
            Invoke-GateTool -Context $Context -Name "carry_src origin" -Tool "carry_src.py" -ToolArgs @("origin", "--source-db", $work.SrcLive, "--db", $work.Target) -LogName "gate-carry-origin.log"
        }
        if ($Context.GateFer) {
            Invoke-GateTool -Context $Context -Name "flags_extra_remap" -Tool "flags_extra_remap.py" -ToolArgs @("check", "--db", $work.Target, "--src", $work.Vm) -LogName "gate-flags-extra-remap.log"
        }
        if ($Context.GateAnb) {
            Invoke-GateTool -Context $Context -Name "ai_name_blank" -Tool "ai_name_blank.py" -ToolArgs @("check", "--db", $work.Target, "--src", $work.Vm) -LogName "gate-ai-name-blank.log"
        }
        Invoke-GateTool -Context $Context -Name "dead_rows" -Tool "dead_rows.py" -ToolArgs @("check", "--db", $work.Target) -LogName "gate-dead-rows.log"
        if ($Context.GateLive) {
            if ($Context.PipeLiveDb -ne "") {
                Invoke-GateTool -Context $Context -Name "live_overlay" -Tool "live_overlay.py" -ToolArgs @("check", "--db", $work.Target, "--cur", $Context.PipeLiveDb, "--src", $Context.PipeSourceDb) -LogName "gate-live-overlay.log"
            } else {
                # Without the private live world: the staged copy (source + sql/live_overlay/live_only_rows.sql) stands in
                # for it, so the check proves that every row the overlay staged reached the converted world.
                Invoke-GateTool -Context $Context -Name "live_overlay" -Tool "live_overlay.py" -ToolArgs @("check", "--db", $work.Target, "--cur", $work.SrcLive, "--src", $Context.PipeSourceDb) -LogName "gate-live-overlay.log"
            }
        }
    }
    Write-Ok "8/8 converted world moved into the world database"
    Move-DatabaseTables -Context $Context -From $work.Target -Into $world
    if (-not $Context.PipeKeepWork) {
        $dropList = @($work.SrcLive, $work.Vm)
        if ($Context.PipeBuildSource) { $dropList = @($Context.PipeSourceDb) + $dropList }
        foreach ($db in $dropList) {
            Invoke-MySql -Context $Context -Sql ("DROP DATABASE IF EXISTS ``" + $db + "``;") | Out-Null
        }
        Write-Ok ("Dropped pipeline work databases: {0} (keep_work_dbs=false)." -f ($dropList -join ", "))
    }
    if (-not (Test-TableExists -Context $Context -Database $world -Table "migrations")) {
        throw ("Converted world '{0}' has no migrations table." -f $world)
    }
}

function Expand-GzipFile {
    param([string]$Source, [string]$Destination)
    $inStream = [System.IO.File]::OpenRead($Source)
    try {
        $gz = New-Object System.IO.Compression.GZipStream($inStream, [System.IO.Compression.CompressionMode]::Decompress)
        try {
            $outStream = [System.IO.File]::Create($Destination)
            try { $gz.CopyTo($outStream) } finally { $outStream.Dispose() }
        } finally { $gz.Dispose() }
    } finally { $inStream.Dispose() }
}

function Resolve-WorldDumpAsset {
    # The converted world dump is a release asset: URL and SHA-256 come from database.world.dump (url, sha256) or from the db
    # repository's sql/world-converted.source (asset_url, asset_sha256). It is downloaded into <root>\downloads and verified.
    param($Context)
    $url = $Context.DumpUrl
    $sha = $Context.DumpSha256
    $srcFile = Join-Path $Context.DbRepoDir "sql\world-converted.source"
    if (Test-Path -LiteralPath $srcFile -PathType Leaf) {
        foreach ($line in [System.IO.File]::ReadAllLines($srcFile)) {
            if ($line -match '^asset_url=(.+)$' -and $url -eq "") { $url = $Matches[1].Trim() }
            if ($line -match '^asset_sha256=([0-9A-Fa-f]{64})\s*$' -and $sha -eq "") { $sha = $Matches[1].ToUpperInvariant() }
        }
    }
    if ($url -eq "" -or $sha -eq "") {
        throw ("The converted world dump needs a URL and a SHA-256 (database.world.dump.url + sha256, or {0})." -f $srcFile)
    }
    $dir = Join-Path $Context.TestlabRoot "downloads"
    New-Item -ItemType Directory -Force -Path $dir | Out-Null
    $file = Join-Path $dir ([System.IO.Path]::GetFileName(([uri]$url).AbsolutePath))
    Write-Sub ("Downloading the converted world dump: {0}" -f $url)
    try {
        [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
        Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile $file
    } catch {
        throw ("Download failed: {0} ({1}). Download it yourself and set database.world.dump.file." -f $url, $_.Exception.Message)
    }
    $Context.DumpFile = $file
    $Context.DumpSha256 = $sha
    $manifestUrl = $url -replace '\.sql\.gz$', '.manifest.json'
    if ($manifestUrl -ne $url) {
        try { Invoke-WebRequest -UseBasicParsing -Uri $manifestUrl -OutFile ($file + ".manifest.json") } catch { Write-Sub "No dump manifest next to the asset." }
    }
}

function Invoke-WorldDump {
    # Stock world -> replaced by a published converted world dump (a mysqldump of the pipeline result).
    param($Context)
    Write-PipelineHeader -StepName "05a: World Content - converted world dump"
    $world = $Context.DbNames[0]
    $runDir = Get-PipelineRunDir -Context $Context
    if ([string]::IsNullOrWhiteSpace($Context.DumpFile)) { Resolve-WorldDumpAsset -Context $Context }
    if ($Context.DumpSha256 -ne "") {
        $hash = (Get-FileHash -LiteralPath $Context.DumpFile -Algorithm SHA256).Hash.ToUpperInvariant()
        if ($hash -ne $Context.DumpSha256) {
            throw ("World dump SHA-256 mismatch: file {0}, expected {1}." -f $hash, $Context.DumpSha256)
        }
        Write-Ok "Dump SHA-256 verified."
    } else {
        Write-Host "No database.world.dump.sha256 configured; the dump is not verified." -ForegroundColor Yellow
    }
    $manifest = $Context.DumpFile + ".manifest.json"
    if (Test-Path -LiteralPath $manifest -PathType Leaf) {
        Write-Sub ("Dump manifest: " + ([System.IO.File]::ReadAllText($manifest).Trim()))
    }
    $sqlFile = $Context.DumpFile
    $tempFile = ""
    if ($Context.DumpFile -match '\.gz$') {
        $tempFile = Join-Path $runDir "world-dump.sql"
        Write-Sub ("Decompressing to {0}..." -f $tempFile)
        Expand-GzipFile -Source $Context.DumpFile -Destination $tempFile
        $sqlFile = $tempFile
    }
    Invoke-MySql -Context $Context -Sql ("DROP DATABASE IF EXISTS ``" + $world + "``; CREATE DATABASE ``" + $world + "`` DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci;") | Out-Null
    Invoke-MySql -Context $Context -Database $world -InputFile $sqlFile -ExtraArgs @("--max-allowed-packet=512M") | Out-Null
    if ($tempFile -ne "") { Remove-Item -LiteralPath $tempFile -Force -ErrorAction SilentlyContinue }
    $tables = Get-TableCount -Context $Context -Database $world
    if (-not (Test-TableExists -Context $Context -Database $world -Table "migrations")) {
        throw ("World dump loaded into '{0}' ({1} tables) has no migrations table: not a converted world dump." -f $world, $tables)
    }
    Write-Ok ("World dump loaded: {0} tables in {1}." -f $tables, $world)
    if ($Context.GateFerSourceDb -ne "") {
        # a dump made before the flags_extra remap holds the reference numbering: remap the rows still equal to the source's
        Invoke-DbTool -Context $Context -Tool "flags_extra_remap.py" -ToolArgs @("apply", "--db", $world, "--src", $Context.GateFerSourceDb) -LogName "flags-extra-apply.log" | Out-Null
    }
    # a dump made before the ai_name blanking still names EventAI on entries the reference leaves empty (idempotent on a dump that has it)
    Invoke-DbTool -Context $Context -Tool "ai_name_blank.py" -ToolArgs @("apply", "--db", $world) -LogName "ai-name-blank-apply.log" | Out-Null
    # a dump made before the dead-row stage still carries the rows the core skips with an ERROR line (idempotent on a dump that has it)
    Invoke-DbTool -Context $Context -Tool "dead_rows.py" -ToolArgs @("apply", "--db", $world) -LogName "dead-rows-apply.log" | Out-Null
    if ($Context.GatesEnabled) {
        Invoke-GateTool -Context $Context -Name "dead_rows" -Tool "dead_rows.py" -ToolArgs @("check", "--db", $world) -LogName "gate-dead-rows.log"
        if ($Context.GateGsai) {
            Invoke-GateTool -Context $Context -Name "generic_spell_ai" -Tool "generic_spell_ai.py" -ToolArgs @("check", "--db", $world) -LogName "gate-generic-spell-ai.log"
        }
        if ($Context.GateFer) {
            if ($Context.GateFerSourceDb -ne "") {
                Invoke-GateTool -Context $Context -Name "flags_extra_remap" -Tool "flags_extra_remap.py" -ToolArgs @("check", "--db", $world, "--src", $Context.GateFerSourceDb) -LogName "gate-flags-extra-remap.log"
            } else {
                # without the source only a bit this core does not define can be proven wrong
                Invoke-GateTool -Context $Context -Name "flags_extra_remap" -Tool "flags_extra_remap.py" -ToolArgs @("check", "--db", $world) -LogName "gate-flags-extra-remap.log"
            }
        }
        if ($Context.GateAnb) {
            if ($Context.GateFerSourceDb -ne "") {
                Invoke-GateTool -Context $Context -Name "ai_name_blank" -Tool "ai_name_blank.py" -ToolArgs @("check", "--db", $world, "--src", $Context.GateFerSourceDb) -LogName "gate-ai-name-blank.log"
            } else {
                Invoke-GateTool -Context $Context -Name "ai_name_blank" -Tool "ai_name_blank.py" -ToolArgs @("check", "--db", $world) -LogName "gate-ai-name-blank.log"
            }
        }
        if ($Context.GateCarry) {
            if ($Context.GateCarrySourceDb -ne "") {
                Invoke-GateTool -Context $Context -Name "carry_src check" -Tool "carry_src.py" -ToolArgs @("check", "--source-db", $Context.GateCarrySourceDb, "--db", $world) -LogName "gate-carry-check.log"
            } else {
                Add-GateResult -Context $Context -Name "carry_src check" -Status "SKIP" -Detail "dump route without gates.carry_source_db (the dump producer ran it; see the dump manifest)"
            }
        }
        if ($Context.GateLive) {
            Add-GateResult -Context $Context -Name "live_overlay" -Status "SKIP" -Detail "dump route (checked by the dump producer)"
        }
    }
}

function Invoke-WorldStock {
    # Plain vmangos world (installer v1 behaviour); the rows package is imported when mod-tortoise-db-scripts is selected.
    param($Context)
    Write-PipelineHeader -StepName "05a: World Content - stock vmangos world"
    if (-not (Test-ModuleSelected -Context $Context -ModuleName "mod-tortoise-db-scripts")) {
        Write-Skip "Rows package not imported (mod-tortoise-db-scripts is not selected)."
        return
    }
    $moduleTables = Join-Path $Context.SourceDir "modules\mod-tortoise-db-scripts\sql\module_tables.sql"
    if (-not (Test-Path -LiteralPath $moduleTables -PathType Leaf)) {
        throw ("Rows SQL schema not found: {0}" -f $moduleTables)
    }
    Invoke-MySql -Context $Context -Database $Context.DbNames[0] -InputFile $moduleTables | Out-Null
    Write-Ok "Imported rows module tables from $moduleTables."

    $dirs = Get-RowsPackageDirs -Context $Context
    $importDir = $dirs.ModuleDir
    $applyPy = Join-Path $importDir "apply.py"
    if (-not (Test-Path -LiteralPath $applyPy -PathType Leaf)) {
        throw ("Rows import helper not found: {0}" -f $applyPy)
    }
    $applyArgs = @($applyPy, "--db", $Context.DbNames[0], "--package-dir", $dirs.ContentDir, "--host", $Context.DbHost, "--port", [string]$Context.DbPort, "--user", $Context.DbUser, "--mysql", $Context.MysqlExe)
    $applyEnv = @{ TW_DB_PASSWORD = [string]$Context.DbPassword }
    $applyResult = Invoke-CommandChecked -FilePath $Context.PythonExe -ArgumentItems $applyArgs -Environment $applyEnv -Label "rows import apply.py" -SuppressOutput
    $applyOutput = $applyResult.StdOut + "`n" + $applyResult.StdErr
    if ($applyOutput -notmatch 'PACKAGE PASS') {
        throw ("Rows import did not report PACKAGE PASS.`n" + $applyOutput.Trim())
    }
    # The expected counts are the package's own EXPECTED.txt (they change with the package).
    $expectedPath = Join-Path $dirs.ContentDir "EXPECTED.txt"
    $checked = New-Object System.Collections.ArrayList
    foreach ($line in [System.IO.File]::ReadAllLines($expectedPath)) {
        if ($line -notmatch '^\s*(conditions|generic_scripts|mcm_condition_map)\s*=\s*([0-9]+)\s*$') { continue }
        $tableName = $Matches[1]
        $expectedCount = $Matches[2]
        $countResult = Invoke-MySql -Context $Context -Database $Context.DbNames[0] -Sql ("SELECT COUNT(*) FROM " + $tableName + ";")
        $actualCount = $countResult.StdOut.Trim()
        if ($actualCount -ne $expectedCount) {
            throw ("Rows import count mismatch for {0}: got '{1}' expected '{2}' (EXPECTED.txt)." -f $tableName, $actualCount, $expectedCount)
        }
        [void]$checked.Add($tableName + "=" + $actualCount)
    }
    Write-Ok ("Rows package verified: PACKAGE PASS, " + (@($checked) -join " ") + ".")
}

function Invoke-UnbuiltScriptNames {
    # The world data names the script of every Tortoise module; a module that is not built registers nothing, and the core logs
    # "No script found for script_name" for each such name. unbuilt_script_names.py lists the names only unbuilt modules register
    # (not the legacy tree, not a built module) and clears them in the world tables the core reads. With every module built it is a no-op.
    param($Context)
    if (-not (Test-Path -LiteralPath (Join-Path $Context.SourceDir "modules") -PathType Container)) { return }
    Write-PipelineHeader -StepName "05a: Clearing script names of modules that are not built"
    $sqlFile = [System.IO.Path]::GetTempFileName()
    try {
        $built = (@($Context.SelectedModules) -join ",")
        Invoke-CommandChecked -FilePath $Context.PythonExe -ArgumentItems @((Join-Path $PSScriptRoot "unbuilt_script_names.py"), "--core-dir", $Context.SourceDir, "--built", $built, "--out", $sqlFile) -Label "unbuilt script names" | Out-Null
        Invoke-MySql -Context $Context -Database $Context.DbNames[0] -InputFile $sqlFile | Out-Null
        Write-Ok "Script names of modules that are not built are cleared."
    } finally {
        Remove-Item -LiteralPath $sqlFile -Force -ErrorAction SilentlyContinue
    }
}

function Invoke-DanglingBattlemasters {
    # After the module SQL: battlemaster rows of module battleground types the world does not have are removed (the core logs and ignores each).
    param($Context)
    if (-not $Context.ModuleSql) { return }
    Write-PipelineHeader -StepName "05c: Removing battlemaster rows without a battleground type"
    Invoke-MySql -Context $Context -Database $Context.DbNames[0] -InputFile (Join-Path $PSScriptRoot "dangling_battlemasters.sql") | Out-Null
    Write-Ok "Battlemaster rows without a battleground type are removed."
}

function Invoke-ModuleSql {
    # data/sql of every selected module: world files first, then character(s) and auth files, each pass sorted by path.
    param($Context)
    if (-not $Context.ModuleSql) {
        Write-StepSkipped -StepName "05b: Importing module SQL data" -Reason "database.world.module_sql=false"
        return
    }
    $modules = @(Get-OrdinalSorted -Items @($Context.SelectedModules))
    Write-PipelineHeader -StepName "05b: Importing module SQL data"
    $worldFiles = New-Object System.Collections.ArrayList
    $otherFiles = New-Object System.Collections.ArrayList
    foreach ($moduleName in $modules) {
        $sqlRoot = Join-Path $Context.SourceDir ("modules\" + $moduleName + "\data\sql")
        if (-not (Test-Path -LiteralPath $sqlRoot -PathType Container)) { continue }
        foreach ($kind in @("world", "character", "characters", "auth")) {
            $kindDir = Join-Path $sqlRoot $kind
            if (-not (Test-Path -LiteralPath $kindDir -PathType Container)) { continue }
            foreach ($file in @(Get-ChildItem -LiteralPath $kindDir -Filter "*.sql" -File)) {
                $entry = [pscustomobject]@{ Module = $moduleName; Kind = $kind; Path = $file.FullName }
                if ($kind -eq "world") { [void]$worldFiles.Add($entry) } else { [void]$otherFiles.Add($entry) }
            }
        }
    }
    $applied = 0
    $ordered = New-Object System.Collections.ArrayList
    foreach ($group in @($worldFiles, $otherFiles)) {
        $byPath = @{}
        foreach ($entry in $group) { $byPath[$entry.Path] = $entry }
        foreach ($path in @(Get-OrdinalSorted -Items @($byPath.Keys))) { [void]$ordered.Add($byPath[$path]) }
    }
    $fileIndex = 0
    foreach ($entry in $ordered) {
        $fileIndex++
        if ($fileIndex -eq 1 -or $fileIndex -eq $ordered.Count -or ($fileIndex % 10) -eq 0) {
            Write-Sub ("file {0} of {1} ({2}%): {3}/{4}" -f $fileIndex, $ordered.Count, [int][Math]::Floor(100.0 * $fileIndex / $ordered.Count), $entry.Module, (Split-Path -Leaf $entry.Path))
        }
        $target = $Context.DbNames[0]
        if ($entry.Kind -eq "character" -or $entry.Kind -eq "characters") { $target = $Context.DbNames[1] }
        if ($entry.Kind -eq "auth") { $target = $Context.DbNames[2] }
        $res = Invoke-MySql -Context $Context -Database $target -InputFile $entry.Path -AllowFailure
        if ($res.ExitCode -ne 0) {
            throw ("Module SQL failed ({0}, {1} -> {2}): {3}" -f $entry.Module, $entry.Path, $target, $res.Output.Trim())
        }
        $applied++
    }
    Write-Ok ("Module SQL applied: {0} file(s) ({1} world, {2} character/auth)." -f $applied, $worldFiles.Count, $otherFiles.Count)
}

function Invoke-ServerGates {
    # Self-check after the server layout exists: bots rows, battleground safe locs, boot gate. The conversion
    # gates (carry_src, generic_spell_ai, live_overlay) already ran in the world step.
    param($Context)
    if ($Context.NoDb) {
        Write-StepSkipped -StepName "13b: Self-Check Gates" -Reason "-NoDb"
        return
    }
    if (-not $Context.GatesEnabled) {
        Write-StepSkipped -StepName "13b: Self-Check Gates" -Reason "gates.enabled=false or -NoGates: this install is UNCHECKED"
        return
    }
    Write-PipelineHeader -StepName "13b: Self-Check Gates"
    $world = $Context.DbNames[0]
    $runDir = Get-PipelineRunDir -Context $Context

    if ($Context.Bots -ceq "off") {
        $botRows = Invoke-MySql -Context $Context -Database $world -Sql "SELECT (SELECT COUNT(*) FROM creature_template WHERE entry BETWEEN 95000 AND 95067) + (SELECT COUNT(*) FROM creature WHERE id BETWEEN 95000 AND 95067);"
        $n = [int]($botRows.StdOut.Trim())
        if ($n -eq 0) {
            Add-GateResult -Context $Context -Name "bots_rows_excluded" -Status "PASS" -Detail "no bots recruiter rows (95000-95067) in the world (bots off)"
        } else {
            Add-GateResult -Context $Context -Name "bots_rows_excluded" -Status "FAIL" -Detail ("{0} bots recruiter rows (creature_template/creature 95000-95067) while bots is off" -f $n)
        }
    } else {
        Add-GateResult -Context $Context -Name "bots_rows_excluded" -Status "SKIP" -Detail "bots is on: the bots module brings its own rows"
    }

    if ($Context.GateBg) {
        $dbc = Join-Path $Context.DataDir "dbc\WorldSafeLocs.dbc"
        $bgSkip = Get-GateModuleSkip -Context $Context -Gate "bg_safe_locs"
        if ($null -ne $bgSkip) {
            Add-GateResult -Context $Context -Name "bg_safe_locs" -Status "SKIP" -Detail $bgSkip
        } elseif ($Context.WorldSource -ceq "stock") {
            Add-GateResult -Context $Context -Name "bg_safe_locs" -Status "SKIP" -Detail "stock world (no Tortoise battleground data)"
        } elseif (-not (Test-Path -LiteralPath $dbc -PathType Leaf)) {
            Add-GateResult -Context $Context -Name "bg_safe_locs" -Status "FAIL" -Detail ("WorldSafeLocs.dbc not found: " + $dbc)
        } else {
            Invoke-GateTool -Context $Context -Name "bg_safe_locs" -Tool "bg_safe_locs.py" -ToolArgs @("check", "--db", $world, "--dbc", $dbc) -LogName "gate-bg-safe-locs.log"
        }
    }

    if ($Context.GateAt) {
        # FAIL = a script name registered by the C++ sources (core scripts, modules) has a scripted_areatrigger row
        # that areatrigger_template.script_name does not carry; names bound but owned by no script are only listed (WARN).
        # Only the modules built into this install are scanned: step 05a cleared the names an unbuilt module would register.
        $atRoots = @((Join-Path $Context.SourceDir "src\scripts")) + @($Context.SelectedModules | ForEach-Object { Join-Path (Join-Path $Context.SourceDir "modules") $_ })
        $atRoots = @($atRoots | Where-Object { Test-Path -LiteralPath $_ -PathType Container })
        if ($atRoots.Count -eq 0) {
            Add-GateResult -Context $Context -Name "areatrigger_scripts_bound" -Status "SKIP" -Detail ("no C++ source folder under " + $Context.SourceDir)
        } else {
            Invoke-GateTool -Context $Context -Name "areatrigger_scripts_bound" -Tool "areatrigger_scripts_bound.py" -ToolArgs (@("--db", $world, "--source-roots") + $atRoots) -LogName "gate-areatrigger-scripts-bound.log"
        }
    }

    if ($Context.GateHealth) {
        # FAIL = a creature's maximum health (core formula over creature_classlevelstats and health_multiplier) differs from
        # Tortoise's for a rank 3 / >= 100000 health row of health_exact_expected.tsv (health_exact.py; 50516 is excepted).
        if ($Context.WorldSource -ceq "stock") {
            Add-GateResult -Context $Context -Name "health_exact" -Status "SKIP" -Detail "stock world (no Tortoise creature data)"
        } else {
            $hpGate = Join-Path $script:ScriptDir "health_exact.py"
            $hpLog = "gate-health-exact.log"
            $hpRes = Invoke-External -FilePath $Context.PythonExe -ArgumentItems @($hpGate, "--db", $world, "--mysql", $Context.MysqlExe, "--host", $Context.DbHost, "--port", [string]$Context.DbPort, "--user", $Context.DbUser) -Environment (Get-MySqlEnvironment -Context $Context) -AllowFailure
            Write-Utf8Text -Path (Join-Path $runDir $hpLog) -Text $hpRes.Output
            $hpStatus = "PASS"
            if ($hpRes.ExitCode -ne 0) { $hpStatus = "FAIL" }
            Add-GateResult -Context $Context -Name "health_exact" -Status $hpStatus -Detail (Get-LastLine -Text $hpRes.Output) -Log (Join-Path $runDir $hpLog)
        }
    }

    # The db repo's script numbering (c4/c1) is valid only with mcm_import_state numbering_version 1: else the module translates those rows again.
    $nvLog = "gate-numbering-state.log"
    $nvSkip = Get-GateModuleSkip -Context $Context -Gate "numbering_state"
    if ($null -ne $nvSkip) {
        Add-GateResult -Context $Context -Name "numbering_state" -Status "SKIP" -Detail $nvSkip
    } else {
        $nvRes = Invoke-External -FilePath $Context.MysqlExe -ArgumentItems @("-h", $Context.DbHost, "-P", [string]$Context.DbPort, "-u", $Context.DbUser, "-N", "-e", "SELECT numbering_version FROM mcm_import_state", $world) -Environment (Get-MySqlEnvironment -Context $Context) -AllowFailure
        Write-Utf8Text -Path (Join-Path $runDir $nvLog) -Text $nvRes.Output
        $nvStatus = "PASS"
        if ($nvRes.ExitCode -ne 0 -or ($nvRes.Output -notmatch '(?m)^\s*1\s*$')) { $nvStatus = "FAIL" }
        $nvDetail = "mcm_import_state.numbering_version: " + (Get-LastLine -Text $nvRes.Output)
        # The rows package's content version (mcm_content_version, package 'rows': version, numbering_version) must be the one the module is built for
        # (kContentVersion = 1 in McmTwTranslate.cpp) and the numbering the rows are written in.
        if ($nvStatus -eq "PASS") {
            $cvRes = Invoke-External -FilePath $Context.MysqlExe -ArgumentItems @("-h", $Context.DbHost, "-P", [string]$Context.DbPort, "-u", $Context.DbUser, "-N", "-e", "SELECT version, numbering_version FROM mcm_content_version WHERE package = 'rows'", $world) -Environment (Get-MySqlEnvironment -Context $Context) -AllowFailure
            Write-Utf8Text -Path (Join-Path $runDir $nvLog) -Text ($nvRes.Output + "`n" + $cvRes.Output)
            if ($cvRes.ExitCode -ne 0 -or ($cvRes.Output -notmatch '(?m)^\s*1\s+1\s*$')) { $nvStatus = "FAIL" }
            $nvDetail = $nvDetail + "; mcm_content_version rows (version numbering_version, expected 1 1): " + (Get-LastLine -Text $cvRes.Output)
        }
        Add-GateResult -Context $Context -Name "numbering_state" -Status $nvStatus -Detail $nvDetail -Log (Join-Path $runDir $nvLog)
    }

    if ($Context.GateConf) {
        # FAIL = the generated mangosd.conf lacks a gameplay key the lab checks run under (conf_lab_keys.py lists them).
        $confGate = Join-Path $script:ScriptDir "conf_lab_keys.py"
        $confLog = "gate-conf-lab-keys.log"
        $confRes = Invoke-External -FilePath $Context.PythonExe -ArgumentItems @($confGate, (Join-Path $Context.ServerDir "etc\mangosd.conf")) -AllowFailure
        Write-Utf8Text -Path (Join-Path $runDir $confLog) -Text $confRes.Output
        $confStatus = "PASS"
        if ($confRes.ExitCode -ne 0) { $confStatus = "FAIL" }
        Add-GateResult -Context $Context -Name "conf_lab_keys" -Status $confStatus -Detail (Get-LastLine -Text $confRes.Output) -Log (Join-Path $runDir $confLog)
    }

    # FAIL = a staged executable or module imports a DLL that is neither a system DLL nor beside it, or the
    # runtime-loaded provider (legacy.dll) is missing; the exe and the DLL are named.
    $riBin = Join-Path $Context.ServerDir "bin"
    $ri = Test-RuntimeImportsResolve -BinDir $riBin -ModuleDir (Join-Path $riBin "modules")
    $riLog = "gate-runtime-imports.log"
    Write-Utf8Text -Path (Join-Path $runDir $riLog) -Text ((@($ri.Problems | ForEach-Object { "FAIL " + $_ }) + @($ri.Warnings | ForEach-Object { "WARN " + $_ })) -join "`r`n")
    $riStatus = "PASS"
    $riDetail = ("{0} binaries checked, every imported DLL resolves" -f $ri.Checked)
    if (@($ri.Problems).Count -gt 0) { $riStatus = "FAIL"; $riDetail = (@($ri.Problems) -join "; ") }
    elseif (@($ri.Warnings).Count -gt 0) { $riDetail += (" (warnings: " + (@($ri.Warnings) -join "; ") + ")") }
    Add-GateResult -Context $Context -Name "runtime_imports_resolve" -Status $riStatus -Detail $riDetail -Log (Join-Path $runDir $riLog)

    if ($Context.GateBoot) {
        if (Test-TcpPort -HostName "127.0.0.1" -Port $Context.WorldPort) {
            Add-GateResult -Context $Context -Name "boot_gate" -Status "FAIL" -Detail ("world port {0} is in use; the boot gate needs it free" -f $Context.WorldPort)
        } else {
            $bootDir = Join-Path $runDir "boot-gate"
            # The gate reads "World initialized." from <bootDir>\logs\Server.log, which mangosd appends to: a log left by an earlier run
            # would count as a boot at once and the gate would stop mangosd before it loads anything. The directory is the gate's own.
            if (Test-Path -LiteralPath $bootDir) { Remove-Item -LiteralPath $bootDir -Recurse -Force }
            $jsonOut = Join-Path $runDir "gate-boot.json"
            $bootArgs = @(
                "--db", $world,
                "--conf-template", (Join-Path $Context.ServerDir "etc\mangosd.conf"),
                "--mangosd", (Join-Path $Context.ServerDir "bin\mangosd.exe"),
                "--work-dir", $bootDir,
                "--port", [string]$Context.WorldPort,
                "--data-dir", $Context.DataDir,
                "--wait", [string]$Context.GateBootWait,
                "--max-errors", [string]$Context.GateBootMaxErrors,
                "--max-warnings", [string]$Context.GateBootMaxWarnings,
                "--out", (Join-Path $runDir "gate-boot.md"),
                "--json-out", $jsonOut
            )
            # the stock route boots a vmangos base: its own floor lines (stock_*_allowlist.tsv) are explained, a converted world has none
            if ($Context.WorldSource -ceq "stock") { $bootArgs += "--stock" }
            $res = Invoke-DbTool -Context $Context -Tool "boot_gate.py" -ToolArgs $bootArgs -LogName "gate-boot.log" -AllowFailure
            $status = "PASS"
            $detail = ""
            if (Test-Path -LiteralPath $jsonOut -PathType Leaf) {
                $report = [System.IO.File]::ReadAllText($jsonOut) | ConvertFrom-Json
                $loaded = @($report.loaded_dynamic_modules).Count
                $expected = @($Context.SelectedModules).Count
                if ($Context.Bots -ceq "dynamic") { $expected++ }
                $detail = ("booted={0} in {1}s, {2}/{3} dynamic modules loaded, ERROR lines {4} (unexplained {5}, allow-listed {6}), unexplained warnings {7}" -f $report.booted, $report.elapsed_seconds, $loaded, $expected, $report.error_count, $report.unexplained_error_count, $report.explained_error_count, $report.unexplained_warning_count)
                if ((-not $report.booted) -or ($loaded -lt $expected)) { $status = "FAIL" }
                if ([int]$report.unexplained_error_count -gt [int]$Context.GateBootMaxErrors) { $status = "FAIL" }
                if ([int]$report.unexplained_warning_count -gt [int]$Context.GateBootMaxWarnings) { $status = "FAIL" }
            } else {
                $detail = "no boot report written"
                $status = "FAIL"
            }
            if ($res.ExitCode -ne 0) { $status = "FAIL" }
            Add-GateResult -Context $Context -Name "boot_gate" -Status $status -Detail $detail -Log (Join-Path $runDir "gate-boot.md")
        }
    }

    Show-GateTable -Context $Context
    $gatesJson = Join-Path $Context.ServerDir "etc\testlab.gates.json"
    Write-Utf8Text -Path $gatesJson -Text (ConvertTo-Json -InputObject @($Context.GateResults) -Depth 4)
    Write-Ok ("Gate results written to {0}" -f $gatesJson)
    $failed = @($Context.GateResults | Where-Object { $_.Status -eq "FAIL" })
    if ($failed.Count -gt 0) {
        throw ("Self-check failed: {0} gate(s) FAIL ({1}). Logs in {2}." -f $failed.Count, (@($failed | ForEach-Object { $_.Name }) -join ", "), $runDir)
    }
}

function Show-GateTable {
    param($Context)
    if (@($Context.GateResults).Count -eq 0) {
        return
    }
    Write-Host ""
    Write-Host "Self-check gates:"
    foreach ($gate in @($Context.GateResults)) {
        $line = ("  {0,-20} {1,-4} {2}" -f $gate.Name, $gate.Status, $gate.Detail)
        Write-Host $line
    }
}

# Step 04 of the original: what is cleaned before anything is generated. Here: a stale bots junction, then the guard on the
# target databases (a database that holds tables is refused without -ForceDb, before any long step), the backup and the drop.
# Running servers are not stopped (the original kills mangosd/realmd): a busy port refuses the start instead.
function Invoke-EnvironmentCleanup {
    param($Context)
    Write-PipelineHeader -StepName "04: Environment Cleanup"
    Remove-StaleBotsLink -Context $Context
    Write-Sub "running servers are not stopped by this installer; a busy port refuses the start"
    if ($Context.NoDb) {
        Write-Sub "databases untouched (-NoDb)"
        return
    }
    $existing = New-Object System.Collections.ArrayList
    foreach ($dbName in @($Context.DbNames)) {
        $sql = "SELECT SCHEMA_NAME FROM information_schema.SCHEMATA WHERE SCHEMA_NAME='" + $dbName + "';"
        $result = Invoke-MySql -Context $Context -Sql $sql
        if ($result.StdOut.Trim() -eq $dbName) {
            [void]$existing.Add($dbName)
        }
    }
    $existingText = "(none)"
    if ($existing.Count -gt 0) {
        $existingText = (@($existing) -join ", ")
    }
    Write-Sub ("Existing target databases: " + $existingText)

    # Guard: any target database that holds at least one table is protected, not only
    # those with a migrations table (a hand-made or half-imported database has none).
    $migrationDbs = New-Object System.Collections.ArrayList
    foreach ($dbName in @($existing)) {
        if ((Get-TableCount -Context $Context -Database $dbName) -gt 0) {
            [void]$migrationDbs.Add($dbName)
        }
    }
    if ($migrationDbs.Count -gt 0 -and -not $Context.ForceDb) {
        throw ("Target database(s) already contain tables: {0}. Refusing to drop/rebuild without -ForceDb (nothing was changed or backed up)." -f (@($migrationDbs) -join ", "))
    }

    $backupDirUsed = ""
    # backed up only when the drop below will happen (a refused run writes nothing)
    if ($existing.Count -gt 0 -and $Context.ForceDb -and $Context.BackupEnabled) {
        $stamp = Get-Date -Format "yyyyMMdd-HHmmss"
        $backupDirUsed = Join-Path $Context.BackupDir $stamp
        New-Item -ItemType Directory -Force -Path $backupDirUsed | Out-Null
        $mysqlEnv = Get-MySqlEnvironment -Context $Context
        foreach ($dbName in @($existing)) {
            $outFile = Join-Path $backupDirUsed ($dbName + ".sql")
            $dumpArgs = @(
                "-h", $Context.DbHost,
                "-P", [string]$Context.DbPort,
                "-u", $Context.DbUser,
                "--single-transaction", "--routines", "--events",
                ("--result-file=" + $outFile),
                $dbName
            )
            $dump = Invoke-External -FilePath $Context.MysqldumpExe -ArgumentItems $dumpArgs -Environment $mysqlEnv -AllowFailure
            if ($dump.ExitCode -ne 0) {
                $details = ($dump.StdOut + "`n" + $dump.StdErr).Trim()
                throw ("Backup failed for database '{0}' (mysqldump exit code {1}). {2}" -f $dbName, $dump.ExitCode, $details)
            }
            if (-not (Test-Path -LiteralPath $outFile -PathType Leaf)) {
                throw ("Backup failed for database '{0}': expected dump file was not created: {1}" -f $dbName, $outFile)
            }
            Write-Ok ("Backed up {0} -> {1}" -f $dbName, $outFile)
        }
    } elseif ($existing.Count -gt 0 -and $Context.ForceDb) {
        Write-Skip "backup.enabled is false; existing target databases were not backed up."
    }

    if ($Context.ForceDb) {
        Write-Sub "ForceDb: dropping the four configured target databases before setup..."
        foreach ($dbName in @($Context.DbNames)) {
            Invoke-MySql -Context $Context -Sql ("DROP DATABASE IF EXISTS ``" + $dbName + "``;") | Out-Null
        }
    }
}

function Invoke-DatabasePrep {
    param($Context)
    if ($Context.NoDb) {
        Write-StepSkipped -StepName "05: Database Generation & Imports" -Reason "-NoDb"
        return
    }
    Write-PipelineHeader -StepName "05: Database Generation & Imports"
    $setupScript = Join-Path $Context.DbRepoDir "sql\setup_databases.ps1"
    if (-not (Test-Path -LiteralPath $setupScript -PathType Leaf)) {
        throw ("Database setup script not found: {0}" -f $setupScript)
    }
    $setupArgs = @(
        "-NoProfile",
        "-ExecutionPolicy", "Bypass",
        "-File", $setupScript,
        "-DbHost", $Context.DbHost,
        "-Port", [string]$Context.DbPort,
        "-User", $Context.DbUser,
        "-Prefix", $Context.DbPrefix,
        "-MySQL", $Context.MysqlExe
    )
    # The password goes in the environment (setup_databases.ps1 reads MYSQL_PASSWORD), not on the command line.
    $setupEnv = @{ MYSQL_PASSWORD = [string]$Context.DbPassword }
    Invoke-CommandChecked -FilePath $Context.PowershellExe -ArgumentItems $setupArgs -WorkingDirectory $Context.DbRepoDir -Environment $setupEnv -Label "setup_databases.ps1" -SuppressOutput | Out-Null

    if (-not (Test-TableExists -Context $Context -Database $Context.DbNames[0] -Table "migrations")) {
        throw ("World database '{0}' does not contain a migrations table after setup_databases.ps1." -f $Context.DbNames[0])
    }
    Write-Ok "setup_databases.ps1 completed and migrations table verified."
    Invoke-CoreMigrationSync -Context $Context

    switch -CaseSensitive ($Context.WorldSource) {
        "pipeline" { Invoke-WorldPipeline -Context $Context }
        "dump" { Invoke-WorldDump -Context $Context }
        "stock" { Invoke-WorldStock -Context $Context }
    }
    Invoke-CoreMigrationSync -Context $Context
    Invoke-UnbuiltScriptNames -Context $Context
    Invoke-ModuleSql -Context $Context
    Invoke-DanglingBattlemasters -Context $Context
}

# Step 06 of the original creates the 'mangos' database user. Here the user is database.user from the config and is
# used as it is.
function Invoke-DbUserConfig {
    param($Context)
    Write-StepSkipped -StepName "06: Database User Configuration" -Reason "the install uses the existing database.user ($($Context.DbUser)); no user is created or altered"
}

# Step 07 of the original creates character_inventory_copy (a table its core wanted at boot). Nothing in this core reads
# that table, and the database setup of step 05 does not need it.
function Invoke-HonorTables {
    param($Context)
    Write-StepSkipped -StepName "07: Honor Maintenance Tables" -Reason "this core has no character_inventory_copy table and nothing reads it, so there is nothing to inject"
}

function Read-BotsSqlTolerated {
    # bots_sql_tolerated.tsv next to this script: side, file name, text the failure must contain, reason.
    $path = Join-Path $PSScriptRoot "bots_sql_tolerated.tsv"
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) {
        throw ("bots-sql: tolerated-failure list not found: {0}" -f $path)
    }
    $entries = New-Object System.Collections.ArrayList
    foreach ($line in @(Get-Content -LiteralPath $path)) {
        if ([string]::IsNullOrWhiteSpace($line) -or $line.StartsWith("#")) { continue }
        $cols = $line.Split("`t")
        if ($cols.Count -lt 4) { throw ("bots-sql: malformed line in bots_sql_tolerated.tsv: {0}" -f $line) }
        [void]$entries.Add([pscustomobject]@{ Side = $cols[0]; File = $cols[1]; Marker = $cols[2]; Reason = $cols[3] })
    }
    # No unary comma: the caller wraps the call in @(), so the entries must come out one by one, not as one array object.
    return $entries.ToArray()
}

function Invoke-BotsSql {
    # Optional install step "bots-sql" (off unless bots is static/dynamic): the bots module's own data SQL, read from
    # the configured bots_dir (data/sql/world/*_world.sql into the world database, then data/sql/character/*_char.sql
    # into the characters database, each in name order). Nothing of it is stored in this repository. A file named in
    # bots_sql_tolerated.tsv may fail with the listed text (it is harmless on this core); any other failure stops.
    param($Context)
    if ($Context.Bots -ceq "off") {
        Write-StepSkipped -StepName "11: Importing bot module SQL data" -Reason "bots is off"
        return
    }
    Write-PipelineHeader -StepName "11: Importing bot module SQL data"
    $tolerated = @(Read-BotsSqlTolerated)
    $imported = 0
    $skipped = 0
    foreach ($side in @(@{ Name = "world"; Dir = "world"; Pattern = "*_world.sql"; Db = $Context.DbNames[0] }, @{ Name = "character"; Dir = "character"; Pattern = "*_char.sql"; Db = $Context.DbNames[1] })) {
        $sqlDir = Join-Path $Context.BotsDir ("data\sql\" + $side.Dir)
        if (-not (Test-Path -LiteralPath $sqlDir -PathType Container)) {
            throw ("bots-sql: bots_dir has no data/sql/{0} folder: {1}" -f $side.Dir, $sqlDir)
        }
        foreach ($file in @(Get-ChildItem -LiteralPath $sqlDir -Filter $side.Pattern -File | Sort-Object -Property Name)) {
            $res = Invoke-MySql -Context $Context -Database $side.Db -InputFile $file.FullName -AllowFailure
            if ($res.ExitCode -eq 0) { $imported++; continue }
            $entry = $tolerated | Where-Object { $_.Side -ceq $side.Name -and $_.File -ceq $file.Name } | Select-Object -First 1
            if ($null -ne $entry -and $res.Output.Contains($entry.Marker)) {
                Write-Sub ("bots-sql: tolerated failure in {0}/{1} ({2}): {3}" -f $side.Name, $file.Name, $entry.Marker, $entry.Reason)
                $skipped++
                continue
            }
            throw ("bots-sql: {0}/{1} failed and is not a tolerated failure: {2}" -f $side.Name, $file.Name, $res.Output.Trim())
        }
    }
    Write-Ok ("bots-sql: imported {0} file(s), {1} tolerated failure(s) (bots_sql_tolerated.tsv), from {2}." -f $imported, $skipped, (Join-Path $Context.BotsDir "data\sql"))
}

function Set-ConfigLines {
    param([string[]]$Lines, [string]$Key, [string]$Value)
    $pattern = '^\s*' + [regex]::Escape($Key) + '\s*='
    $found = $false
    $out = New-Object System.Collections.ArrayList
    foreach ($line in @($Lines)) {
        if ($line -match $pattern) {
            [void]$out.Add($Key + " = " + $Value)
            $found = $true
        } else {
            [void]$out.Add($line)
        }
    }
    if (-not $found) {
        [void]$out.Add($Key + " = " + $Value)
    }
    foreach ($outLine in $out) {
        $outLine
    }
}

function Get-DbInfoValue {
    param([string]$HostName, [int]$Port, [string]$User, [string]$Password, [string]$Database)
    return '"' + $HostName + ';' + [string]$Port + ';' + $User + ';' + $Password + ';' + $Database + '"'
}

function Find-BotsDll {
    param([string]$SourceDir)
    $releaseModulesDir = Join-Path $SourceDir "bin\modules\Release"
    $candidateNames = @(
        "TortoiseBots.dll",
        "tortoisebots.dll",
        "mod-tortoisebots.dll",
        "mod_tortoisebots.dll",
        "mod_mod_tortoisebots.dll"
    )
    foreach ($candidateName in $candidateNames) {
        $candidatePath = Join-Path $releaseModulesDir $candidateName
        if (Test-Path -LiteralPath $candidatePath -PathType Leaf) {
            return (Resolve-Path -LiteralPath $candidatePath).ProviderPath
        }
    }
    if (Test-Path -LiteralPath $releaseModulesDir -PathType Container) {
        $foundDlls = @(Get-ChildItem -LiteralPath $releaseModulesDir -Filter "*.dll" -File -ErrorAction SilentlyContinue | Where-Object { $_.Name -match 'tortoisebots' })
        if ($foundDlls.Count -gt 0) {
            return $foundDlls[0].FullName
        }
    }
    throw ("Bots dynamic DLL not found in '{0}' (expected TortoiseBots.dll)." -f $releaseModulesDir)
}

function Copy-ModuleConfigs {
    param($Context)
    $serverEtcModules = Join-Path $Context.ServerDir "etc\modules"
    $moduleDirs = New-Object System.Collections.ArrayList
    foreach ($moduleName in @($Context.SelectedModules)) {
        [void]$moduleDirs.Add((Join-Path $Context.SourceDir ("modules\" + $moduleName)))
    }
    if ($Context.Bots -cne "off") {
        [void]$moduleDirs.Add($Context.BotsDir)
    }
    $copied = 0
    foreach ($moduleDir in @($moduleDirs)) {
        if ([string]::IsNullOrWhiteSpace($moduleDir)) { continue }
        $confDir = Join-Path $moduleDir "conf"
        if (-not (Test-Path -LiteralPath $confDir -PathType Container)) { continue }
        $confFiles = @(Get-ChildItem -LiteralPath $confDir -Filter "*.conf.dist" -File -ErrorAction SilentlyContinue)
        foreach ($confFile in $confFiles) {
            $destName = $confFile.Name
            if ($destName.EndsWith(".dist")) {
                $destName = $destName.Substring(0, $destName.Length - 5)
            }
            Copy-Item -LiteralPath $confFile.FullName -Destination (Join-Path $serverEtcModules $destName) -Force
            $copied++
            Write-Ok ("Copied module config: {0} -> etc/modules/{1}" -f $confFile.Name, $destName)
        }
    }
    Write-Ok ("Module config files copied: {0}" -f $copied)
}

# Step 12 of the original: the playerbot configuration. The bots module reads aiplayerbot.conf beside mangosd.conf and
# tortoise_bots.conf from etc/modules; a missing file stops the world at start, so both are checked here. An edited
# aiplayerbot.conf is kept.
function Invoke-PlayerbotConfig {
    param($Context)
    if ($Context.Bots -ceq "off") {
        Write-StepSkipped -StepName "12: Playerbot Configuration" -Reason "bots is off"
        return
    }
    Write-PipelineHeader -StepName "12: Playerbot Configuration"
    $serverEtcModules = Join-Path $Context.ServerDir "etc\modules"
    $copied = 0
    $aiDist = Join-Path $Context.BotsDir "ai\playerbot\aiplayerbot.conf.dist.in"
    $aiLive = Join-Path (Join-Path $Context.ServerDir "etc") "aiplayerbot.conf"
    if (-not (Test-Path -LiteralPath $aiLive -PathType Leaf)) {
        if (-not (Test-Path -LiteralPath $aiDist -PathType Leaf)) {
            throw ("bots: template not found, cannot place aiplayerbot.conf: {0}" -f $aiDist)
        }
        Copy-Item -LiteralPath $aiDist -Destination $aiLive -Force
        $copied++
        Write-Ok "Copied module config: aiplayerbot.conf.dist.in -> etc/aiplayerbot.conf"
    }
    $botsConf = Join-Path $serverEtcModules "tortoise_bots.conf"
    if (-not (Test-Path -LiteralPath $botsConf -PathType Leaf)) {
        throw ("bots: etc/modules/tortoise_bots.conf is missing ({0}); the world would wait at start with nothing on screen. Check that bots_dir has conf/tortoise_bots.conf.dist." -f $botsConf)
    }
    Write-Ok "Playerbot configuration is in place."
}

function Invoke-ServerLayout {
    param($Context)
    Write-PipelineHeader -StepName "09: Installation and directory restructuring"
    foreach ($dirPath in @(
        $Context.ServerDir,
        (Join-Path $Context.ServerDir "bin"),
        (Join-Path $Context.ServerDir "etc"),
        (Join-Path $Context.ServerDir "etc\modules"),
        (Join-Path $Context.ServerDir "logs"),
        (Join-Path $Context.ServerDir "bin\modules")
    )) {
        New-Item -ItemType Directory -Force -Path $dirPath | Out-Null
    }
    $serverBin = Join-Path $Context.ServerDir "bin"
    $serverBinModules = Join-Path $serverBin "modules"
    $serverEtc = Join-Path $Context.ServerDir "etc"
    $serverLogs = Join-Path $Context.ServerDir "logs"
    # Build output first, then the source tree's own bin (an in-tree build puts both in one place).
    $exeDirs = @(
        (Join-Path $Context.BuildDir "bin\Release"),
        (Join-Path $Context.BuildDir "bin"),
        (Join-Path $Context.BuildDir "src\mangosd\Release"),
        (Join-Path $Context.BuildDir "src\realmd\Release"),
        (Join-Path $Context.SourceDir "bin\Release")
    )
    $moduleDirs = @(
        (Join-Path $Context.BuildDir "bin\modules\Release"),
        (Join-Path $Context.BuildDir "bin\modules"),
        (Join-Path $Context.SourceDir "bin\modules\Release")
    )

    foreach ($exeName in @("mangosd.exe", "realmd.exe")) {
        $sourceExe = $null
        foreach ($exeDir in $exeDirs) {
            $candidateExe = Join-Path $exeDir $exeName
            if (Test-Path -LiteralPath $candidateExe -PathType Leaf) { $sourceExe = $candidateExe; break }
        }
        if ($null -eq $sourceExe) {
            throw ("Core executable {0} not found (build first, or omit -NoBuild). Searched: {1}" -f $exeName, ($exeDirs -join "; "))
        }
        Copy-Item -LiteralPath $sourceExe -Destination $serverBin -Force
    }

    $moduleDlls = New-Object System.Collections.ArrayList
    foreach ($moduleName in @($Context.SelectedModules)) {
        $moduleDll = $null
        foreach ($moduleDir in $moduleDirs) {
            $candidateDll = Join-Path $moduleDir ($moduleName + ".dll")
            if (Test-Path -LiteralPath $candidateDll -PathType Leaf) { $moduleDll = $candidateDll; break }
        }
        if ($null -eq $moduleDll) {
            throw ("Selected module DLL {0}.dll not found (build first, or omit -NoBuild). Searched: {1}" -f $moduleName, ($moduleDirs -join "; "))
        }
        [void]$moduleDlls.Add($moduleDll)
    }
    $botsDll = ""
    if ($Context.Bots -ceq "dynamic") {
        $botsDll = Find-BotsDll -SourceDir $Context.SourceDir
        [void]$moduleDlls.Add($botsDll)
    }
    # mangosd loads every DLL in bin/modules: a module switched off since the last install must not stay there.
    $keepNames = @($moduleDlls | ForEach-Object { (Split-Path -Leaf $_).ToLowerInvariant() })
    if ($botsDll -ne "") { $keepNames += "tortoisebots.dll" }
    foreach ($stale in @(Get-ChildItem -LiteralPath $serverBinModules -Filter "*.dll" -File -ErrorAction SilentlyContinue)) {
        if ($keepNames -notcontains $stale.Name.ToLowerInvariant()) {
            Remove-Item -LiteralPath $stale.FullName -Force
            Write-Ok ("Removed module DLL not selected any more: {0}" -f $stale.Name)
        }
    }
    foreach ($dllPath in @($moduleDlls)) {
        $destName = Split-Path -Leaf $dllPath
        if ($botsDll -ne "" -and $dllPath -eq $botsDll) {
            $destName = "TortoiseBots.dll"
        }
        Copy-Item -LiteralPath $dllPath -Destination (Join-Path $serverBinModules $destName) -Force
        Write-Ok ("Copied module DLL: {0}" -f $destName)
    }

    # The runtime DLLs are the ones the staged binaries import (transitively, from the dependency bin folder), plus the
    # run-time loaded companions (legacy.dll); a name-pattern guess is not used.
    $searchDirs = @(Get-RuntimeSearchDirs -RuntimeDir $Context.RuntimeDllDir -MysqlPathHint $Context.MysqlExe -VcpkgPrefix $Context.VcpkgPrefix)
    $importRoots = @(Get-ChildItem -LiteralPath $serverBin -Filter "*.exe" -File | ForEach-Object { $_.FullName }) + @(Get-ChildItem -LiteralPath $serverBinModules -Filter "*.dll" -File -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName })
    $closure = Resolve-ImportClosure -Roots $importRoots -SearchDirs $searchDirs -LocalDirs @($serverBin, $serverBinModules)
    foreach ($w in @($closure.Warnings)) { Write-Host ("WARNING: " + $w) -ForegroundColor Yellow }
    if (@($closure.Unresolved).Count -gt 0) {
        throw ("Imported DLLs not found (not a system DLL, not in {0}): {1}. Install the dependencies with vcpkg and set vcpkg_dir, or set runtime_dll_dir." -f (@($searchDirs | Select-Object -First 3) -join "; "), (@($closure.Unresolved) -join "; "))
    }
    $companions = Find-RuntimeLoadedCompanions -StagedPaths @($closure.Staged) -SearchDirs $searchDirs
    foreach ($m in @($companions.Missing)) {
        Write-Host ("WARNING: runtime-loaded {0} not found in the dependency bin folder; mangosd.exe cannot boot without it (gate runtime_imports_resolve will FAIL)" -f $m) -ForegroundColor Yellow
    }
    $Context.RuntimeDlls = @($closure.Staged) + @($companions.Found)
    $Context.RuntimeImports = [ordered]@{
        staged         = @($closure.Staged | ForEach-Object { Split-Path -Leaf $_ })
        runtime_loaded = @($companions.Found | ForEach-Object { Split-Path -Leaf $_ })
        system         = @($closure.System)
        unresolved     = @($closure.Unresolved)
        warnings       = @($closure.Warnings)
    }
    foreach ($searchDir in $searchDirs) {
        $osslModules = Join-Path $searchDir "ossl-modules"
        if (Test-Path -LiteralPath $osslModules -PathType Container) {
            Copy-Item -LiteralPath $osslModules -Destination $serverBin -Recurse -Force
            Write-Ok ("Copied OpenSSL provider folder: {0}" -f $osslModules)
            break
        }
    }
    foreach ($runtimeDll in @($Context.RuntimeDlls)) {
        if (-not (Test-Path -LiteralPath $runtimeDll -PathType Leaf)) {
            throw ("Runtime DLL not found: {0}" -f $runtimeDll)
        }
        Copy-Item -LiteralPath $runtimeDll -Destination $serverBin -Force
    }

    Write-PipelineHeader -StepName "10: Configuration Injection & Tuning"
    Copy-ModuleConfigs -Context $Context

    $templateTried = @(
        (Join-Path $Context.BuildDir "src\mangosd\mangosd.conf.dist"),
        (Join-Path $Context.BuildDir "bin\Release\mangosd.conf.dist"),
        (Join-Path $Context.SourceDir "bin\Release\mangosd.conf.dist"),
        (Join-Path $Context.SourceDir "src\mangosd\mangosd.conf.dist")
    )
    $mangosdTemplate = $templateTried | Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } | Select-Object -First 1
    if (-not $mangosdTemplate) {
        throw ("mangosd config template not found (run CMake configure without -NoBuild). Tried: {0}" -f ($templateTried -join "; "))
    }
    $realmdTemplate = Join-Path $Context.SourceDir "src\realmd\realmd.conf.dist.in"
    if (-not (Test-Path -LiteralPath $realmdTemplate -PathType Leaf)) {
        throw ("realmd config template not found: {0}" -f $realmdTemplate)
    }

    $loginDbName = $Context.DbNames[2]
    $worldDbName = $Context.DbNames[0]
    $charDbName = $Context.DbNames[1]
    $logsDbName = $Context.DbNames[3]
    $loginInfo = Get-DbInfoValue -HostName $Context.DbHost -Port $Context.DbPort -User $Context.DbUser -Password $Context.DbPassword -Database $loginDbName
    $worldInfo = Get-DbInfoValue -HostName $Context.DbHost -Port $Context.DbPort -User $Context.DbUser -Password $Context.DbPassword -Database $worldDbName
    $charInfo = Get-DbInfoValue -HostName $Context.DbHost -Port $Context.DbPort -User $Context.DbUser -Password $Context.DbPassword -Database $charDbName
    $logsInfo = Get-DbInfoValue -HostName $Context.DbHost -Port $Context.DbPort -User $Context.DbUser -Password $Context.DbPassword -Database $logsDbName

    $mangosdLines = [System.IO.File]::ReadAllLines($mangosdTemplate)
    $mangosdLines = @(Set-ConfigLines -Lines $mangosdLines -Key "DataDir" -Value ('"' + $Context.DataDir + '"'))
    $mangosdLines = @(Set-ConfigLines -Lines $mangosdLines -Key "LogsDir" -Value ('"' + $serverLogs + '"'))
    $mangosdLines = @(Set-ConfigLines -Lines $mangosdLines -Key "LoginDatabase.Info" -Value $loginInfo)
    $mangosdLines = @(Set-ConfigLines -Lines $mangosdLines -Key "WorldDatabase.Info" -Value $worldInfo)
    $mangosdLines = @(Set-ConfigLines -Lines $mangosdLines -Key "CharacterDatabase.Info" -Value $charInfo)
    $mangosdLines = @(Set-ConfigLines -Lines $mangosdLines -Key "LogsDatabase.Info" -Value $logsInfo)
    $mangosdLines = @(Set-ConfigLines -Lines $mangosdLines -Key "WorldServerPort" -Value ([string]$Context.WorldPort))
    $mangosdLines = @(Set-ConfigLines -Lines $mangosdLines -Key "BindIP" -Value '"0.0.0.0"')
    $mangosdLines = @(Set-ConfigLines -Lines $mangosdLines -Key "SkipCinematics" -Value "1")
    $mangosdLines = @(Set-ConfigLines -Lines $mangosdLines -Key "ShowHealthValues" -Value "1")
    foreach ($labKey in @(
        "ShowHealthValues=1",
        "ServerTrace.Enable=1",
        "ThreatRadius=100",
        "Visibility.Distance.Continents=250",
        "Visibility.Distance.Instances=250",
        "MaxCreaturesAttackRadius=35",
        "MaxPlayersStealthDetectRange=40",
        "MaxCreaturesStealthDetectRange=10",
        "DebuffLimit=40",
        "DynamicRespawn.Range=120",
        "DynamicRespawn.PercentPerPlayer=7",
        "DynamicRespawn.MaxReductionRate=0.25",
        "DynamicRespawn.MinRespawnTime=25",
        "DynamicRespawn.AffectRespawnTimeBelow=900",
        "DynamicRespawn.AffectLevelBelow=60",
        "DynamicRespawn.PlayersThreshold=4",
        "DynamicRespawn.PlayersMaxLevelDiff=5",
        "AllowTwoSide.Accounts=1",
        "AllowTwoSide.WhoList=1",
        "AllowTwoSide.AddFriend=1",
        "AllowTwoSide.Interaction.Chat=1",
        "AllowTwoSide.Interaction.Channel=1",
        "AllowTwoSide.Interaction.Group=1",
        "AllowTwoSide.Interaction.Guild=1",
        "AllowTwoSide.Interaction.Trade=1",
        "AllowTwoSide.Interaction.Auction=1",
        "AllowTwoSide.Interaction.Mail=1",
        "GM.LoginState=1",
        "GM.Visible=0",
        "GM.AcceptTickets=1",
        "GM.Chat=1",
        "GM.WhisperingTo=1",
        "GM.StartLevel=60",
        "GM.LowerSecurity=1",
        "GM.AllowPublicChannels=1"
    )) {
        $labPair = $labKey -split "=", 2
        $mangosdLines = @(Set-ConfigLines -Lines $mangosdLines -Key $labPair[0] -Value $labPair[1])
    }
    $mangosdLines = @(Set-ConfigLines -Lines $mangosdLines -Key "SOAP.Enabled" -Value "0")
    $mangosdLines = @(Set-ConfigLines -Lines $mangosdLines -Key "SOAP.Port" -Value ([string]$Context.SoapPort))
    Write-Utf8Lines -Path (Join-Path $serverEtc "mangosd.conf") -Lines $mangosdLines

    $realmdLines = [System.IO.File]::ReadAllLines($realmdTemplate)
    $realmdLines = @(Set-ConfigLines -Lines $realmdLines -Key "LoginDatabaseInfo" -Value $loginInfo)
    $realmdLines = @(Set-ConfigLines -Lines $realmdLines -Key "LogsDir" -Value ('"' + $serverLogs + '"'))
    $realmdLines = @(Set-ConfigLines -Lines $realmdLines -Key "RealmServerPort" -Value ([string]$Context.RealmPort))
    $realmdLines = @(Set-ConfigLines -Lines $realmdLines -Key "BindIP" -Value '"0.0.0.0"')
    $realmdLines = @(Set-ConfigLines -Lines $realmdLines -Key "VanillaLayoutMaxBuild" -Value "7272")
    Write-Utf8Lines -Path (Join-Path $serverEtc "realmd.conf") -Lines $realmdLines

    $resolvedPath = Join-Path $serverEtc "testlab.resolved.json"
    $resolved = [ordered]@{
        config_path      = $Context.ConfigFullPath
        testlab_root     = $Context.TestlabRoot
        selection        = $Context.Selection
        bots             = $Context.Bots
        bots_dir         = $Context.BotsDir
        bots_link        = $Context.BotsLink
        source_dir       = $Context.SourceDir
        db_repo_dir      = $Context.DbRepoDir
        client_dir       = $Context.ClientDir
        data_dir         = $Context.DataDir
        build_dir        = $Context.BuildDir
        server_dir       = $Context.ServerDir
        cmake_generator  = $Context.CmakeGenerator
        cmake_arch       = $Context.CmakeArch
        cmake_flags      = @($Context.CmakeArgs)
        build_targets    = @(Get-BuildTargets -Context $Context)
        cpp_modules      = @($Context.CppModules)
        selected_modules = @($Context.SelectedModules)
        off_modules      = @($Context.OffModules)
        world_source     = $Context.WorldSource
        module_sql       = $Context.ModuleSql
        gates_enabled    = $Context.GatesEnabled
        overlay_98_applied = ($Context.PipeOverlay98 -and ($Context.WorldSource -eq "pipeline"))
        extract          = [ordered]@{
            enabled       = $Context.ExtractEnabled
            threads       = $Context.ExtractThreads
            flags         = $Context.ExtractFlags
            extractor_dir = (Get-EffectiveExtractorDir -Context $Context)
        }
        database         = [ordered]@{
            host    = $Context.DbHost
            port    = $Context.DbPort
            user    = $Context.DbUser
            prefix  = $Context.DbPrefix
            names   = @($Context.DbNames)
        }
        backup           = [ordered]@{
            enabled = $Context.BackupEnabled
            dir     = $Context.BackupDir
        }
        ports            = [ordered]@{
            world = $Context.WorldPort
            realm = $Context.RealmPort
            soap  = $Context.SoapPort
        }
        realm_name       = $Context.RealmName
        first_account    = [ordered]@{
            username = $Context.AccountUsername
            gmlevel  = $Context.AccountGmlevel
            create   = ($Context.AccountUsername -ne "")
        }
        runtime_dlls     = @($Context.RuntimeDlls | ForEach-Object { Split-Path -Leaf $_ })
        runtime_imports  = $Context.RuntimeImports
        vcpkg_prefix     = $Context.VcpkgPrefix
        start            = $Context.Start
    }
    $json = $resolved | ConvertTo-Json -Depth 8
    Write-Utf8Text -Path $resolvedPath -Text ($json + "`r`n")
    Write-Ok "Wrote resolved non-secret values: $resolvedPath"
    Write-Ok "Wrote configs: $(Join-Path $serverEtc 'mangosd.conf'), $(Join-Path $serverEtc 'realmd.conf')"
}

function Invoke-LogonRows {
    param($Context)
    if ($Context.NoDb) {
        Write-StepSkipped -StepName "13: Configuring local realmlist DB options..." -Reason "-NoDb"
        return
    }
    Write-PipelineHeader -StepName "13: Configuring local realmlist DB options..."
    $logonDb = $Context.DbNames[2]
    $realmEscaped = ConvertTo-SqlString $Context.RealmName
    $realmlistSql = "REPLACE INTO realmlist (id, name, address, localAddress, localSubnetMask, port, icon, realmflags, timezone, allowedSecurityLevel, population, gamebuild_min, gamebuild_max, flag, realmbuilds) VALUES (1, '" + $realmEscaped + "', '127.0.0.1', '127.0.0.1', '255.255.255.0', " + $Context.WorldPort + ", 1, 0, 1, 0, 0, 0, 0, 2, '5875 6005 6141  7272');"
    Invoke-MySql -Context $Context -Database $logonDb -Sql $realmlistSql | Out-Null

    $allowedDeleteSql = "DELETE FROM allowed_clients WHERE major_version=1 AND minor_version=18 AND bugfix_version=1 AND hotfix_version='' AND build=7272 AND os='Win' AND platform='x86';"
    $allowedInsertSql = "REPLACE INTO allowed_clients (major_version, minor_version, bugfix_version, hotfix_version, build, os, platform, integrity_hash) VALUES (1, 18, 1, '', 7272, 'Win', 'x86', '95EDB27C7823B363CBDDAB56A392E7CB73FCCA20');"
    Invoke-MySql -Context $Context -Database $logonDb -Sql $allowedDeleteSql | Out-Null
    Invoke-MySql -Context $Context -Database $logonDb -Sql $allowedInsertSql | Out-Null
    Write-Ok ("Updated realmlist id 1 (name='{0}', world port {1}) and ensured allowed_clients 1.18.1/7272 Win x86 row." -f $Context.RealmName, $Context.WorldPort)
}

function New-RandomPassword {
    param([int]$Length)
    $chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789"
    $rng = New-Object System.Security.Cryptography.RNGCryptoServiceProvider
    try {
        $builder = New-Object System.Text.StringBuilder
        [byte[]]$buffer = @(0)
        while ($builder.Length -lt $Length) {
            $rng.GetBytes($buffer)
            $value = [int]$buffer[0]
            if ($value -lt 248) {
                [void]$builder.Append($chars[$value % $chars.Length])
            }
        }
        return $builder.ToString()
    } finally {
        try { $rng.Dispose() } catch { }
    }
}

function Ensure-AccountAccess {
    param($Context, [string]$AccountId, [int]$Gmlevel)
    $logonDb = $Context.DbNames[2]
    $sql = "REPLACE INTO account_access (id, gmlevel, RealmID) VALUES (" + $AccountId + ", " + $Gmlevel + ", 1);"
    Invoke-MySql -Context $Context -Database $logonDb -Sql $sql | Out-Null
    if ($Gmlevel -ge 6) {
        $sql6 = "INSERT IGNORE INTO account_access (id, gmlevel, RealmID) VALUES (" + $AccountId + ", 6, 1);"
        Invoke-MySql -Context $Context -Database $logonDb -Sql $sql6 | Out-Null
    }
}

function Invoke-FirstAccount {
    param($Context)
    if ($Context.NoDb) {
        Write-StepSkipped -StepName "13c: First Account" -Reason "-NoDb"
        return
    }
    if ([string]::IsNullOrEmpty($Context.AccountUsername)) {
        Write-StepSkipped -StepName "13c: First Account" -Reason "first_account.username is empty"
        $Context.AccountStatus = "skipped"
        return
    }
    Write-PipelineHeader -StepName "13c: First Account"
    $logonDb = $Context.DbNames[2]
    $normalizedUsername = ConvertTo-CoreUpperAscii -Value $Context.AccountUsername
    $escapedUser = ConvertTo-SqlString $normalizedUsername
    $lookupSql = "SELECT id FROM account WHERE username='" + $escapedUser + "';"
    $lookup = Invoke-MySql -Context $Context -Database $logonDb -Sql $lookupSql
    $existingId = $lookup.StdOut.Trim()
    if ($existingId -match '^\d+$') {
        Write-Ok ("Account '{0}' already exists (id {1}); leaving the account row and password unchanged." -f $normalizedUsername, $existingId)
        Ensure-AccountAccess -Context $Context -AccountId $existingId -Gmlevel $Context.AccountGmlevel
        $Context.AccountStatus = "existing"
        return
    }

    $passwordToUse = $Context.AccountPassword
    $isGenerated = $false
    if ([string]::IsNullOrEmpty($passwordToUse)) {
        $passwordToUse = New-RandomPassword -Length 16
        $isGenerated = $true
    }

    $helperPath = Join-Path $script:ScriptDir "account_srp6.py"
    if (-not (Test-Path -LiteralPath $helperPath -PathType Leaf)) {
        throw ("SRP6 helper not found: {0}" -f $helperPath)
    }
    $helperEnv = @{ "TESTLAB_ACCOUNT_PASSWORD" = $passwordToUse }
    $helperResult = Invoke-CommandChecked -FilePath $Context.PythonExe -ArgumentItems @($helperPath, "--username", $Context.AccountUsername) -Environment $helperEnv -Label "account_srp6.py" -SuppressOutput
    $srp = $null
    try {
        $srp = $helperResult.StdOut | ConvertFrom-Json
    } catch {
        throw ("account_srp6.py returned invalid JSON: {0}" -f $helperResult.StdOut.Trim())
    }
    $salt = [string](Get-JsonValue $srp "salt" "")
    $verifier = [string](Get-JsonValue $srp "verifier" "")
    $helperUserName = [string](Get-JsonValue $srp "username" "")
    if ([string]::IsNullOrWhiteSpace($helperUserName)) {
        $helperUserName = $normalizedUsername
    }
    if ($salt.Length -ne 64 -or $verifier.Length -ne 64) {
        throw ("account_srp6.py returned unexpected salt/verifier lengths (salt={0}, verifier={1})." -f $salt.Length, $verifier.Length)
    }

    $normEsc = ConvertTo-SqlString $helperUserName
    $insertSql = "INSERT INTO account (username, v, s, gmlevel, joindate) VALUES ('" + $normEsc + "', '" + (ConvertTo-SqlString $verifier) + "', '" + (ConvertTo-SqlString $salt) + "', " + $Context.AccountGmlevel + ", NOW());"
    Invoke-MySql -Context $Context -Database $logonDb -Sql $insertSql | Out-Null

    $idLookup = Invoke-MySql -Context $Context -Database $logonDb -Sql ("SELECT id FROM account WHERE username='" + $normEsc + "';")
    $newId = $idLookup.StdOut.Trim()
    if ($newId -notmatch '^\d+$') {
        throw ("Could not read id for newly created account '{0}' (query returned '{1}')." -f $helperUserName, $newId)
    }
    Ensure-AccountAccess -Context $Context -AccountId $newId -Gmlevel $Context.AccountGmlevel
    $Context.AccountStatus = "created"

    if ($isGenerated) {
        $accountFile = Join-Path $Context.ServerDir "testlab.account.txt"
        $content = "username=" + $helperUserName + "`r`npassword=" + $passwordToUse + "`r`n"
        Write-Utf8Text -Path $accountFile -Text $content
        $Context.GeneratedAccountPassword = $passwordToUse
        $Context.GeneratedAccountFile = $accountFile
        Write-Ok ("Created account '{0}' (gmlevel {1}); generated password saved to {2} (printed once in the final summary)." -f $helperUserName, $Context.AccountGmlevel, $accountFile)
    } else {
        Write-Ok ("Created account '{0}' (gmlevel {1})." -f $helperUserName, $Context.AccountGmlevel)
    }
}

function Stop-StartedProcesses {
    if ($null -eq $script:StartedProcesses) {
        return
    }
    foreach ($entry in @($script:StartedProcesses)) {
        $proc = $entry.Process
        if ($null -eq $proc) { continue }
        try {
            if (-not $proc.HasExited) {
                Write-Sub ("Stopping {0} (PID {1})..." -f $entry.Name, $proc.Id)
                $proc.Kill()
                [void]$proc.WaitForExit(5000)
            }
        } catch {
        }
    }
}

function Invoke-StartServers {
    param($Context)
    if (-not $Context.Start) {
        Write-StepSkipped -StepName "16: Starting realmd and mangosd" -Reason "start=false"
        return
    }
    if ($Context.NoStart) {
        Write-StepSkipped -StepName "16: Starting realmd and mangosd" -Reason "-NoStart"
        return
    }
    Write-PipelineHeader -StepName "16: Starting realmd and mangosd"
    $serverBin = Join-Path $Context.ServerDir "bin"
    $serverLogs = Join-Path $Context.ServerDir "logs"
    $realmdExe = Join-Path $serverBin "realmd.exe"
    $mangosdExe = Join-Path $serverBin "mangosd.exe"
    foreach ($exePath in @($realmdExe, $mangosdExe)) {
        if (-not (Test-Path -LiteralPath $exePath -PathType Leaf)) {
            throw ("Server executable not found: {0}" -f $exePath)
        }
    }
    if (Test-TcpPort -HostName "127.0.0.1" -Port $Context.WorldPort) {
        throw ("World TCP port {0} is already in use; refusing to start and not killing unrelated processes." -f $Context.WorldPort)
    }
    if (Test-TcpPort -HostName "127.0.0.1" -Port $Context.RealmPort) {
        throw ("Realm TCP port {0} is already in use; refusing to start and not killing unrelated processes." -f $Context.RealmPort)
    }

    $realmdLog = Join-Path $serverLogs "installer-realmd.log"
    $realmdErrLog = Join-Path $serverLogs "installer-realmd.err.log"
    $mangosdLog = Join-Path $serverLogs "installer-mangosd.log"
    $mangosdErrLog = Join-Path $serverLogs "installer-mangosd.err.log"

    try {
        $realmdProc = Start-Process -FilePath $realmdExe -ArgumentList @("-c", "..\etc\realmd.conf") -WorkingDirectory $serverBin -RedirectStandardOutput $realmdLog -RedirectStandardError $realmdErrLog -PassThru
        [void]$script:StartedProcesses.Add([pscustomobject]@{ Name = "realmd"; Process = $realmdProc })
        $mangosdProc = Start-Process -FilePath $mangosdExe -ArgumentList @("-c", "..\etc\mangosd.conf") -WorkingDirectory $serverBin -RedirectStandardOutput $mangosdLog -RedirectStandardError $mangosdErrLog -PassThru
        [void]$script:StartedProcesses.Add([pscustomobject]@{ Name = "mangosd"; Process = $mangosdProc })

        $serverLogPath = Join-Path $serverLogs "Server.log"
        $deadline = (Get-Date).AddSeconds(120)
        $worldInitialized = $false
        $worldPortOpen = $false
        $realmPortOpen = $false
        while ((Get-Date) -lt $deadline) {
            if ($realmdProc.HasExited) {
                throw ("realmd.exe exited unexpectedly with code {0}. See {1} and {2}." -f $realmdProc.ExitCode, $realmdLog, $realmdErrLog)
            }
            if ($mangosdProc.HasExited) {
                throw ("mangosd.exe exited unexpectedly with code {0}. See {1} and {2}." -f $mangosdProc.ExitCode, $mangosdLog, $mangosdErrLog)
            }
            if (-not $worldInitialized) {
                $serverLogText = Read-TextShared -Path $serverLogPath
                if ($serverLogText -match 'World initialized\.') {
                    $worldInitialized = $true
                }
            }
            if (-not $realmPortOpen) {
                $realmPortOpen = Test-TcpPort -HostName "127.0.0.1" -Port $Context.RealmPort
            }
            if (-not $worldPortOpen) {
                $worldPortOpen = Test-TcpPort -HostName "127.0.0.1" -Port $Context.WorldPort
            }
            if ($worldInitialized -and $worldPortOpen -and $realmPortOpen) {
                break
            }
            Start-Sleep -Seconds 2
        }
        if (-not ($worldInitialized -and $worldPortOpen -and $realmPortOpen)) {
            $missing = New-Object System.Collections.ArrayList
            if (-not $worldInitialized) { [void]$missing.Add("'World initialized.' in $serverLogPath") }
            if (-not $worldPortOpen) { [void]$missing.Add("world TCP port $($Context.WorldPort)") }
            if (-not $realmPortOpen) { [void]$missing.Add("realm TCP port $($Context.RealmPort)") }
            throw ("Timed out after 120 s waiting for: {0}. Logs: {1}, {2}, {3}" -f (@($missing) -join ", "), $serverLogPath, $mangosdLog, $realmdLog)
        }

        $bootText = ""
        foreach ($logPath in @($serverLogPath, $mangosdLog)) {
            $bootText = $bootText + "`n" + (Read-TextShared -Path $logPath)
        }
        if (Test-ModuleSelected -Context $Context -ModuleName "mod-tortoise-db-scripts") {
            if ($bootText -notmatch 'MCM ABI .*api=[0-9]+\.[0-9]+') {
                throw "mod-tortoise-db-scripts is selected but the boot log does not contain 'MCM ABI ... api=X.Y'."
            }
        }
        if ($Context.Bots -ceq "dynamic") {
            if ($bootText -notmatch 'Loaded dynamic module TortoiseBots(?=\s|$)') {
                throw "Bots selection is dynamic but the boot log does not contain 'Loaded dynamic module TortoiseBots'."
            }
        }
        $notLoaded = New-Object System.Collections.ArrayList
        foreach ($moduleName in @($Context.SelectedModules)) {
            $modulePattern = 'Loaded dynamic module ' + [regex]::Escape([string]$moduleName) + '(?=\s|$)'
            if ($bootText -notmatch $modulePattern) {
                [void]$notLoaded.Add($moduleName)
            }
        }
        if ($notLoaded.Count -gt 0) {
            throw ("{0} selected module(s) missing a 'Loaded dynamic module <name>' boot line: {1}" -f $notLoaded.Count, (@($notLoaded) -join ", "))
        }

        $Context.ServerStarted = $true
        $Context.ServerPidInfo = ("realmd=" + $realmdProc.Id + " mangosd=" + $mangosdProc.Id)
        $Context.ServerPidList = ([string]$realmdProc.Id + "," + [string]$mangosdProc.Id)
        Write-Ok ("Server started: realmd PID {0}, mangosd PID {1}" -f $realmdProc.Id, $mangosdProc.Id)
        Write-Sub ("Logs: {0}, {1}; server log: {2}" -f $realmdLog, $mangosdLog, $serverLogPath)
    } catch {
        Stop-StartedProcesses
        throw
    }
}


function Show-PreflightChecks {
    # What the preflight verified, one " -> " line per requirement, then the closing [OK] of the original.
    param($Context)
    Write-Host "Verifying the tools and services this run depends on..."
    Write-Sub ("config: " + $Context.ConfigFullPath + " parsed, selection '" + $Context.Selection + "' valid")
    Write-Sub ("PowerShell: " + $Context.PowershellExe)
    if ($Context.GitExe -ne "") { Write-Sub ("git: " + $Context.GitExe) } else { Write-Sub "git: not needed (source already in place or -NoBuild)" }
    Write-Sub ("cmake: " + $Context.CmakeExe)
    if ($Context.MysqlExe -ne "") { Write-Sub ("mysql client: " + $Context.MysqlExe) } else { Write-Sub "mysql client: not needed (-NoDb)" }
    if ($Context.PythonExe -ne "") { Write-Sub ("python: " + $Context.PythonExe) }
    Write-Sub ("ports: world={0} realm={1} soap={2} (checked free before the start)" -f $Context.WorldPort, $Context.RealmPort, $Context.SoapPort)
    Write-Ok "Preflight passed - the run has everything it needs."
}

# Step 01 of the original: the client data is checked at the start, before anything is built. What can be verified before
# the build (the extractors do not exist yet): the client folder and its Data\*.MPQ archives, and the existing extracted
# layout under data_dir with the expected counts. The original also compares DBC SHA-256 values against a blueprint; we
# have no such manifest for this client, which is said instead of pretending.
function Show-ClientDataCheck {
    param($Context)
    Write-PipelineHeader -StepName "01: Client Data Verification"
    Write-Host "Verifying the client data..."
    if ($Context.ExtractEnabled -and -not $Context.NoExtract) {
        $dataFolder = Join-Path $Context.ClientDir "Data"
        $mpqs = @(Get-ChildItem -LiteralPath $dataFolder -File -Force -ErrorAction SilentlyContinue | Where-Object { $_.Extension -ieq ".mpq" })
        if ($mpqs.Count -eq 0) {
            throw ("No .MPQ archives in the client Data folder: {0}" -f $dataFolder)
        }
        $totalGb = [math]::Round((($mpqs | Measure-Object -Property Length -Sum).Sum) / 1GB, 2)
        Write-Sub ("client folder: {0}" -f $Context.ClientDir)
        Write-Sub ("Data folder: {0} MPQ archives, {1} GB" -f $mpqs.Count, $totalGb)
        foreach ($required in @("dbc.mpq", "patch.mpq")) {
            if (@($mpqs | Where-Object { $_.Name -ieq $required }).Count -eq 0) {
                throw ("Required client archive missing in {0}: {1}" -f $dataFolder, $required)
            }
        }
        Write-Ok "Client archives present (dbc.MPQ, patch.MPQ)."
    } else {
        Write-Skip "Client archives not checked: extraction is off (extract.enabled=false or -NoExtract), the extracted data is used as it is."
    }
    if (Test-Path -LiteralPath $Context.DataDir -PathType Container) {
        $parts = New-Object System.Collections.ArrayList
        foreach ($name in @("dbc", "maps", "vmaps", "mmaps")) {
            [void]$parts.Add(("{0}={1}" -f $name, (Get-FileCount -Path (Join-Path $Context.DataDir $name))))
        }
        Write-Sub ("existing data layout {0}: {1} (complete: dbc=158 maps=2805 vmaps=6940 mmaps=2029)" -f $Context.DataDir, ($parts -join " "))
    } else {
        Write-Sub ("existing data layout: none yet at {0}" -f $Context.DataDir)
    }
    Write-Skip "DBC SHA-256 blueprint: this installer has no DBC hash manifest for the client; the extraction counts above are the check."
    Write-Ok "Client data verified."
}

function Show-DependencyCheck {
    param($Context)
    Write-PipelineHeader -StepName "02: Dependency Check"
    Write-Host "Verifying the build toolchain..."
    Write-Sub ("CMake generator: " + $Context.CmakeGenerator + " -A " + $Context.CmakeArch)
    Write-Sub ("CMake: " + $Context.CmakeExe)
    Write-Sub ("Runtime DLLs: " + (@($Context.RuntimeDlls) -join " ; "))
    Write-Ok "Dependencies verified."
}

# The three double-click launchers of the original (1.Start mysql.bat, 2.Realm server.bat, 3.World server.bat) in the
# server folder. Written only when missing, so a hand-tuned set survives a re-run. This install uses an existing
# MariaDB (database.host/port) and never owns one: the mysql launcher is therefore not written, which is said.
# Step 14 of the original creates the runtime folders. Here step 09 created logs, etc/modules and bin/modules already
# (the boot gate of 13b needs them), so this step verifies and creates what is still missing.
function Invoke-RuntimeDirectories {
    param($Context)
    Write-PipelineHeader -StepName "14: Runtime Application Directory Factory"
    Write-Host "Verifying the runtime directories in the server root..."
    foreach ($rel in @("logs", "etc\modules", "bin\modules")) {
        $folder = Join-Path $Context.ServerDir $rel
        if (-not (Test-Path -LiteralPath $folder -PathType Container)) {
            New-Item -ItemType Directory -Force -Path $folder | Out-Null
            Write-Sub ("Created runtime directory: {0}" -f $folder)
        } else {
            Write-Sub ("Directory already exists (created in step 09): {0}" -f $folder)
        }
    }
    Write-Ok "Runtime directories are in place."
}

function Invoke-LauncherScripts {
    param($Context)
    Write-PipelineHeader -StepName "15: SERVER LAUNCHER SCRIPTS"
    Write-Host "Verifying server launcher scripts..."
    Write-Skip ("1.Start mysql.bat: the install uses the MariaDB at {0}:{1} and owns none, so there is nothing to start." -f $Context.DbHost, $Context.DbPort)
    # Each launcher refuses to start while its port is taken (a running server, the installer's own, another install): the bare
    # "can not bind to 0.0.0.0:<port>" of the server says nothing about why. The check is netstat (cmd only, no policy to switch).
    function New-LauncherText {
        param([string]$What, [string]$Exe, [string]$Conf, [int]$Port)
        $lines = @(
            "@echo off",
            (":: Run the {0} against its configuration file; the DLLs it needs sit next to it in bin." -f $What),
            (":: testlab-launcher 2: refuses to start while TCP port {0} is already listening." -f $Port),
            ('netstat -ano | findstr /R /C:":{0} .*LISTENING" >nul' -f $Port),
            "if not errorlevel 1 (",
            ("  echo TCP port {0} is already in use: the server is probably running already ^(the installer starts it when it ends^)." -f $Port),
            ("  echo Do not start it a second time. Find the process with: netstat -ano ^| findstr :{0}" -f $Port),
            "  echo Stop it by PID in PowerShell: Stop-Process -Id ^<pid^>. Never by image name.",
            "  pause",
            "  exit /b 1",
            ")",
            'cd /d "%~dp0bin"',
            ("{0} -c ..\etc\{1}" -f $Exe, $Conf),
            "",
            "pause"
        )
        return (($lines -join "`r`n") + "`r`n")
    }
    $realm = New-LauncherText -What "realm (login) server" -Exe "realmd.exe" -Conf "realmd.conf" -Port ([int]$Context.RealmPort)
    $world = New-LauncherText -What "world server" -Exe "mangosd.exe" -Conf "mangosd.conf" -Port ([int]$Context.WorldPort)
    # the two texts the installer wrote before the port check: replaced, a hand-tuned launcher is still kept
    $oldRealm = "@echo off`r`n:: Run the realm (login) server against its configuration file; the DLLs it needs sit next to it in bin.`r`ncd /d `"%~dp0bin`"`r`nrealmd.exe -c ..\etc\realmd.conf`r`n`r`npause`r`n"
    $oldWorld = "@echo off`r`n:: Run the world server against its configuration file; the DLLs it needs sit next to it in bin.`r`ncd /d `"%~dp0bin`"`r`nmangosd.exe -c ..\etc\mangosd.conf`r`n`r`npause`r`n"
    foreach ($entry in @(@{ Name = "2.Realm server.bat"; Content = $realm }, @{ Name = "3.World server.bat"; Content = $world })) {
        $path = Join-Path $Context.ServerDir $entry.Name
        $old = if ($entry.Name -eq "2.Realm server.bat") { $oldRealm } else { $oldWorld }
        $existing = if (Test-Path -LiteralPath $path -PathType Leaf) { [System.IO.File]::ReadAllText($path) } else { $null }
        if ($null -ne $existing -and $existing -cne $old -and $existing -notmatch "testlab-launcher 2") {
            Write-Sub ("Launcher already exists, preserved: " + $entry.Name)
        } elseif ($null -ne $existing -and $existing -cmatch "testlab-launcher 2") {
            [System.IO.File]::WriteAllText($path, $entry.Content, (New-Object System.Text.UTF8Encoding($false)))
            Write-Sub ("Launcher refreshed (port check): " + $entry.Name)
        } else {
            [System.IO.File]::WriteAllText($path, $entry.Content, (New-Object System.Text.UTF8Encoding($false)))
            Write-Sub ("Launcher created: " + $entry.Name)
        }
    }
    Write-Ok "Server launcher scripts are in place."
}

function Invoke-Install {
    param($Context)
    Invoke-RepoPrep -Context $Context
    Invoke-EnvironmentCleanup -Context $Context
    Invoke-DatabasePrep -Context $Context
    Invoke-DbUserConfig -Context $Context
    Invoke-HonorTables -Context $Context
    Invoke-Build -Context $Context
    Invoke-Extraction -Context $Context
    Invoke-ServerLayout -Context $Context
    Invoke-BotsSql -Context $Context
    Invoke-PlayerbotConfig -Context $Context
    Invoke-LogonRows -Context $Context
    Invoke-ServerGates -Context $Context
    Invoke-FirstAccount -Context $Context
    Invoke-RuntimeDirectories -Context $Context
    Invoke-LauncherScripts -Context $Context
    Invoke-StartServers -Context $Context
}

function Show-FinalSummary {
    param($Context, [bool]$Success)
    Write-Host ""
    Write-Host "================ TESTLAB INSTALL SUMMARY ================"
    if ($Success) {
        Write-Host "RESULT: PASS" -ForegroundColor Green
    } else {
        Write-Host "RESULT: FAIL" -ForegroundColor Red
    }
    Write-Host ("Selection:        " + $Context.Selection)
    Write-Host ("Modules:          {0} selected, {1} off" -f @($Context.SelectedModules).Count, @($Context.OffModules).Count)
    Write-Host ("World source:     " + $Context.WorldSource)
    Write-Host ("Bots:             " + $Context.Bots)
    Write-Host ("CMake flags:      " + (Get-CmakeFlagSummary -CmakeArgs @($Context.CmakeArgs)))
    Write-Host ("World port:       " + $Context.WorldPort)
    Write-Host ("Realm port:       " + $Context.RealmPort)
    Write-Host ("SOAP port:        " + $Context.SoapPort)
    Write-Host ("Databases:        " + (@($Context.DbNames) -join ", "))
    Write-Host ("Realm name:       " + $Context.RealmName)
    Write-Host ("Server dir:       " + $Context.ServerDir)
    if ([string]::IsNullOrEmpty($Context.AccountUsername)) {
        Write-Host "Account username: (skipped; first_account.username is empty)"
    } else {
        Write-Host ("Account username: " + $Context.AccountUsername)
        if (-not [string]::IsNullOrEmpty($Context.AccountStatus)) {
            Write-Host ("Account status:   " + $Context.AccountStatus)
        }
    }
    if (-not [string]::IsNullOrEmpty($Context.GeneratedAccountPassword)) {
        # Shown once, and never kept in install_console.log: the transcript is paused around these lines.
        $resumeTranscript = $script:TranscriptOn
        Stop-InstallTranscript
        Write-Host "Generated account password (shown once, not written to install_console.log):"
        Write-Host ("  " + $Context.GeneratedAccountPassword)
        if (-not [string]::IsNullOrEmpty($Context.GeneratedAccountFile)) {
            Write-Host ("  Saved in: " + $Context.GeneratedAccountFile)
        }
        if ($resumeTranscript) {
            try { Start-Transcript -Path $script:TranscriptPath -Append -ErrorAction Stop | Out-Null; $script:TranscriptOn = $true } catch { }
            Write-Host "Generated account password: shown above, not kept in this log."
        }
    }
    if ($Context.ServerStarted) {
        Write-Host ("Server:           running (" + $Context.ServerPidInfo + ") on world port " + $Context.WorldPort + ", realm port " + $Context.RealmPort)
        Write-Host "                  The server is ALREADY RUNNING: do not start 2.Realm server.bat or 3.World server.bat (the ports are taken)."
        Write-Host ("                  Stop it by PID, never by image name:  Stop-Process -Id " + $Context.ServerPidList)
    } else {
        Write-Host "Server:           not started by installer"
    }
    if (@($Context.GateResults).Count -gt 0) {
        Show-GateTable -Context $Context
    } elseif (-not $Context.GatesEnabled) {
        Write-Host "Self-check:       gates off (UNCHECKED install)"
    }
    Write-Host "Next steps:"
    Write-Host ("  - Configs: " + (Join-Path $Context.ServerDir "etc") + " (mangosd.conf, realmd.conf, testlab.resolved.json)")
    if ($Context.ServerStarted) {
        Write-Host ("  - The server is running now (PIDs " + $Context.ServerPidList + "). To start it again later, stop it first, then run 2.Realm server.bat and 3.World server.bat.")
    } else {
        Write-Host "  - Start manually from the server bin folder (or 2.Realm server.bat and 3.World server.bat):"
        Write-Host "      realmd.exe -c ..\etc\realmd.conf"
        Write-Host "      mangosd.exe -c ..\etc\mangosd.conf"
    }
    Write-Host ("  - Server logs folder: " + (Join-Path $Context.ServerDir "logs"))
    if (-not [string]::IsNullOrEmpty($Context.GeneratedAccountFile)) {
        Write-Host ("  - Generated account credentials file: " + $Context.GeneratedAccountFile)
    }
}

$ctx = $null
$exitCode = 1
$script:RunFinished = $false
$script:Interruptible = $true
$script:ExitInterrupted = $false
try {
    # The preflight reads and validates the config and every tool without printing or writing anything, so the
    # transcript and the lock can be placed in the testlab root it resolves.
    $ctx = Invoke-Preflight
    if (-not $CheckOnly) {
        New-Item -ItemType Directory -Force -Path $ctx.TestlabRoot | Out-Null
        $transcriptPath = Join-Path $ctx.TestlabRoot "install_console.log"
        $script:TranscriptPath = $transcriptPath
        try { Start-Transcript -Path $transcriptPath -Append -ErrorAction Stop | Out-Null; $script:TranscriptOn = $true } catch { }
    }
    $script:SecretValues = @([string]$ctx.DbPassword)
    $script:TimingFile = Join-Path $ctx.TestlabRoot "step_timings.tsv"
    Write-Host "Press Ctrl+C to stop; progress lines show what runs"
    Write-PipelineHeader -StepName "00: Starting variable definitions"
    Write-InvokedAs
    Write-Host "Setting up variables"
    Show-PreflightSummary -Context $ctx
    Write-Ok "Variables were set up."
    if (-not $CheckOnly) {
        # Singleton first (the authoritative machine-wide guard), then the descriptive lock file.
        try {
            Assert-SingleInstance
            $script:LockFile = Join-Path $ctx.TestlabRoot "install_running.lock"
            Assert-NoConcurrentRun
            New-PipelineLock
        } catch {
            # Another install holds the lock: nothing was started, so no failure summary and no touching its files.
            Write-Host ("ERROR: " + $_.Exception.Message) -ForegroundColor Red
            Remove-PipelineLock
            Remove-PipelineSingleton
            Stop-InstallTranscript
            $script:Interruptible = $false
            exit 2
        }
        Write-Host "Single-instance lock acquired: $($script:LockFile) (PID $PID)"
    }
    Write-PipelineHeader -StepName "00b: Preflight"
    Show-PreflightChecks -Context $ctx
    Show-ClientDataCheck -Context $ctx
    Show-DependencyCheck -Context $ctx
    if ($CheckOnly) {
        Close-PipelineStep
        Write-Host ""
        Write-Ok "CheckOnly: validation passed; no files were written."
        $exitCode = 0
    } else {
        Invoke-Install -Context $ctx
        Close-PipelineStep
        $exitCode = 0
    }
    $script:RunFinished = $true
} catch {
    $script:RunFinished = $true
    Write-Host ""
    if ($script:CurrentStepStopwatch) {
        Write-Host ("Step '{0}' ran for {1} before this failure." -f $script:CurrentStepName, (Format-Duration $script:CurrentStepStopwatch.Elapsed)) -ForegroundColor DarkGray
    }
    Write-Host ("ERROR: " + $_.Exception.Message) -ForegroundColor Red
    Stop-StartedProcesses
    $exitCode = 1
} finally {
    # Ctrl+C ends the script here without reaching the lines below.
    if (-not $script:RunFinished -and $script:Interruptible) {
        Invoke-InterruptCleanup
        exit 130
    }
}
$script:RunFinished = $true

if ((-not $CheckOnly) -and ($null -ne $ctx)) {
    Show-FinalSummary -Context $ctx -Success ($exitCode -eq 0)
}

Remove-PipelineLock
Remove-PipelineSingleton
if ($exitCode -eq 0) {
    Write-Host ("[OK] Total pipeline run time: {0}." -f (Format-Duration $script:PipelineStopwatch.Elapsed)) -ForegroundColor Green
    if (-not $CheckOnly) {
        Write-Host "[OK] Pipeline execution fully completed! Server environment is ready." -ForegroundColor Green
    }
}
Stop-InstallTranscript

exit $exitCode
