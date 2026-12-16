<#
.SYNOPSIS
Runs the complete vmangos/Tortoise client-data extraction (stages A, B, C).

.DESCRIPTION
Extracts maps, DBC, Cameras, Buildings, vmaps and mmaps from a client root
containing Data\ into a fresh (or resumable with -SkipExisting) output folder.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$ClientDir,

    [Parameter(Mandatory = $true)]
    [string]$OutputDir,

    [string]$Flags = "-f 1 -h 1",

    [int]$Threads = 14,

    [string]$ExtractorDir = "",

    [string]$OffMeshFile = "",

    [switch]$SkipExisting
)

$ErrorActionPreference = 'Stop'

function Stop-WithError {
    param([string]$Message)
    Write-Host ("ERROR: {0}" -f $Message)
    exit 1
}

function Trim-DirectoryPath {
    param([string]$Path)
    $trimmed = $Path.TrimEnd('\', '/')
    if ($trimmed -match '^[A-Za-z]:$') {
        $trimmed = $trimmed + '\'
    }
    return $trimmed
}

function Get-FileCount {
    param([string]$Path)
    if (-not (Test-Path -LiteralPath $Path -PathType Container)) {
        return 0
    }
    $files = @(Get-ChildItem -LiteralPath $Path -Recurse -File -Force -ErrorAction SilentlyContinue)
    return $files.Count
}

function Reset-LogFile {
    param([string]$Path)
    if (Test-Path -LiteralPath $Path) {
        try {
            Remove-Item -LiteralPath $Path -Force -ErrorAction Stop
        } catch {
        }
    }
}

function Start-External {
    param(
        [string]$FilePath,
        [string]$Arguments,
        [string]$WorkingDirectory,
        [string]$LogPath,
        [string]$ErrPath
    )
    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = $FilePath
    $psi.Arguments = $Arguments
    $psi.WorkingDirectory = $WorkingDirectory
    $psi.UseShellExecute = $false
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    $psi.CreateNoWindow = $true
    $proc = New-Object System.Diagnostics.Process
    $proc.StartInfo = $psi
    [void]$proc.Start()
    $outTask = $proc.StandardOutput.ReadToEndAsync()
    $errTask = $proc.StandardError.ReadToEndAsync()
    return [pscustomobject]@{
        Process = $proc
        OutTask = $outTask
        ErrTask = $errTask
        LogPath = $LogPath
        ErrPath = $ErrPath
    }
}

function Complete-External {
    param($Handle)
    if ($null -eq $Handle) {
        return 1
    }
    try {
        $Handle.Process.WaitForExit()
    } catch {
    }
    $code = 1
    try {
        $code = [int]$Handle.Process.ExitCode
    } catch {
        $code = 1
    }
    $outText = ""
    $errText = ""
    try {
        $outText = [string]$Handle.OutTask.Result
    } catch {
    }
    try {
        $errText = [string]$Handle.ErrTask.Result
    } catch {
    }
    $enc = New-Object System.Text.UTF8Encoding($false)
    try {
        [System.IO.File]::WriteAllText($Handle.LogPath, $outText, $enc)
    } catch {
    }
    try {
        [System.IO.File]::WriteAllText($Handle.ErrPath, $errText, $enc)
    } catch {
    }
    try {
        $Handle.Process.Dispose()
    } catch {
    }
    return $code
}

function Ensure-Junction {
    param(
        [string]$LinkPath,
        [string]$TargetPath
    )

    if (Test-Path -LiteralPath $LinkPath) {
        $item = Get-Item -LiteralPath $LinkPath -Force
        $isReparsePoint = (($item.Attributes -band [System.IO.FileAttributes]::ReparsePoint) -ne 0)
        if ($isReparsePoint) {
            $currentTarget = $null
            try {
                $currentTarget = $item.Target
            } catch {
                $currentTarget = $null
            }
            if ($currentTarget -is [System.Array]) {
                $currentTarget = $currentTarget[0]
            }
            if ($currentTarget) {
                $currentFull = [string]$currentTarget
                try {
                    $currentFull = [System.IO.Path]::GetFullPath($currentFull)
                } catch {
                }
                if ($currentFull.TrimEnd('\') -ieq $TargetPath.TrimEnd('\')) {
                    return
                }
            }
            $null = & cmd.exe /c "rmdir `"$LinkPath`""
            if (Test-Path -LiteralPath $LinkPath) {
                [System.IO.Directory]::Delete($LinkPath, $false)
            }
        } else {
            throw "Cannot create junction '$LinkPath': path already exists and is not a reparse point."
        }
    }

    try {
        New-Item -ItemType Junction -Path $LinkPath -Target $TargetPath -ErrorAction Stop | Out-Null
    } catch {
        $cmdLine = 'mklink /J "' + $LinkPath + '" "' + $TargetPath + '"'
        $null = & cmd.exe /c $cmdLine
        if ($LASTEXITCODE -ne 0) {
            throw "Failed to create junction '$LinkPath' -> '$TargetPath': $($_.Exception.Message)"
        }
    }
}

# --- Validation -----------------------------------------------------------------

if ([string]::IsNullOrWhiteSpace($ClientDir)) {
    Stop-WithError "ClientDir is empty."
}
if (-not (Test-Path -LiteralPath $ClientDir -PathType Container)) {
    Stop-WithError ("ClientDir not found or not a directory: {0}" -f $ClientDir)
}
$ClientDir = (Resolve-Path -LiteralPath $ClientDir).ProviderPath
$ClientDir = Trim-DirectoryPath -Path $ClientDir

$dataDir = Join-Path $ClientDir 'Data'
if (-not (Test-Path -LiteralPath $dataDir -PathType Container)) {
    Stop-WithError ("Client Data directory not found: {0}" -f $dataDir)
}

if ([string]::IsNullOrWhiteSpace($ExtractorDir)) {
    Stop-WithError "ExtractorDir is required: pass -ExtractorDir <folder with the extractor executables>"
}
if (-not (Test-Path -LiteralPath $ExtractorDir -PathType Container)) {
    Stop-WithError ("ExtractorDir not found or not a directory: {0}" -f $ExtractorDir)
}
$ExtractorDir = (Resolve-Path -LiteralPath $ExtractorDir).ProviderPath

$mapExe = Join-Path $ExtractorDir 'MapExtractor.exe'
$vmapExe = Join-Path $ExtractorDir 'VMapExtractor.exe'
$assemblerExe = Join-Path $ExtractorDir 'VMapAssembler.exe'
$mmapExe = Join-Path $ExtractorDir 'MoveMapGenerator.exe'

$missingExes = @()
foreach ($exePath in @($mapExe, $vmapExe, $assemblerExe, $mmapExe)) {
    if (-not (Test-Path -LiteralPath $exePath -PathType Leaf)) {
        $missingExes += $exePath
    }
}
if ($missingExes.Count -gt 0) {
    Stop-WithError ("Missing required extractor executable(s): {0}" -f ($missingExes -join ', '))
}

if ($Threads -lt 1) {
    Stop-WithError ("Threads must be >= 1 (got {0})." -f $Threads)
}

if (-not [string]::IsNullOrWhiteSpace($OffMeshFile)) {
    if (-not (Test-Path -LiteralPath $OffMeshFile -PathType Leaf)) {
        Stop-WithError ("OffMeshFile not found or not a file: {0}" -f $OffMeshFile)
    }
    $OffMeshFile = (Resolve-Path -LiteralPath $OffMeshFile).ProviderPath
} else {
    $OffMeshFile = ""
}

if ([string]::IsNullOrWhiteSpace($OutputDir)) {
    Stop-WithError "OutputDir is empty."
}
try {
    $OutputDir = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputDir)
} catch {
    Stop-WithError ("Invalid OutputDir path '{0}': {1}" -f $OutputDir, $_.Exception.Message)
}
$OutputDir = Trim-DirectoryPath -Path $OutputDir

if (Test-Path -LiteralPath $OutputDir) {
    if (-not (Test-Path -LiteralPath $OutputDir -PathType Container)) {
        Stop-WithError ("OutputDir exists and is not a directory: {0}" -f $OutputDir)
    }
    $existingItems = @(Get-ChildItem -LiteralPath $OutputDir -Force -ErrorAction SilentlyContinue)
    if ($existingItems.Count -gt 0 -and -not $SkipExisting) {
        Stop-WithError ("OutputDir already exists and is not empty (use -SkipExisting to resume): {0}" -f $OutputDir)
    }
} else {
    New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
}

# --- Output folder layout -------------------------------------------------------

$mapsDir = Join-Path $OutputDir 'maps'
$dbcDir = Join-Path $OutputDir 'dbc'
$camerasDir = Join-Path $OutputDir 'Cameras'
$vmapsDir = Join-Path $OutputDir 'vmaps'
$mmapsDir = Join-Path $OutputDir 'mmaps'
$workDir = Join-Path $OutputDir 'work'
$mmapworkDir = Join-Path $OutputDir 'mmapwork'

foreach ($dirPath in @($mapsDir, $dbcDir, $camerasDir, $vmapsDir, $mmapsDir, $workDir, $mmapworkDir)) {
    if (Test-Path -LiteralPath $dirPath) {
        if (-not (Test-Path -LiteralPath $dirPath -PathType Container)) {
            Stop-WithError ("Path exists but is not a directory: {0}" -f $dirPath)
        }
    } else {
        New-Item -ItemType Directory -Path $dirPath -Force | Out-Null
    }
}

$skipExistingFlag = [bool]$SkipExisting
$hasMaps = (Get-FileCount -Path $mapsDir) -gt 0
$hasDbc = (Get-FileCount -Path $dbcDir) -gt 0
$hasVmaps = (Get-FileCount -Path $vmapsDir) -gt 0
$hasMmaps = (Get-FileCount -Path $mmapsDir) -gt 0

$skipStageA = $skipExistingFlag -and $hasMaps -and $hasDbc
$skipStageB = $skipExistingFlag -and $hasVmaps
$skipStageC = $skipExistingFlag -and $hasMmaps

$totalTimer = [System.Diagnostics.Stopwatch]::StartNew()
$overallOk = $true

Write-Host ("ClientDir:   {0}" -f $ClientDir)
Write-Host ("OutputDir:   {0}" -f $OutputDir)
Write-Host ("ExtractorDir:{0}" -f $ExtractorDir)
Write-Host ("Flags:       {0}" -f $Flags)
Write-Host ("Threads:     {0}" -f $Threads)

# --- Stage A: MapExtractor + VMapExtractor in parallel ---------------------------

$stageAResult = "failed"
$stageAOk = $false

if ($skipStageA) {
    Write-Host "[stage A] skipped (existing maps/dbc)"
    $stageAResult = "skipped"
    $stageAOk = $true
} else {
    Write-Host "[stage A] start"
    $stageATimer = [System.Diagnostics.Stopwatch]::StartNew()

    $mapLog = Join-Path $workDir 'mapextractor.log'
    $mapErr = Join-Path $workDir 'mapextractor.err'
    $vmapLog = Join-Path $workDir 'vmapextract.log'
    $vmapErr = Join-Path $workDir 'vmapextract.err'

    Reset-LogFile -Path $mapLog
    Reset-LogFile -Path $mapErr
    Reset-LogFile -Path $vmapLog
    Reset-LogFile -Path $vmapErr

    $mapProc = $null
    $vmapProc = $null

    try {
        $flagPart = $Flags.Trim()
        if ($flagPart.Length -gt 0) {
            $mapArgs = "--silent -e 7 $flagPart -i `"$ClientDir`" -o `"$OutputDir`""
        } else {
            $mapArgs = "--silent -e 7 -i `"$ClientDir`" -o `"$OutputDir`""
        }
        $vmapArgs = "-d `"$dataDir`" -l --silent"

        $mapProc = Start-External -FilePath $mapExe -Arguments $mapArgs -WorkingDirectory $OutputDir -LogPath $mapLog -ErrPath $mapErr
        $vmapProc = Start-External -FilePath $vmapExe -Arguments $vmapArgs -WorkingDirectory $workDir -LogPath $vmapLog -ErrPath $vmapErr

        $mapCode = Complete-External -Handle $mapProc
        $vmapCode = Complete-External -Handle $vmapProc

        if ($mapCode -ne 0 -or $vmapCode -ne 0) {
            Write-Host ("[stage A] process failure: MapExtractor exit {0}, VMapExtractor exit {1}" -f $mapCode, $vmapCode)
            $stageAOk = $false
        } else {
            $stageAOk = $true
        }
    } catch {
        Write-Host ("[stage A] error: {0}" -f $_.Exception.Message)
        if ($null -ne $mapProc) {
            try {
                if (-not $mapProc.Process.HasExited) { $mapProc.Process.Kill() }
            } catch {
            }
        }
        if ($null -ne $vmapProc) {
            try {
                if (-not $vmapProc.Process.HasExited) { $vmapProc.Process.Kill() }
            } catch {
            }
        }
        $stageAOk = $false
    } finally {
        $stageATimer.Stop()
    }

    if ($stageAOk) {
        Write-Host ("[stage A] done {0:N1}s" -f $stageATimer.Elapsed.TotalSeconds)
        $stageAResult = "done"
    } else {
        Write-Host ("[stage A] failed {0:N1}s" -f $stageATimer.Elapsed.TotalSeconds)
        $stageAResult = "failed"
        $overallOk = $false
    }
}

# --- Stage B: VMapAssembler -----------------------------------------------------

$stageBResult = "not run"
$stageBReady = $false

if (-not $stageAOk) {
    Write-Host "[stage B] not run (stage A failed)"
} elseif ($skipStageB) {
    Write-Host "[stage B] skipped (existing vmaps)"
    $stageBResult = "skipped"
    $stageBReady = $true
} else {
    Write-Host "[stage B] start"
    $stageBTimer = [System.Diagnostics.Stopwatch]::StartNew()

    $assemblerLog = Join-Path $workDir 'assemble.log'
    $assemblerErr = Join-Path $workDir 'assemble.err'
    Reset-LogFile -Path $assemblerLog
    Reset-LogFile -Path $assemblerErr

    $assemblerOk = $false
    try {
        $assemblerArgs = '--silent work\Buildings vmaps'
        $assemblerProc = Start-External -FilePath $assemblerExe -Arguments $assemblerArgs -WorkingDirectory $OutputDir -LogPath $assemblerLog -ErrPath $assemblerErr
        $assemblerCode = Complete-External -Handle $assemblerProc
        if ($assemblerCode -ne 0) {
            Write-Host ("[stage B] process failure: VMapAssembler exit {0}" -f $assemblerCode)
            $assemblerOk = $false
        } else {
            $assemblerOk = $true
        }
    } catch {
        Write-Host ("[stage B] error: {0}" -f $_.Exception.Message)
        $assemblerOk = $false
    } finally {
        $stageBTimer.Stop()
    }

    if ($assemblerOk) {
        Write-Host ("[stage B] done {0:N1}s" -f $stageBTimer.Elapsed.TotalSeconds)
        $stageBResult = "done"
        $stageBReady = $true
    } else {
        Write-Host ("[stage B] failed {0:N1}s" -f $stageBTimer.Elapsed.TotalSeconds)
        $stageBResult = "failed"
        $overallOk = $false
        $stageBReady = $false
    }
}

# --- Stage C: MoveMapGenerator --------------------------------------------------

$stageCResult = "not run"

if (-not $stageBReady) {
    Write-Host "[stage C] not run (stage B failed)"
} elseif ($skipStageC) {
    Write-Host "[stage C] skipped (existing mmaps)"
    $stageCResult = "skipped"
} else {
    Write-Host "[stage C] start"
    $stageCTimer = [System.Diagnostics.Stopwatch]::StartNew()

    $mmapOk = $false
    try {
        Ensure-Junction -LinkPath (Join-Path $mmapworkDir 'maps') -TargetPath $mapsDir
        Ensure-Junction -LinkPath (Join-Path $mmapworkDir 'vmaps') -TargetPath $vmapsDir
        Ensure-Junction -LinkPath (Join-Path $mmapworkDir 'mmaps') -TargetPath $mmapsDir

        $offmeshPath = Join-Path $mmapworkDir 'offmesh.txt'
        if ($OffMeshFile.Length -gt 0) {
            Copy-Item -LiteralPath $OffMeshFile -Destination $offmeshPath -Force -ErrorAction Stop
        } elseif (-not (Test-Path -LiteralPath $offmeshPath)) {
            $offmeshText = @'
// Format: mapID tileX,tileY (start_x start_y start_z) (end_x end_y end_z) size
//   size: width/radius of the connection path
// Endpoints must lie strictly inside a navmesh polygon (e.g. on a poly centroid) - points
// next to a poly get clamped onto its boundary edge at link time, and a connection whose
// endpoints resolve to the same poly is a dead self-loop A* never uses.
189 29,28 (1827.839478 1315.610962 17.235508) (1830.25244 1315.189697 19.016930) 2.5  // Scarlet Monastery Graveyard - path out of spawn position
0 31,59 (-14425.5 448.4 15.1) (-14426.576 450.133 15.529) 2.5                         // Booty Bay: dock stairs top -> boardwalk (mesh gap between stair poly and boardwalk poly)
'@
            Set-Content -LiteralPath $offmeshPath -Value $offmeshText -Encoding ASCII -ErrorAction Stop
        }

        $mmapLog = Join-Path $workDir 'mmapgen.log'
        $mmapErr = Join-Path $workDir 'mmapgen.err'
        Reset-LogFile -Path $mmapLog
        Reset-LogFile -Path $mmapErr

        $mmapArgs = "--threads $Threads --silent --offMeshInput offmesh.txt"
        $mmapProc = Start-External -FilePath $mmapExe -Arguments $mmapArgs -WorkingDirectory $mmapworkDir -LogPath $mmapLog -ErrPath $mmapErr
        $mmapCode = Complete-External -Handle $mmapProc
        if ($mmapCode -ne 0) {
            Write-Host ("[stage C] process failure: MoveMapGenerator exit {0}" -f $mmapCode)
            $mmapOk = $false
        } else {
            $mmapOk = $true
        }
    } catch {
        Write-Host ("[stage C] error: {0}" -f $_.Exception.Message)
        $mmapOk = $false
    } finally {
        $stageCTimer.Stop()
    }

    if ($mmapOk) {
        Write-Host ("[stage C] done {0:N1}s" -f $stageCTimer.Elapsed.TotalSeconds)
        $stageCResult = "done"
    } else {
        Write-Host ("[stage C] failed {0:N1}s" -f $stageCTimer.Elapsed.TotalSeconds)
        $stageCResult = "failed"
        $overallOk = $false
    }
}

# --- Summary --------------------------------------------------------------------

$totalTimer.Stop()

$dbcCount = Get-FileCount -Path $dbcDir
$mapsCount = Get-FileCount -Path $mapsDir
$vmapsCount = Get-FileCount -Path $vmapsDir
$mmapsCount = Get-FileCount -Path $mmapsDir

Write-Host ""
Write-Host "=== Extraction summary ==="
Write-Host ("OutputDir: {0}" -f $OutputDir)
Write-Host ("Stage A: {0}" -f $stageAResult)
Write-Host ("Stage B: {0}" -f $stageBResult)
Write-Host ("Stage C: {0}" -f $stageCResult)
Write-Host ("dbc:   {0} files" -f $dbcCount)
Write-Host ("maps:  {0} files" -f $mapsCount)
Write-Host ("vmaps: {0} files" -f $vmapsCount)
Write-Host ("mmaps: {0} files" -f $mmapsCount)
Write-Host ("Total elapsed: {0:N1}s" -f $totalTimer.Elapsed.TotalSeconds)

if ($overallOk) {
    Write-Host "Overall: PASS"
    exit 0
} else {
    Write-Host "Overall: FAIL"
    exit 1
}
