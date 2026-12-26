<#
.SYNOPSIS
Summarizes relevant Unreal/compiler errors and warnings without running the engine.
.DESCRIPTION
Defaults to logs from the latest completed Saved/Automation run and shows its Status.json separately.
Falls back to the latest Saved/Logs log when no completed automation run has logs.
.EXAMPLE
.\Scripts\Logs.ps1
.EXAMPLE
.\Scripts\Logs.ps1 -Path 'Saved\Automation\RUN\Unreal.log' -StatusFile 'Saved\Automation\RUN\Status.json'
.NOTES
Exit 0 means no matched log errors; 1 means error records; 2 means an analysis failure.
The recorded run status is separate and can fail even when the log has no error records.
#>
[CmdletBinding()]
param([string[]]$Path, [string]$ProjectFile, [string]$StatusFile)
. "$PSScriptRoot\Common.ps1"
try {
    if (-not $Path) {
        if (-not $ProjectFile) { $ProjectFile = Join-Path (Split-Path $PSScriptRoot -Parent) 'FuhPuh.uproject' }
        $root = Split-Path (Resolve-Path -LiteralPath $ProjectFile).Path -Parent
        $automationRoot = Join-Path $root 'Saved\Automation'
        $completed = @()
        if (Test-Path -LiteralPath $automationRoot -PathType Container) {
            foreach ($directory in (Get-ChildItem -LiteralPath $automationRoot -Directory)) {
                $candidateStatus = Join-Path $directory.FullName 'Status.json'
                if (-not (Test-Path -LiteralPath $candidateStatus -PathType Leaf)) { continue }
                $candidateLogs = @(@('Console.log', 'Unreal.log') | ForEach-Object { Join-Path $directory.FullName $_ } | Where-Object { Test-Path -LiteralPath $_ -PathType Leaf })
                if ($candidateLogs.Count -eq 0) { continue }
                try {
                    $candidate = Get-Content -LiteralPath $candidateStatus -Raw | ConvertFrom-Json
                    if (-not $candidate.PSObject.Properties['Status'] -or -not $candidate.PSObject.Properties['FinishedUtc'] -or -not $candidate.PSObject.Properties['ExitCode']) { continue }
                    if ($candidate.Status -notin @('Passed', 'Failed') -or -not $candidate.FinishedUtc) { continue }
                    $finished = [DateTimeOffset]::Parse([string]$candidate.FinishedUtc, [Globalization.CultureInfo]::InvariantCulture)
                    $completed += [pscustomobject]@{ FinishedUtc = $finished; StatusFile = $candidateStatus; Logs = $candidateLogs }
                } catch {
                    Write-Warning "Skipping unreadable or incomplete automation status: $candidateStatus"
                }
            }
        }
        $latestRun = $completed | Sort-Object FinishedUtc -Descending | Select-Object -First 1
        if ($latestRun) {
            $Path = @($latestRun.Logs)
            if (-not $StatusFile) { $StatusFile = $latestRun.StatusFile }
        } else {
            $logsRoot = Join-Path $root 'Saved\Logs'
            $latest = $null
            if (Test-Path -LiteralPath $logsRoot -PathType Container) {
                $latest = Get-ChildItem -LiteralPath $logsRoot -Filter '*.log' -File | Sort-Object LastWriteTime -Descending | Select-Object -First 1
            }
            if (-not $latest) { throw 'No completed automation logs or ordinary project logs found. Pass -Path explicitly.' }
            $Path = @($latest.FullName)
        }
    }
    foreach ($file in $Path) { if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { throw "Log does not exist: $file" } }
    $findings = Get-UELogFindings $Path
    Write-Host "Analyzed logs: $($findings.Files -join ', ')"
    Write-Host "Log analysis only: $($findings.Errors.Count) distinct error records, $($findings.Warnings.Count) distinct warning records."
    Write-Host 'This is not a test result or proof that a command completed.'
    $findings.Errors | ForEach-Object { Write-Output $_ }
    $findings.Warnings | ForEach-Object { Write-Output $_ }
    if ($StatusFile) {
        $status = Get-Content -LiteralPath $StatusFile -Raw | ConvertFrom-Json
        Write-Host "Recorded status file: $StatusFile"
        Write-Host "Separate recorded run status: $($status.Status); exit $($status.ExitCode); $($status.Message)"
    }
    if ($findings.Errors.Count) { exit 1 }; exit 0
} catch { Write-Host "ERROR: $($_.Exception.Message)" -ForegroundColor Red; exit 2 }
