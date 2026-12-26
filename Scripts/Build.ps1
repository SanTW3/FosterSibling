<#
.SYNOPSIS
Builds the Win64 Editor or Game target with UnrealBuildTool.
.EXAMPLE
.\Scripts\Build.ps1
.EXAMPLE
.\Scripts\Build.ps1 -Target Game -Configuration Development -EngineRoot 'C:\Program Files\Epic Games\UE_5.8'
.NOTES
Close the project editor/game first. Defaults to ../FuhPuh.uproject and Development Editor.
Engine lookup: -EngineRoot, UE_ENGINE_ROOT, registered association, Epic installation.
Logs/status are written to Saved/Automation. Nonzero exit indicates failure.
#>
[CmdletBinding()]
param([string]$ProjectFile, [string]$EngineRoot, [ValidateSet('Editor','Game')][string]$Target = 'Editor', [ValidateSet('Development','DebugGame','Shipping')][string]$Configuration = 'Development', [int]$TimeoutSeconds = 1800)
. "$PSScriptRoot\Common.ps1"
$context = $null; $run = $null
try {
    $context = Resolve-UEContext $ProjectFile $EngineRoot
    $run = New-UERun $context 'Build'
    Assert-UEProjectIdle $context
    if ($Target -eq 'Editor' -and $Configuration -eq 'Shipping') { throw 'Editor targets do not support Shipping.' }
    $targetName = $context.ProjectName + $(if ($Target -eq 'Editor') { 'Editor' } else { '' })
    $tool = Join-Path $context.EngineRoot 'Engine\Build\BatchFiles\Build.bat'
    $result = Invoke-UETool $context $run $tool @($targetName, 'Win64', $Configuration, "-Project=$($context.ProjectFile)", '-WaitMutex', '-NoHotReloadFromIDE') $TimeoutSeconds
    $findings = Get-UELogFindings @($run.Console)
    $code = $result.ExitCode
    if ($code -eq 0 -and $findings.Errors.Count) { $code = 1 }
    Complete-UERun $context $run $code "$targetName Win64 $Configuration; tool exit $($result.ExitCode), $($findings.Errors.Count) error records." @{ Tool = $result; Errors = $findings.Errors; Warnings = $findings.Warnings }
    exit $code
} catch { Write-UEFailure $context $run $_.Exception.Message; exit 2 }
