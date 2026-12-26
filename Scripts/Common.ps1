# Shared implementation; dot-source from the command scripts. Compatible with Windows PowerShell 5.1.
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

function Resolve-UEContext {
    param([string]$ProjectFile, [string]$EngineRoot)
    if (-not $ProjectFile) { $ProjectFile = Join-Path (Split-Path $PSScriptRoot -Parent) 'FuhPuh.uproject' }
    $project = (Resolve-Path -LiteralPath $ProjectFile).Path
    $descriptor = Get-Content -LiteralPath $project -Raw | ConvertFrom-Json
    $association = [string]$descriptor.EngineAssociation
    $candidates = @()
    if ($EngineRoot) { $candidates = @($EngineRoot) }
    elseif ($env:UE_ENGINE_ROOT) { $candidates = @($env:UE_ENGINE_ROOT) }
    else {
        $custom = Get-ItemProperty -LiteralPath 'HKCU:\Software\Epic Games\Unreal Engine\Builds' -ErrorAction SilentlyContinue
        if ($custom -and $custom.PSObject.Properties[$association]) { $candidates += [string]$custom.PSObject.Properties[$association].Value }
        foreach ($key in @("HKLM:\SOFTWARE\EpicGames\Unreal Engine\$association", "HKLM:\SOFTWARE\WOW6432Node\EpicGames\Unreal Engine\$association")) {
            $installed = Get-ItemProperty -LiteralPath $key -ErrorAction SilentlyContinue
            if ($installed -and $installed.PSObject.Properties['InstalledDirectory']) { $candidates += [string]$installed.InstalledDirectory }
        }
        $launcher = Join-Path $env:ProgramData 'Epic\UnrealEngineLauncher\LauncherInstalled.dat'
        if (Test-Path -LiteralPath $launcher) {
            $data = Get-Content -LiteralPath $launcher -Raw | ConvertFrom-Json
            foreach ($installation in $data.InstallationList) {
                if ($installation.AppName -eq "UE_$association") { $candidates += [string]$installation.InstallLocation }
            }
        }
        if ($association -match '^\d+\.\d+$') { $candidates += Join-Path $env:ProgramFiles "Epic Games\UE_$association" }
    }
    $resolvedEngine = $null
    foreach ($candidate in $candidates) {
        if ($candidate -and (Test-Path -LiteralPath (Join-Path $candidate 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'))) {
            $resolvedEngine = (Resolve-Path -LiteralPath $candidate).Path; break
        }
    }
    if (-not $resolvedEngine) { throw "Unreal Engine '$association' was not found. Pass -EngineRoot or set UE_ENGINE_ROOT to the installation root (the folder containing Engine)." }
    $root = Split-Path $project -Parent
    $logRoot = Join-Path $root 'Saved\Automation'
    New-Item -ItemType Directory -Path $logRoot -Force | Out-Null
    [pscustomobject]@{
        ProjectFile = $project; ProjectRoot = $root; ProjectName = [IO.Path]::GetFileNameWithoutExtension($project)
        EngineRoot = $resolvedEngine; EngineAssociation = $association; LogRoot = $logRoot
        Editor = Join-Path $resolvedEngine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
    }
}

function Assert-UEProjectIdle {
    param($Context)
    # Module builds and commandlets must never race an interactive editor/game.
    $candidates = @(Get-Process -ErrorAction SilentlyContinue | Where-Object {
        $_.ProcessName -like 'UnrealEditor*' -or $_.ProcessName -eq $Context.ProjectName -or $_.ProcessName -like "$($Context.ProjectName)-Win64-*"
    })
    if ($candidates.Count -eq 0) { return }
    $blocking = @()
    foreach ($process in $candidates) {
        $detail = Get-CimInstance Win32_Process -Filter "ProcessId = $($process.Id)" -ErrorAction SilentlyContinue
        # Unknown command lines are treated conservatively; no processes are closed automatically.
        if (-not $detail -or -not $detail.CommandLine -or $process.ProcessName -notlike 'UnrealEditor*' -or
            $detail.CommandLine.IndexOf($Context.ProjectFile, [StringComparison]::OrdinalIgnoreCase) -ge 0 -or
            $detail.CommandLine.IndexOf($Context.ProjectRoot, [StringComparison]::OrdinalIgnoreCase) -ge 0 -or
            $detail.CommandLine.IndexOf($Context.ProjectName + '.uproject', [StringComparison]::OrdinalIgnoreCase) -ge 0) {
            $blocking += "$($process.ProcessName) (PID $($process.Id))"
        }
    }
    if ($blocking.Count) { throw "Save your work and close the project editor/game first: $($blocking -join ', '). No process was closed." }
}

function New-UERun {
    param($Context, [string]$Name)
    $directory = Join-Path $Context.LogRoot ("{0}_{1}_{2}" -f (Get-Date -Format 'yyyyMMdd_HHmmss_fff'), $Name, $PID)
    New-Item -ItemType Directory -Path $directory -Force | Out-Null
    [pscustomobject]@{ Name = $Name; Directory = $directory; Log = (Join-Path $directory 'Unreal.log'); Console = (Join-Path $directory 'Console.log'); Status = (Join-Path $directory 'Status.json'); Started = (Get-Date).ToUniversalTime().ToString('o') }
}

function ConvertTo-WindowsArgument {
    param([AllowEmptyString()][string]$Value)
    if ($Value.Length -gt 0 -and $Value -notmatch '[\s"]') { return $Value }
    # CommandLineToArgvW escaping for native .exe arguments.
    return '"' + (($Value -replace '(\\*)"', '$1$1\"') -replace '(\\+)$', '$1$1') + '"'
}

function Invoke-UETool {
    param($Context, $Run, [string]$FilePath, [string[]]$Arguments, [int]$TimeoutSeconds = 1800)
    if (-not (Test-Path -LiteralPath $FilePath)) { throw "Tool not found: $FilePath" }
    $argumentLine = ($Arguments | ForEach-Object { ConvertTo-WindowsArgument $_ }) -join ' '
    $info = New-Object Diagnostics.ProcessStartInfo
    if ([IO.Path]::GetExtension($FilePath) -in @('.bat', '.cmd')) {
        # cmd metacharacters are rejected, never interpolated into an executable shell expression.
        foreach ($value in (@($FilePath) + $Arguments)) {
            if ($value -match '[&|<>%^!\r\n"]') { throw 'Batch-tool paths and arguments may not contain shell metacharacters or embedded quotes.' }
        }
        $info.FileName = $env:ComSpec
        $info.Arguments = '/d /s /c "' + (ConvertTo-WindowsArgument $FilePath) + ' ' + $argumentLine + '"'
    } else {
        $info.FileName = $FilePath
        if ([IO.Path]::GetFileName($FilePath) -like 'UnrealEditor*.exe') {
            # UE parses its raw command line again with FParse. Quote the VALUE
            # of switches, not the whole -key=value token (notably -script).
            $argumentLine = ($Arguments | ForEach-Object {
                if ($_ -match '^(-[A-Za-z0-9_]+)=(.*)$') {
                    $Matches[1] + '=' + (ConvertTo-WindowsArgument $Matches[2])
                } else { ConvertTo-WindowsArgument $_ }
            }) -join ' '
        }
        $info.Arguments = $argumentLine
    }
    $info.WorkingDirectory = $Context.ProjectRoot
    $info.UseShellExecute = $false
    $info.CreateNoWindow = $true
    $info.WindowStyle = [Diagnostics.ProcessWindowStyle]::Hidden
    $info.RedirectStandardOutput = $true
    $info.RedirectStandardError = $true
    $process = New-Object Diagnostics.Process
    $process.StartInfo = $info
    Write-Host "Running $($Run.Name). Logs: $($Run.Directory)"
    $null = $process.Start()
    $outTask = $process.StandardOutput.ReadToEndAsync()
    $errTask = $process.StandardError.ReadToEndAsync()
    $timedOut = -not $process.WaitForExit($TimeoutSeconds * 1000)
    if ($timedOut) {
        # Terminate only the tool tree started by this invocation.
        $killer = New-Object Diagnostics.ProcessStartInfo
        $killer.FileName = Join-Path $env:SystemRoot 'System32\taskkill.exe'
        $killer.Arguments = "/PID $($process.Id) /T /F"
        $killer.UseShellExecute = $false; $killer.CreateNoWindow = $true; $killer.WindowStyle = [Diagnostics.ProcessWindowStyle]::Hidden
        $killProcess = [Diagnostics.Process]::Start($killer); $killProcess.WaitForExit(); $killProcess.Dispose()
        $null = $process.WaitForExit(10000)
    }
    $output = $outTask.GetAwaiter().GetResult() + [Environment]::NewLine + $errTask.GetAwaiter().GetResult()
    [IO.File]::WriteAllText($Run.Console, $output, (New-Object Text.UTF8Encoding($false)))
    $exitCode = if ($timedOut) { 124 } else { $process.ExitCode }
    $process.Dispose()
    [pscustomobject]@{ ExitCode = $exitCode; TimedOut = $timedOut; FilePath = $FilePath; Arguments = $Arguments }
}

function Get-UELogFindings {
    param([string[]]$Path)
    $errors = @(); $warnings = @(); $read = @()
    foreach ($file in ($Path | Select-Object -Unique)) {
        if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { continue }
        $read += $file
        foreach ($line in [IO.File]::ReadLines($file)) {
            # Match severity records, compiler diagnostics and explicit failures, not prose such as "0 errors".
            if ($line -match '(?i)(\bLog\w+:\s*(?:Error|Fatal):|\b(?:error|fatal error)\s+(?:C\d+|LNK\d+|CS\d+|MSB\d+)\b|^\s*(?:ERROR|FATAL):|Assertion failed:|Unhandled Exception:|RETRO_TEST FAIL:|AutomationTool exiting with ExitCode=[1-9]\d*)') { $errors += $line }
            elseif ($line -match '(?i)(\bLog\w+:\s*Warning:|\bwarning\s+(?:C\d+|CS\d+|MSB\d+)\b|^\s*WARNING:)') { $warnings += $line }
        }
    }
    [pscustomobject]@{ Files = $read; Errors = @($errors | Select-Object -Unique); Warnings = @($warnings | Select-Object -Unique) }
}

function Complete-UERun {
    param($Context, $Run, [int]$ExitCode, [string]$Message, $Details = @{})
    $status = [ordered]@{ Task = $Run.Name; Status = $(if ($ExitCode -eq 0) { 'Passed' } else { 'Failed' }); ExitCode = $ExitCode; Message = $Message; ProjectFile = $Context.ProjectFile; EngineRoot = $Context.EngineRoot; StartedUtc = $Run.Started; FinishedUtc = (Get-Date).ToUniversalTime().ToString('o'); Details = $Details }
    $status | ConvertTo-Json -Depth 12 | Set-Content -LiteralPath $Run.Status -Encoding UTF8
    Write-Host "$($status.Status): $Message"
    Write-Host "Status: $($Run.Status)"
}

function Write-UEFailure {
    param($Context, $Run, [string]$Message)
    if ($Context -and $Run) { Complete-UERun $Context $Run 2 $Message }
    Write-Host "ERROR: $Message" -ForegroundColor Red
}
