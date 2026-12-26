<#
.SYNOPSIS
Checks required assets, main-map hard references and available Editor data validators without saving assets.
.EXAMPLE
.\Scripts\ValidateAssets.ps1 -RequireDataValidation
.EXAMPLE
.\Scripts\ValidateAssets.ps1 -AssetRoot '/Game'
.NOTES
Close the project editor/game first. Default scope: /Game/RetroPrototype; default map: L_Prototype.
-RequireDataValidation fails if EditorValidatorSubsystem is unavailable; otherwise that limitation is reported.
Logs, coverage and detailed JSON results: Saved/Automation. Nonzero exit indicates failure.
Pass -ProjectFile/-EngineRoot when automatic resolution is insufficient.
#>
[CmdletBinding()]
param([string]$ProjectFile, [string]$EngineRoot, [string]$AssetRoot = '/Game/RetroPrototype', [string]$Map = '/Game/RetroPrototype/Maps/L_Prototype', [switch]$RequireDataValidation, [int]$TimeoutSeconds = 1800)
. "$PSScriptRoot\Common.ps1"
$context = $null; $run = $null; $previousRequest = $env:FUHPUH_VALIDATION_REQUEST
try {
    $context = Resolve-UEContext $ProjectFile $EngineRoot
    $run = New-UERun $context 'ValidateAssets'
    Assert-UEProjectIdle $context
    if ($AssetRoot -notmatch '^/Game(?:/|$)') { throw 'AssetRoot must be /Game or a child directory.' }
    $report = Join-Path $run.Directory 'AssetReport.json'
    $request = Join-Path $run.Directory 'Request.json'
    @{ mode = 'assets'; asset_root = $AssetRoot.TrimEnd('/'); map = $Map; project_root = $context.ProjectRoot; report = $report; require_data_validation = [bool]$RequireDataValidation } | ConvertTo-Json | Set-Content -LiteralPath $request -Encoding UTF8
    $env:FUHPUH_VALIDATION_REQUEST = $request
    $pythonScript = (Join-Path $PSScriptRoot 'ValidateProject.py').Replace('\','/')
    $arguments = @($context.ProjectFile, '-run=pythonscript', "-script=$pythonScript", '-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities,DataValidation', '-unattended', '-nop4', '-nullrhi', '-nosplash', "-abslog=$($run.Log)")
    $result = Invoke-UETool $context $run $context.Editor $arguments $TimeoutSeconds
    $findings = Get-UELogFindings @($run.Log, $run.Console)
    $data = $null
    if (Test-Path -LiteralPath $report) { $data = Get-Content -LiteralPath $report -Raw | ConvertFrom-Json }
    $code = $result.ExitCode
    if ($code -eq 0 -and (-not $data -or -not $data.passed -or $findings.Errors.Count)) { $code = 1 }
    $coverage = if ($data) { $data.coverage } else { 'No validation report was produced.' }
    Complete-UERun $context $run $code "Asset validation: $coverage Tool exit $($result.ExitCode), $($findings.Errors.Count) error records. No assets are saved." @{ Tool = $result; Report = $report; Validation = $data; Errors = $findings.Errors; Warnings = $findings.Warnings }
    exit $code
} catch { Write-UEFailure $context $run $_.Exception.Message; exit 2 }
finally { $env:FUHPUH_VALIDATION_REQUEST = $previousRequest }
