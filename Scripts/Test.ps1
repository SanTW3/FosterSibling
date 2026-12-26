<#
.SYNOPSIS
Runs the existing RetroSmokeTest gameplay checks, or a selected Unreal Automation filter.
.EXAMPLE
.\Scripts\Test.ps1
.EXAMPLE
.\Scripts\Test.ps1 -AutomationFilter 'System.Core.Misc.Guid'
.EXAMPLE
.\Scripts\Test.ps1 -PackagedExecutable 'Saved\Packages\PACKAGE\FuhPuh\Binaries\Win64\FuhPuh.exe'
.NOTES
Build the Editor target and close the project editor/game first. Default map: L_Prototype.
Success requires exit 0, positive test evidence and no matched log errors. A filter with no tests fails.
NullRHI does not verify rendering or GPU performance. Logs/status: Saved/Automation.
AutomationCulture defaults to en for reproducible engine formatting tests; no OS setting is changed.
PackagedExecutable is the inner Development game executable, not the bootstrap in the package root.
Pass -ProjectFile/-EngineRoot when the project or engine cannot be resolved automatically.
#>
[CmdletBinding()]
param([string]$ProjectFile, [string]$EngineRoot, [string]$Map = '/Game/RetroPrototype/Maps/L_Prototype', [string]$AutomationFilter, [string]$AutomationCulture = 'en', [string]$PackagedExecutable, [switch]$ForestTraversal, [int]$TimeoutSeconds = 300)
. "$PSScriptRoot\Common.ps1"
$context = $null; $run = $null
try {
    $context = Resolve-UEContext $ProjectFile $EngineRoot
    $run = New-UERun $context 'Test'
    Assert-UEProjectIdle $context
    if ($ForestTraversal -and $AutomationFilter) { throw 'ForestTraversal is a native gameplay test, not an Automation filter.' }
    if ($PackagedExecutable -and $AutomationFilter) { throw 'Packaged native smoke and editor AutomationFilter are separate modes.' }
    $arguments = @($context.ProjectFile, $Map, '-unattended', '-nop4', '-nosplash', '-nullrhi', "-abslog=$($run.Log)")
    $testTool = $context.Editor
    if ($PackagedExecutable) {
        $testTool = (Resolve-Path -LiteralPath $PackagedExecutable).Path
        if ([IO.Path]::GetExtension($testTool) -ne '.exe') { throw 'PackagedExecutable must be a Development game .exe.' }
        # Launch the actual staged game binary under FuhPuh/Binaries/Win64, not
        # the bootstrap exe (which can detach and exit before the test completes).
        $arguments = @($Map, '-unattended', '-nosplash', '-nullrhi', "-abslog=$($run.Log)")
    }
    $report = $null
    if ($AutomationFilter) {
        if ($AutomationFilter -match '[;\r\n"]') { throw 'AutomationFilter may not contain command separators or quotes.' }
        $report = Join-Path $run.Directory 'AutomationReport'
        # Engine StructuredLogFormat smoke assertions expect dot decimal formatting.
        # Make the automated run reproducible without changing editor/OS preferences.
        $arguments += @("-ExecCmds=Automation RunTests $AutomationFilter", '-TestExit=Automation Test Queue Empty', "-ReportExportPath=$report", '-LogCmds=LogAutomationTest Log', "-culture=$AutomationCulture")
    } else {
        # -game has no editor toolset classes. The native smoke uses no Python;
        # skip editor Python startup instead of swallowing its initialization errors.
        $arguments += @('-game', '-RetroSmokeTest', '-DisablePython')
        if ($ForestTraversal) { $arguments += '-ForestTraversalTest' }
    }
    $result = Invoke-UETool $context $run $testTool $arguments $TimeoutSeconds
    $findings = Get-UELogFindings @($run.Log, $run.Console)
    $code = $result.ExitCode
    $proof = $false; $testDetails = @{}
    if ($AutomationFilter) {
        $index = Join-Path $report 'index.json'
        if (Test-Path -LiteralPath $index) {
            $data = Get-Content -LiteralPath $index -Raw | ConvertFrom-Json
            $tests = @($data.tests)
            $failed = @($tests | Where-Object { $_.state -ne 'Success' })
            $proof = $tests.Count -gt 0 -and $failed.Count -eq 0
            $testDetails = @{ Filter = $AutomationFilter; Count = $tests.Count; NonSuccess = $failed.Count; Report = $index }
        } else { $testDetails = @{ Filter = $AutomationFilter; MissingReport = $index } }
    } else {
        if (Test-Path -LiteralPath $run.Log) { $proof = [bool](Select-String -LiteralPath $run.Log -SimpleMatch 'RETRO_TEST ALL PASSED' -Quiet) }
        $testDetails = @{ RequiredMarker = 'RETRO_TEST ALL PASSED'; MarkerFound = $proof }
    }
    if ($code -eq 0 -and (-not $proof -or $findings.Errors.Count)) { $code = 1 }
    Complete-UERun $context $run $code "Test evidence present: $proof; tool exit $($result.ExitCode), $($findings.Errors.Count) error records. NullRHI checks gameplay, not visual quality or GPU performance." @{ Tool = $result; Evidence = $testDetails; Errors = $findings.Errors; Warnings = $findings.Warnings }
    exit $code
} catch { Write-UEFailure $context $run $_.Exception.Message; exit 2 }

