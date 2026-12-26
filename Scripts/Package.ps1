<#
.SYNOPSIS
Builds, cooks, stages and archives a Win64 package using Unreal AutomationTool.
.EXAMPLE
.\Scripts\Package.ps1
.EXAMPLE
.\Scripts\Package.ps1 -Configuration Shipping -ArchiveDirectory 'D:\GameBuilds\FuhPuh-Release'
.NOTES
Close the project editor/game first. Defaults: Development, L_Prototype, Saved/Packages/<timestamp>.
The archive destination must be empty. Success requires UAT success, an executable and no matched log errors.
This command does not launch or playtest the package. Logs/status: Saved/Automation.
Pass -ProjectFile/-EngineRoot when automatic resolution is insufficient.
#>
[CmdletBinding()]
param([string]$ProjectFile, [string]$EngineRoot, [ValidateSet('Development','Shipping')][string]$Configuration = 'Development', [string]$Map = '/Game/RetroPrototype/Maps/L_Prototype', [string]$ArchiveDirectory, [int]$TimeoutSeconds = 7200)
. "$PSScriptRoot\Common.ps1"
$context = $null; $run = $null
try {
    $context = Resolve-UEContext $ProjectFile $EngineRoot
    $run = New-UERun $context 'Package'
    Assert-UEProjectIdle $context
    if (-not $ArchiveDirectory) { $ArchiveDirectory = Join-Path $context.ProjectRoot ("Saved\Packages\Win64_{0}_{1}" -f $Configuration, (Get-Date -Format 'yyyyMMdd_HHmmss')) }
    $ArchiveDirectory = [IO.Path]::GetFullPath($ArchiveDirectory)
    # Require an empty destination so a stale executable cannot masquerade as a successful package.
    if ((Test-Path -LiteralPath $ArchiveDirectory) -and @(Get-ChildItem -LiteralPath $ArchiveDirectory -Force).Count) { throw "Archive directory must be empty: $ArchiveDirectory" }
    $tool = Join-Path $context.EngineRoot 'Engine\Build\BatchFiles\RunUAT.bat'
    $arguments = @('BuildCookRun', "-project=$($context.ProjectFile)", '-noP4', '-unattended', '-platform=Win64', "-clientconfig=$Configuration", '-build', '-cook', "-map=$Map", '-stage', '-pak', '-archive', "-archivedirectory=$ArchiveDirectory", '-utf8output')
    $result = Invoke-UETool $context $run $tool $arguments $TimeoutSeconds
    $findings = Get-UELogFindings @($run.Console)
    $executables = @()
    if (Test-Path -LiteralPath $ArchiveDirectory) { $executables = @(Get-ChildItem -LiteralPath $ArchiveDirectory -Recurse -File -Filter '*.exe' | Where-Object { $_.Name -eq "$($context.ProjectName).exe" -or $_.Name -like "$($context.ProjectName)-Win64-*.exe" } | Select-Object -ExpandProperty FullName) }
    $proof = $executables.Count -gt 0 -and [bool](Select-String -LiteralPath $run.Console -SimpleMatch 'BUILD SUCCESSFUL' -Quiet)
    $code = $result.ExitCode
    if ($code -eq 0 -and (-not $proof -or $findings.Errors.Count)) { $code = 1 }
    Complete-UERun $context $run $code "Win64 $Configuration package; archive evidence: $proof; tool exit $($result.ExitCode). Packaged gameplay has not been launched by this command." @{ Tool = $result; ArchiveDirectory = $ArchiveDirectory; Executables = $executables; Errors = $findings.Errors; Warnings = $findings.Warnings }
    exit $code
} catch { Write-UEFailure $context $run $_.Exception.Message; exit 2 }
