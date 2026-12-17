#requires -Version 5.1
<#
.SYNOPSIS
MCM-1327 testlab installer for Windows (PowerShell 5.1 compatible).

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
existing target databases first and never drops silently.
#>
[CmdletBinding()]
param(
    [string]$ConfigPath = ".\testlab.config.json",
    [switch]$CheckOnly,
    [switch]$NoExtract,
    [switch]$NoBuild,
    [switch]$NoDb,
    [switch]$NoStart,
    [switch]$ForceDb
)

$ErrorActionPreference = 'Stop'
$script:StartedProcesses = New-Object System.Collections.ArrayList
$script:ScriptDir = $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($script:ScriptDir)) {
    try {
        $script:ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
    } catch {
        $script:ScriptDir = (Get-Location).ProviderPath
    }
}

function Write-Step {
    param([string]$Message)
    Write-Host ""
    Write-Host ("==> " + $Message) -ForegroundColor Cyan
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
        [switch]$AllowFailure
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
    [void]$proc.Start()

    $outTask = $proc.StandardOutput.ReadToEndAsync()
    $errTask = $proc.StandardError.ReadToEndAsync()

    if (-not [string]::IsNullOrWhiteSpace($StandardInputFile)) {
        $stream = [System.IO.File]::OpenRead($StandardInputFile)
        try {
            $stream.CopyTo($proc.StandardInput.BaseStream)
            $proc.StandardInput.BaseStream.Flush()
        } finally {
            $stream.Dispose()
            try { $proc.StandardInput.Close() } catch { }
        }
    }

    $proc.WaitForExit()
    $exitCode = [int]$proc.ExitCode
    $stdout = ""
    $stderr = ""
    try { $stdout = [string]$outTask.Result } catch { $stdout = "" }
    try { $stderr = [string]$errTask.Result } catch { $stderr = "" }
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
        [switch]$SuppressOutput
    )
    $res = Invoke-External -FilePath $FilePath -ArgumentItems $ArgumentItems -WorkingDirectory $WorkingDirectory -Environment $Environment -StandardInputFile $StandardInputFile -AllowFailure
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
    param([string]$RuntimeDir, [string]$MysqlPathHint, [string]$SourceDir)
    $dllNames = @("libeay32.dll", "libmySQL.dll")
    $results = @{}
    if (-not [string]::IsNullOrWhiteSpace($RuntimeDir)) {
        if (-not (Test-Path -LiteralPath $RuntimeDir -PathType Container)) {
            throw ("runtime_dll_dir does not exist or is not a directory: {0}" -f $RuntimeDir)
        }
        $missing = @()
        foreach ($name in $dllNames) {
            $candidate = Join-Path $RuntimeDir $name
            if (Test-Path -LiteralPath $candidate -PathType Leaf) {
                $results[$name] = (Resolve-Path -LiteralPath $candidate).ProviderPath
            } else {
                $missing += $name
            }
        }
        if ($missing.Count -gt 0) {
            throw ("Missing required runtime DLL(s) in runtime_dll_dir '{0}': {1}. The installer needs both libeay32.dll and libmySQL.dll (CMake does not package them)." -f $RuntimeDir, ($missing -join ", "))
        }
    } else {
        $searchDirs = New-Object System.Collections.ArrayList
        if (-not [string]::IsNullOrWhiteSpace($SourceDir)) {
            [void]$searchDirs.Add((Join-Path $SourceDir "dep\windows\lib\x64_release"))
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
        $missing = @()
        foreach ($name in $dllNames) {
            $found = $null
            foreach ($dirPath in $searchDirs) {
                if ([string]::IsNullOrWhiteSpace($dirPath)) { continue }
                $candidate = Join-Path $dirPath $name
                if (Test-Path -LiteralPath $candidate -PathType Leaf) {
                    $found = (Resolve-Path -LiteralPath $candidate).ProviderPath
                    break
                }
            }
            if ($null -eq $found) {
                $missing += $name
            } else {
                $results[$name] = $found
            }
        }
        if ($missing.Count -gt 0) {
            throw ("Required runtime DLLs not found: {0}. Searched <source>/dep/windows/lib/x64_release, the database mysql bin folder and PATH for libeay32.dll and libmySQL.dll. CMake does not package them; set runtime_dll_dir or configure database.mysql." -f ($missing -join ", "))
        }
    }
    return [pscustomobject]@{
        Libeay32 = $results["libeay32.dll"]
        Libmysql = $results["libmySQL.dll"]
    }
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
        [switch]$AllowFailure
    )
    $items = New-Object System.Collections.ArrayList
    [void]$items.Add("-h"); [void]$items.Add($Context.DbHost)
    [void]$items.Add("-P"); [void]$items.Add([string]$Context.DbPort)
    [void]$items.Add("-u"); [void]$items.Add($Context.DbUser)
    if (-not [string]::IsNullOrEmpty($Database)) {
        [void]$items.Add("--database=" + $Database)
    }
    if (-not [string]::IsNullOrEmpty($Sql)) {
        [void]$items.Add("-B"); [void]$items.Add("-N"); [void]$items.Add("-e"); [void]$items.Add($Sql)
    }
    $mysqlEnv = Get-MySqlEnvironment -Context $Context
    return Invoke-External -FilePath $Context.MysqlExe -ArgumentItems $items.ToArray() -Environment $mysqlEnv -StandardInputFile $InputFile -AllowFailure:$AllowFailure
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
    $worldDb = $Context.DbNames[0]
    $existingResult = Invoke-MySql -Context $Context -Database $worldDb -Sql "SELECT id FROM migrations;"
    $existing = @{}
    foreach ($line in @($existingResult.StdOut -split "`r?`n")) {
        $id = $line.Trim()
        if ($id -ne "") {
            $existing[$id] = $true
        }
    }
    foreach ($file in @(Get-ChildItem -LiteralPath $migrationsDir -Filter "*_world.sql" -File | Sort-Object Name)) {
        if ($file.Name -notmatch '^([0-9]{14})_world\.sql$') {
            continue
        }
        $ts = $Matches[1]
        if ($existing.ContainsKey($ts)) {
            continue
        }
        Write-Host ("Applying core migration {0}..." -f $file.Name)
        Invoke-MySql -Context $Context -Database $worldDb -InputFile $file.FullName | Out-Null
        $verify = Invoke-MySql -Context $Context -Database $worldDb -Sql ("SELECT COUNT(*) FROM migrations WHERE id='" + (ConvertTo-SqlString $ts) + "';")
        if ([int]($verify.StdOut.Trim()) -eq 0) {
            throw ("Core migration {0} did not record id {1} in the migrations table." -f $file.Name, $ts)
        }
        $existing[$ts] = $true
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

function Get-BuildTargets {
    param($Context)
    $targets = New-Object System.Collections.ArrayList
    [void]$targets.Add("mangosd")
    [void]$targets.Add("realmd")
    if ($Context.Selection -ceq "rows" -or $Context.Selection -ceq "both") {
        [void]$targets.Add("mod_mod_tortoise_db_scripts")
    }
    if ($Context.Selection -ceq "cpp" -or $Context.Selection -ceq "both") {
        foreach ($moduleName in @($Context.CppModules)) {
            $targetName = Get-ModuleTargetName -ModuleName $moduleName
            if (-not $targets.Contains($targetName)) {
                [void]$targets.Add($targetName)
            }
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
    Write-Host ""
    Write-Host "================ TESTLAB PREFLIGHT ================"
    Write-Host ("Config:           " + $Context.ConfigFullPath)
    Write-Host ("Testlab root:     " + $Context.TestlabRoot)
    Write-Host ("Selection:        " + $Context.Selection)
    if ($Context.Bots -ceq "off") {
        Write-Host "Bots:             off"
    } else {
        Write-Host ("Bots:             " + $Context.Bots + " (" + $Context.BotsLink + " -> " + $Context.BotsDir + ")")
    }
    Write-Host ("CMake generator:  " + $Context.CmakeGenerator + " -A " + $Context.CmakeArch)
    Write-Host "CMake flags:"
    foreach ($flag in @($Context.CmakeArgs)) {
        Write-Host ("  " + $flag)
    }
    Write-Host ("Source dir:       " + $Context.SourceDir)
    Write-Host ("DB repo dir:      " + $Context.DbRepoDir)
    Write-Host ("Build dir:        " + $Context.BuildDir)
    Write-Host ("Data dir:         " + $Context.DataDir)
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
    Write-Host ("Runtime DLLs:     " + $Context.RuntimeLibeay + " ; " + $Context.RuntimeLibmysql)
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

    $selection = [string](Get-JsonValue $config "selection" "")
    $allowedSelections = @("mcm", "rows", "cpp", "both")
    if (-not ($allowedSelections -ccontains $selection)) {
        throw ("Invalid selection '{0}'. Expected one of exactly: mcm, rows, cpp, both." -f $selection)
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

    $dataDirRaw = [string](Get-JsonValue $config "data_dir" "")
    if ([string]::IsNullOrWhiteSpace($dataDirRaw)) { throw "data_dir is required." }
    $dataDir = Resolve-ConfigPath -Path $dataDirRaw -Root $root

    $buildDirRaw = [string](Get-JsonValue $config "build_dir" "")
    if ([string]::IsNullOrWhiteSpace($buildDirRaw)) { throw "build_dir is required." }
    $buildDir = Resolve-ConfigPath -Path $buildDirRaw -Root $root

    $serverDirRaw = [string](Get-JsonValue $config "server_dir" "")
    if ([string]::IsNullOrWhiteSpace($serverDirRaw)) { throw "server_dir is required." }
    $serverDir = Resolve-ConfigPath -Path $serverDirRaw -Root $root

    $dbCfg = Get-JsonValue $config "database" $null
    $dbHost = [string](Get-JsonValue $dbCfg "host" "")
    if ([string]::IsNullOrWhiteSpace($dbHost)) { throw "database.host is required." }
    $dbUser = [string](Get-JsonValue $dbCfg "user" "")
    if ([string]::IsNullOrWhiteSpace($dbUser)) { throw "database.user is required." }
    $dbPassword = [string](Get-JsonValue $dbCfg "password" "")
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
    $start = ConvertTo-ConfigBool -Value (Get-JsonValue $config "start" $null) -Default $true -Name "start"
    $botsData = ConvertTo-ConfigBool -Value (Get-JsonValue $config "bots_data" $null) -Default $false -Name "bots_data"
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
        BuildDir              = $buildDir
        ServerDir             = $serverDir
        Selection             = $selection
        Bots                  = $bots
        BotsData              = $botsData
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
        RuntimeLibeay         = ""
        RuntimeLibmysql       = ""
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

    if ($extractEnabled) {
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
        $needPython = ($ctx.Selection -ceq "rows" -or $ctx.Selection -ceq "both") -or (-not [string]::IsNullOrEmpty($ctx.AccountUsername))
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

    # On a clean machine the DLLs may live inside the source tree that is cloned later:
    # defer the lookup (repeated in Invoke-RepoPrep) instead of aborting here.
    try {
        $runtime = Resolve-RuntimeDlls -RuntimeDir $ctx.RuntimeDllDir -MysqlPathHint $mysqlPathHint -SourceDir $ctx.SourceDir
        $ctx.RuntimeLibeay = $runtime.Libeay32
        $ctx.RuntimeLibmysql = $runtime.Libmysql
    } catch {
        $sourceNotCloned = (-not (Test-Path -LiteralPath $ctx.SourceDir -PathType Container)) -and (-not [string]::IsNullOrWhiteSpace($ctx.SourceRepoUrl)) -and [string]::IsNullOrWhiteSpace($ctx.RuntimeDllDir)
        if (-not $sourceNotCloned) { throw }
        Write-Host "Runtime DLLs not found yet; the lookup is repeated after the source is cloned."
    }

    $generatorInfo = Get-CmakeGeneratorInfo -CmakeExe $ctx.CmakeExe -ConfiguredGenerator $cmakeGeneratorCfg -ConfiguredArch $cmakeArchCfg
    $ctx.CmakeGenerator = $generatorInfo.Generator
    $ctx.CmakeArch = $generatorInfo.Arch

    $cmakeArgs = New-Object System.Collections.ArrayList
    [void]$cmakeArgs.Add("-DCMAKE_BUILD_TYPE=Release")
    switch -CaseSensitive ($ctx.Selection) {
        "mcm" {
            [void]$cmakeArgs.Add("-DMODULES=disabled")
        }
        "rows" {
            [void]$cmakeArgs.Add("-DMODULES=disabled")
            [void]$cmakeArgs.Add("-DMODULE_MOD_TORTOISE_DB_SCRIPTS=dynamic")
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
    if ($ctx.Bots -cne "off") {
        [void]$cmakeArgs.Add("-DMODULE_TORTOISEBOTS=" + $ctx.Bots)
    }
    if ($ctx.ExtractEnabled) {
        [void]$cmakeArgs.Add("-DBUILD_EXTRACTORS=ON")
    }
    $ctx.CmakeArgs = $cmakeArgs.ToArray()

    if ($ctx.Selection -ceq "cpp" -or $ctx.Selection -ceq "both") {
        if (Test-Path -LiteralPath $ctx.SourceDir -PathType Container) {
            $ctx.CppModules = @(Get-CppModules -SourceDir $ctx.SourceDir)
        } else {
            $ctx.CppModules = @()
        }
    } else {
        $ctx.CppModules = @()
    }

    return $ctx
}

function Sync-Repository {
    param($Context, [string]$Label, [string]$Directory, [string]$RepoUrl, [string]$Ref)
    if ([string]::IsNullOrWhiteSpace($RepoUrl)) {
        Write-Host ("Using existing {0}: {1}" -f $Label, $Directory)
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
        Write-Host ("Cloning {0} into {1}..." -f $Label, $Directory)
        Invoke-CommandChecked -FilePath $Context.GitExe -ArgumentItems @("clone", $RepoUrl, $Directory) -Label ("git clone for " + $Label) -SuppressOutput | Out-Null
        if (-not [string]::IsNullOrWhiteSpace($Ref)) {
            Write-Host ("Checking out ref '{0}' in {1}..." -f $Ref, $Directory)
            Invoke-CommandChecked -FilePath $Context.GitExe -ArgumentItems @("-C", $Directory, "checkout", $Ref) -Label ("git checkout '" + $Ref + "' for " + $Label) -SuppressOutput | Out-Null
        }
        return
    }
    if (-not (Test-Path -LiteralPath (Join-Path $Directory ".git"))) {
        throw ("{0} directory exists but is not a git repository: {1}" -f $Label, $Directory)
    }
    Write-Host ("Fetching {0}: {1}..." -f $Label, $Directory)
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
    Write-Step "Preparing source and database repositories"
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
    if ([string]::IsNullOrWhiteSpace($Context.RuntimeLibeay) -or [string]::IsNullOrWhiteSpace($Context.RuntimeLibmysql)) {
        $runtime = Resolve-RuntimeDlls -RuntimeDir $Context.RuntimeDllDir -MysqlPathHint $Context.MysqlExe -SourceDir $Context.SourceDir
        $Context.RuntimeLibeay = $runtime.Libeay32
        $Context.RuntimeLibmysql = $runtime.Libmysql
    }

    if ($Context.Selection -ceq "cpp" -or $Context.Selection -ceq "both") {
        $Context.CppModules = @(Get-CppModules -SourceDir $Context.SourceDir)
        if (@($Context.CppModules).Count -eq 0) {
            Write-Host "C++ module list (modules/COMPILES.txt) is empty; only core targets will be built."
        } else {
            Write-Host ("C++ modules selected: " + (@($Context.CppModules) -join ", "))
        }
    } else {
        $Context.CppModules = @()
    }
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
        Write-Host ("Bots is off; leaving existing non-link path in place: {0}" -f $linkPath)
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
    Write-Host ("Removed stale bots link (bots=off): {0}" -f $linkPath)
}

function Invoke-Build {
    param($Context)
    Remove-StaleBotsLink -Context $Context
    if ($Context.NoBuild) {
        Write-Step "Build skipped (-NoBuild)."
        return
    }
    Write-Step "Building testlab selection '$($Context.Selection)'"
    if ($Context.Bots -cne "off") {
        if (-not (Test-Path -LiteralPath $Context.BotsDir -PathType Container)) {
            throw ("bots_dir not found: {0}" -f $Context.BotsDir)
        }
        if (-not (Test-Path -LiteralPath (Join-Path $Context.BotsDir "src") -PathType Container)) {
            throw ("bots_dir does not contain src/: {0}" -f $Context.BotsDir)
        }
        Ensure-Junction -LinkPath $Context.BotsLink -TargetPath $Context.BotsDir
        Write-Host ("Linked bots checkout: {0} -> {1}" -f $Context.BotsLink, $Context.BotsDir)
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
    Write-Host ("CMake flags: " + (@($Context.CmakeArgs) -join " "))
    Invoke-CommandChecked -FilePath $Context.CmakeExe -ArgumentItems $configureArgs.ToArray() -Label "CMake configure" -SuppressOutput | Out-Null
    Write-Host "CMake configure completed."

    $targets = @(Get-BuildTargets -Context $Context)
    Write-Host ("Build targets (Release): " + ($targets -join " "))
    $buildArgs = New-Object System.Collections.ArrayList
    [void]$buildArgs.Add("--build"); [void]$buildArgs.Add($Context.BuildDir)
    [void]$buildArgs.Add("--config"); [void]$buildArgs.Add("Release")
    [void]$buildArgs.Add("--target")
    foreach ($targetName in $targets) {
        [void]$buildArgs.Add($targetName)
    }
    Invoke-CommandChecked -FilePath $Context.CmakeExe -ArgumentItems $buildArgs.ToArray() -Label "CMake build" -SuppressOutput | Out-Null
    Write-Host "CMake build completed."

    $releaseDir = Join-Path $Context.SourceDir "bin\Release"
    foreach ($exeName in @("mangosd.exe", "realmd.exe")) {
        $exePath = Join-Path $releaseDir $exeName
        if (-not (Test-Path -LiteralPath $exePath -PathType Leaf)) {
            throw ("Build did not produce required core executable: {0}" -f $exePath)
        }
    }
}

function Invoke-Extraction {
    param($Context)
    if (-not $Context.ExtractEnabled) {
        Write-Step "Client-data extraction disabled (extract.enabled=false)."
        return
    }
    if ($Context.NoExtract) {
        Write-Step "Client-data extraction skipped (-NoExtract)."
        if (Test-Path -LiteralPath $Context.DataDir -PathType Container) {
            Complete-DataLayout -Context $Context
        } else {
            Write-Host ("Data directory not found; skipping 5875 data layout links: {0}" -f $Context.DataDir)
        }
        return
    }
    Write-Step "Preparing client data in $($Context.DataDir)"
    $expected = [ordered]@{ dbc = 158; maps = 2805; vmaps = 6940; mmaps = 2029 }
    $allMatch = $true
    foreach ($key in @("dbc", "maps", "vmaps", "mmaps")) {
        $actualCount = Get-FileCount -Path (Join-Path $Context.DataDir $key)
        if ($actualCount -ne [int]$expected[$key]) {
            $allMatch = $false
        }
    }

    if ($allMatch) {
        Write-Host "Extraction output already has the expected counts (dbc=158 maps=2805 vmaps=6940 mmaps=2029); skipping extract_all.ps1."
    } else {
        $extractorScript = Join-Path $Context.SourceDir "tools\extract_all.ps1"
        if (-not (Test-Path -LiteralPath $extractorScript -PathType Leaf)) {
            throw ("Extraction script not found: {0}" -f $extractorScript)
        }
        $effectiveExtractorDir = Get-EffectiveExtractorDir -Context $Context
        if (-not (Test-Path -LiteralPath $effectiveExtractorDir -PathType Container)) {
            throw ("ExtractorDir not found or not a directory: {0}" -f $effectiveExtractorDir)
        }
        Write-Host ("Running extract_all.ps1 (threads={0}, flags='{1}', extractor dir={2})..." -f $Context.ExtractThreads, $Context.ExtractFlags, $effectiveExtractorDir)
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
        $extractResult = Invoke-CommandChecked -FilePath $Context.PowershellExe -ArgumentItems $extractArgs -Label "extract_all.ps1" -SuppressOutput
        if (-not [string]::IsNullOrWhiteSpace($extractResult.StdOut)) {
            Write-Host $extractResult.StdOut.TrimEnd()
        }
        if (-not [string]::IsNullOrWhiteSpace($extractResult.StdErr)) {
            Write-Host $extractResult.StdErr.TrimEnd()
        }
    }

    Complete-DataLayout -Context $Context
    $counts = @{}
    foreach ($name in @("dbc", "maps", "vmaps", "mmaps")) {
        $counts[$name] = Get-FileCount -Path (Join-Path $Context.DataDir $name)
    }
    Write-Host ("Data layout ready: 5875/{{dbc,maps,vmaps,mmaps}} -> top-level folders. Counts: dbc={0} maps={1} vmaps={2} mmaps={3}" -f $counts["dbc"], $counts["maps"], $counts["vmaps"], $counts["mmaps"])
}

function Invoke-DatabasePrep {
    param($Context)
    if ($Context.NoDb) {
        Write-Step "Database preparation skipped (-NoDb)."
        return
    }
    Write-Step "Preparing databases for prefix '$($Context.DbPrefix)'"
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
    Write-Host ("Existing target databases: " + $existingText)

    $backupDirUsed = ""
    if ($existing.Count -gt 0 -and $Context.BackupEnabled) {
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
            Write-Host ("Backed up {0} -> {1}" -f $dbName, $outFile)
        }
    } elseif ($existing.Count -gt 0) {
        Write-Host "backup.enabled is false; existing target databases were not backed up."
    }

    # Guard: any target database that holds at least one table is protected, not only
    # those with a migrations table (a hand-made or half-imported database has none).
    $migrationDbs = New-Object System.Collections.ArrayList
    foreach ($dbName in @($existing)) {
        if ((Get-TableCount -Context $Context -Database $dbName) -gt 0) {
            [void]$migrationDbs.Add($dbName)
        }
    }
    if ($migrationDbs.Count -gt 0 -and -not $Context.ForceDb) {
        $backupNote = "Backup is disabled."
        if ($backupDirUsed -ne "") {
            $backupNote = "Backups are in " + $backupDirUsed
        }
        throw ("Target database(s) already contain tables: {0}. Refusing to drop/rebuild without -ForceDb. {1}" -f (@($migrationDbs) -join ", "), $backupNote)
    }

    if ($Context.ForceDb) {
        Write-Host "ForceDb: dropping the four configured target databases before setup..."
        foreach ($dbName in @($Context.DbNames)) {
            Invoke-MySql -Context $Context -Sql ("DROP DATABASE IF EXISTS " + $dbName + ";") | Out-Null
        }
    }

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
    Write-Host "setup_databases.ps1 completed and migrations table verified."
    Invoke-CoreMigrationSync -Context $Context

    if ($Context.Selection -ceq "rows" -or $Context.Selection -ceq "both") {
        $moduleTables = Join-Path $Context.SourceDir "modules\mod-tortoise-db-scripts\sql\module_tables.sql"
        if (-not (Test-Path -LiteralPath $moduleTables -PathType Leaf)) {
            throw ("Rows SQL schema not found: {0}" -f $moduleTables)
        }
        Invoke-MySql -Context $Context -Database $Context.DbNames[0] -InputFile $moduleTables | Out-Null
        Write-Host "Imported rows module tables from $moduleTables."

        $applyPy = Join-Path $Context.SourceDir "modules\mod-tortoise-db-scripts\sql\import\apply.py"
        if (-not (Test-Path -LiteralPath $applyPy -PathType Leaf)) {
            throw ("Rows import helper not found: {0}" -f $applyPy)
        }
        $applyArgs = @(
            $applyPy,
            "--db", $Context.DbNames[0],
            "--host", $Context.DbHost,
            "--port", [string]$Context.DbPort,
            "--user", $Context.DbUser,
            "--mysql", $Context.MysqlExe
        )
        $applyEnv = @{ TW_DB_PASSWORD = [string]$Context.DbPassword }
        $applyResult = Invoke-CommandChecked -FilePath $Context.PythonExe -ArgumentItems $applyArgs -Environment $applyEnv -Label "rows import apply.py" -SuppressOutput
        $applyOutput = $applyResult.StdOut + "`n" + $applyResult.StdErr
        if ($applyOutput -notmatch 'PACKAGE PASS') {
            throw ("Rows import did not report PACKAGE PASS.`n" + $applyOutput.Trim())
        }
        foreach ($expectedCount in @("6704", "99588", "267")) {
            if (-not [regex]::IsMatch($applyOutput, '(?<![0-9])' + $expectedCount + '(?![0-9])')) {
                throw ("Rows import output is missing expected count {0}.`n{1}" -f $expectedCount, $applyOutput.Trim())
            }
        }
        $countChecks = @(
            @("conditions", "6704"),
            @("generic_scripts", "99588"),
            @("mcm_condition_map", "267")
        )
        foreach ($check in $countChecks) {
            $tableName = [string]$check[0]
            $expectedCount = [string]$check[1]
            $countResult = Invoke-MySql -Context $Context -Database $Context.DbNames[0] -Sql ("SELECT COUNT(*) FROM " + $tableName + ";")
            $actualCount = $countResult.StdOut.Trim()
            if ($actualCount -ne $expectedCount) {
                throw ("Rows import count mismatch for {0}: got '{1}' expected '{2}'." -f $tableName, $actualCount, $expectedCount)
            }
        }
        Write-Host "Rows package verified: PACKAGE PASS, conditions=6704 generic_scripts=99588 mcm_condition_map=267."
    } else {
        Write-Host ("Rows SQL import is not required for selection '{0}'." -f $Context.Selection)
    }

    # Optional install step "bots-data" (off by default; config "bots_data": true): the TortoiseBots data tables.
    if ($Context.BotsData) {
        $botsSqlDir = Join-Path $Context.DbRepoDir "sql\optional\bots"
        foreach ($botsFile in @("ai_playerbot_tables.sql", "tortoise_bots_hire_gear.sql", "bots_hire_npcs.sql")) {
            $botsPath = Join-Path $botsSqlDir $botsFile
            if (-not (Test-Path -LiteralPath $botsPath -PathType Leaf)) {
                throw ("bots-data: package file not found: {0}" -f $botsPath)
            }
            Invoke-MySql -Context $Context -Database $Context.DbNames[0] -InputFile $botsPath | Out-Null
            Write-Host ("bots-data: imported {0}." -f $botsFile)
        }
    } else {
        Write-Host "bots-data: skipped (optional, bots_data is off)."
    }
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
    if ($Context.Selection -ceq "rows" -or $Context.Selection -ceq "both") {
        [void]$moduleDirs.Add((Join-Path $Context.SourceDir "modules\mod-tortoise-db-scripts"))
    }
    if ($Context.Selection -ceq "cpp" -or $Context.Selection -ceq "both") {
        foreach ($moduleName in @($Context.CppModules)) {
            [void]$moduleDirs.Add((Join-Path $Context.SourceDir ("modules\" + $moduleName)))
        }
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
            Write-Host ("Copied module config: {0} -> etc/modules/{1}" -f $confFile.Name, $destName)
        }
    }
    Write-Host ("Module config files copied: {0}" -f $copied)
}

function Invoke-ServerLayout {
    param($Context)
    Write-Step "Staging server layout and generated configs"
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
    $sourceRelease = Join-Path $Context.SourceDir "bin\Release"
    $sourceModulesRelease = Join-Path $Context.SourceDir "bin\modules\Release"

    foreach ($exeName in @("mangosd.exe", "realmd.exe")) {
        $sourceExe = Join-Path $sourceRelease $exeName
        if (-not (Test-Path -LiteralPath $sourceExe -PathType Leaf)) {
            throw ("Core executable not found (build first, or omit -NoBuild): {0}" -f $sourceExe)
        }
        Copy-Item -LiteralPath $sourceExe -Destination $serverBin -Force
    }

    $moduleDlls = New-Object System.Collections.ArrayList
    if ($Context.Selection -ceq "rows" -or $Context.Selection -ceq "both") {
        $rowsDll = Join-Path $sourceModulesRelease "mod-tortoise-db-scripts.dll"
        if (-not (Test-Path -LiteralPath $rowsDll -PathType Leaf)) {
            throw ("Rows module DLL not found: {0}" -f $rowsDll)
        }
        [void]$moduleDlls.Add($rowsDll)
    }
    if ($Context.Selection -ceq "cpp" -or $Context.Selection -ceq "both") {
        foreach ($moduleName in @($Context.CppModules)) {
            $moduleDll = Join-Path $sourceModulesRelease ($moduleName + ".dll")
            if (-not (Test-Path -LiteralPath $moduleDll -PathType Leaf)) {
                throw ("Selected C++ module DLL not found: {0}" -f $moduleDll)
            }
            [void]$moduleDlls.Add($moduleDll)
        }
    }
    $botsDll = ""
    if ($Context.Bots -ceq "dynamic") {
        $botsDll = Find-BotsDll -SourceDir $Context.SourceDir
        [void]$moduleDlls.Add($botsDll)
    }
    foreach ($dllPath in @($moduleDlls)) {
        $destName = Split-Path -Leaf $dllPath
        if ($botsDll -ne "" -and $dllPath -eq $botsDll) {
            $destName = "TortoiseBots.dll"
        }
        Copy-Item -LiteralPath $dllPath -Destination (Join-Path $serverBinModules $destName) -Force
        Write-Host ("Copied module DLL: {0}" -f $destName)
    }

    foreach ($runtimeDll in @($Context.RuntimeLibeay, $Context.RuntimeLibmysql)) {
        if (-not (Test-Path -LiteralPath $runtimeDll -PathType Leaf)) {
            throw ("Runtime DLL not found: {0}" -f $runtimeDll)
        }
        Copy-Item -LiteralPath $runtimeDll -Destination $serverBin -Force
    }

    Copy-ModuleConfigs -Context $Context

    $mangosdTemplate = Join-Path $Context.BuildDir "src\mangosd\mangosd.conf.dist"
    if (-not (Test-Path -LiteralPath $mangosdTemplate -PathType Leaf)) {
        throw ("mangosd config template not found in build tree: {0} (run CMake configure without -NoBuild)." -f $mangosdTemplate)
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
        runtime_dlls     = [ordered]@{
            libeay32 = $Context.RuntimeLibeay
            libmySQL = $Context.RuntimeLibmysql
        }
        start            = $Context.Start
    }
    $json = $resolved | ConvertTo-Json -Depth 8
    Write-Utf8Text -Path $resolvedPath -Text ($json + "`r`n")
    Write-Host "Wrote resolved non-secret values: $resolvedPath"
    Write-Host "Wrote configs: $(Join-Path $serverEtc 'mangosd.conf'), $(Join-Path $serverEtc 'realmd.conf')"
}

function Invoke-LogonRows {
    param($Context)
    if ($Context.NoDb) {
        Write-Step "Logon rows skipped (-NoDb)."
        return
    }
    Write-Step "Writing realmlist and allowed_clients rows"
    $logonDb = $Context.DbNames[2]
    $realmEscaped = ConvertTo-SqlString $Context.RealmName
    $realmlistSql = "REPLACE INTO realmlist (id, name, address, localAddress, localSubnetMask, port, icon, realmflags, timezone, allowedSecurityLevel, population, gamebuild_min, gamebuild_max, flag, realmbuilds) VALUES (1, '" + $realmEscaped + "', '127.0.0.1', '127.0.0.1', '255.255.255.0', " + $Context.WorldPort + ", 1, 0, 1, 0, 0, 0, 0, 2, '5875 6005 6141  7272');"
    Invoke-MySql -Context $Context -Database $logonDb -Sql $realmlistSql | Out-Null

    $allowedDeleteSql = "DELETE FROM allowed_clients WHERE major_version=1 AND minor_version=18 AND bugfix_version=1 AND hotfix_version='' AND build=7272 AND os='Win' AND platform='x86';"
    $allowedInsertSql = "REPLACE INTO allowed_clients (major_version, minor_version, bugfix_version, hotfix_version, build, os, platform, integrity_hash) VALUES (1, 18, 1, '', 7272, 'Win', 'x86', '95EDB27C7823B363CBDDAB56A392E7CB73FCCA20');"
    Invoke-MySql -Context $Context -Database $logonDb -Sql $allowedDeleteSql | Out-Null
    Invoke-MySql -Context $Context -Database $logonDb -Sql $allowedInsertSql | Out-Null
    Write-Host ("Updated realmlist id 1 (name='{0}', world port {1}) and ensured allowed_clients 1.18.1/7272 Win x86 row." -f $Context.RealmName, $Context.WorldPort)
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
        Write-Step "First account skipped (-NoDb)."
        return
    }
    if ([string]::IsNullOrEmpty($Context.AccountUsername)) {
        Write-Step "First account skipped (first_account.username is empty)."
        $Context.AccountStatus = "skipped"
        return
    }
    Write-Step "Configuring first account"
    $logonDb = $Context.DbNames[2]
    $normalizedUsername = ConvertTo-CoreUpperAscii -Value $Context.AccountUsername
    $escapedUser = ConvertTo-SqlString $normalizedUsername
    $lookupSql = "SELECT id FROM account WHERE username='" + $escapedUser + "';"
    $lookup = Invoke-MySql -Context $Context -Database $logonDb -Sql $lookupSql
    $existingId = $lookup.StdOut.Trim()
    if ($existingId -match '^\d+$') {
        Write-Host ("Account '{0}' already exists (id {1}); leaving the account row and password unchanged." -f $normalizedUsername, $existingId)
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
        Write-Host ("Created account '{0}' (gmlevel {1}); generated password saved to {2} (printed once in the final summary)." -f $helperUserName, $Context.AccountGmlevel, $accountFile)
    } else {
        Write-Host ("Created account '{0}' (gmlevel {1})." -f $helperUserName, $Context.AccountGmlevel)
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
                Write-Host ("Stopping {0} (PID {1})..." -f $entry.Name, $proc.Id)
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
        Write-Step "Server start skipped (start=false)."
        return
    }
    if ($Context.NoStart) {
        Write-Step "Server start skipped (-NoStart)."
        return
    }
    Write-Step "Starting realmd and mangosd"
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
        if ($Context.Selection -ceq "rows" -or $Context.Selection -ceq "both") {
            if ($bootText -notmatch 'Loaded dynamic module mod-tortoise-db-scripts') {
                throw "Rows selection is active but the boot log does not contain 'Loaded dynamic module mod-tortoise-db-scripts'."
            }
            if ($bootText -notmatch 'MCM ABI .*api=[0-9]+\.[0-9]+') {
                throw "Rows selection is active but the boot log does not contain 'MCM ABI ... api=X.Y'."
            }
        }
        if ($Context.Bots -ceq "dynamic") {
            if ($bootText -notmatch 'Loaded dynamic module TortoiseBots(?=\s|$)') {
                throw "Bots selection is dynamic but the boot log does not contain 'Loaded dynamic module TortoiseBots'."
            }
        }
        if ($Context.Selection -ceq "cpp" -or $Context.Selection -ceq "both") {
            foreach ($moduleName in @($Context.CppModules)) {
                $modulePattern = 'Loaded dynamic module ' + [regex]::Escape([string]$moduleName) + '(?=\s|$)'
                if ($bootText -notmatch $modulePattern) {
                    throw ("C++ module '{0}' is selected but the boot log does not contain 'Loaded dynamic module {0}'." -f $moduleName)
                }
            }
        }

        $Context.ServerStarted = $true
        $Context.ServerPidInfo = ("realmd=" + $realmdProc.Id + " mangosd=" + $mangosdProc.Id)
        Write-Host ("Server started: realmd PID {0}, mangosd PID {1}" -f $realmdProc.Id, $mangosdProc.Id)
        Write-Host ("Logs: {0}, {1}; server log: {2}" -f $realmdLog, $mangosdLog, $serverLogPath)
    } catch {
        Stop-StartedProcesses
        throw
    }
}


function Invoke-Install {
    param($Context)
    Invoke-RepoPrep -Context $Context
    Invoke-Build -Context $Context
    Invoke-Extraction -Context $Context
    Invoke-DatabasePrep -Context $Context
    Invoke-ServerLayout -Context $Context
    Invoke-LogonRows -Context $Context
    Invoke-FirstAccount -Context $Context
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
    Write-Host ("Bots:             " + $Context.Bots)
    Write-Host ("CMake flags:      " + (@($Context.CmakeArgs) -join " "))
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
        Write-Host "Generated account password (shown once):"
        Write-Host ("  " + $Context.GeneratedAccountPassword)
        if (-not [string]::IsNullOrEmpty($Context.GeneratedAccountFile)) {
            Write-Host ("  Saved in: " + $Context.GeneratedAccountFile)
        }
    }
    if ($Context.ServerStarted) {
        Write-Host ("Server:           running (" + $Context.ServerPidInfo + ")")
    } else {
        Write-Host "Server:           not started by installer"
    }
    Write-Host "Next steps:"
    Write-Host ("  - Configs: " + (Join-Path $Context.ServerDir "etc") + " (mangosd.conf, realmd.conf, testlab.resolved.json)")
    Write-Host "  - Start manually from the server bin folder:"
    Write-Host "      realmd.exe -c ..\etc\realmd.conf"
    Write-Host "      mangosd.exe -c ..\etc\mangosd.conf"
    Write-Host ("  - Server logs folder: " + (Join-Path $Context.ServerDir "logs"))
    if (-not [string]::IsNullOrEmpty($Context.GeneratedAccountFile)) {
        Write-Host ("  - Generated account credentials file: " + $Context.GeneratedAccountFile)
    }
}

$ctx = $null
$exitCode = 1
try {
    $ctx = Invoke-Preflight
    Show-PreflightSummary -Context $ctx
    if ($CheckOnly) {
        Write-Host ""
        Write-Host "CheckOnly: validation passed; no files were written."
        $exitCode = 0
    } else {
        Invoke-Install -Context $ctx
        $exitCode = 0
    }
} catch {
    Write-Host ""
    Write-Host ("ERROR: " + $_.Exception.Message) -ForegroundColor Red
    Stop-StartedProcesses
    $exitCode = 1
}

if ((-not $CheckOnly) -and ($null -ne $ctx)) {
    Show-FinalSummary -Context $ctx -Success ($exitCode -eq 0)
}

exit $exitCode
