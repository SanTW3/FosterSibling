<#
.SYNOPSIS
Inventories project Blueprints and compiles the exact allowlist without saving assets.
.EXAMPLE
.\Scripts\ValidateBlueprints.ps1
.EXAMPLE
.\Scripts\ValidateBlueprints.ps1 -AssetRoot '/Game/RetroPrototype'
.NOTES
Close the project editor/game first. Default scope: /Game, excluding engine/plugin content.
Requires a clean commandlet result and a compile record for every selected Blueprint.
Logs, inventory and status: Saved/Automation. Nonzero exit indicates failure.
Pass -ProjectFile/-EngineRoot when automatic resolution is insufficient.
#>
[CmdletBinding()]
param([string]$ProjectFile, [string]$EngineRoot, [string]$AssetRoot = '/Game', [int]$TimeoutSeconds = 1800)
. "$PSScriptRoot\Common.ps1"
$context = $null; $run = $null; $previousRequest = $env:FUHPUH_VALIDATION_REQUEST
try {
    $context = Resolve-UEContext $ProjectFile $EngineRoot
    $run = New-UERun $context 'ValidateBlueprints'
    Assert-UEProjectIdle $context
    if ($AssetRoot -notmatch '^/Game(?:/|$)') { throw 'AssetRoot must be /Game or a child directory.' }
    $report = Join-Path $run.Directory 'BlueprintInventory.json'
    $allowList = Join-Path $run.Directory 'BlueprintAllowList.txt'
    $request = Join-Path $run.Directory 'Request.json'
    @{ mode = 'blueprints'; asset_root = $AssetRoot.TrimEnd('/'); project_root = $context.ProjectRoot; report = $report; allow_list = $allowList } | ConvertTo-Json | Set-Content -LiteralPath $request -Encoding UTF8
    $env:FUHPUH_VALIDATION_REQUEST = $request
    $inventory = New-UERun $context 'BlueprintInventory'
    $pythonScript = (Join-Path $PSScriptRoot 'ValidateProject.py').Replace('\','/')
    $arguments = @($context.ProjectFile, '-run=pythonscript', "-script=$pythonScript", '-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities', '-unattended', '-nop4', '-nullrhi', '-nosplash', "-abslog=$($inventory.Log)")
    $discovery = Invoke-UETool $context $inventory $context.Editor $arguments $TimeoutSeconds
    $inventoryFindings = Get-UELogFindings @($inventory.Log, $inventory.Console)
    if ($discovery.ExitCode -ne 0 -or $inventoryFindings.Errors.Count -or -not (Test-Path -LiteralPath $report)) { throw "Blueprint inventory failed. Inspect $($inventory.Directory)." }
    $data = Get-Content -LiteralPath $report -Raw | ConvertFrom-Json
    if (-not $data.passed) { throw "Blueprint inventory failed; see $report." }
    if ($data.count -eq 0) {
        Complete-UERun $context $run 0 "No Blueprint assets under $AssetRoot; inventory checked, compilation not applicable." @{ Inventory = $report; Compiled = 0 }
        exit 0
    }
    # UE 5.8 ParseAllowList prepends ProjectDir(), so this must be a project-relative file.
    $relativeList = $allowList.Substring($context.ProjectRoot.TrimEnd('\').Length + 1).Replace('\','/')
    $arguments = @($context.ProjectFile, '-run=CompileAllBlueprints', "-AllowListFile=$relativeList", '-SimpleAssetList', '-unattended', '-nop4', '-nullrhi', '-nosplash', "-abslog=$($run.Log)")
    $result = Invoke-UETool $context $run $context.Editor $arguments $TimeoutSeconds
    $findings = Get-UELogFindings @($run.Log, $run.Console)
    $proof = $false; $missing = @()
    if (Test-Path -LiteralPath $run.Log) {
        $text = Get-Content -LiteralPath $run.Log -Raw
        $proof = $text -match 'Compiling Completed with 0 errors and \d+ warnings and 0 blueprints that failed to load\.'
        foreach ($asset in $data.assets) {
            if (-not $text.Contains("Loading and Compiling: '$asset'")) { $missing += $asset }
        }
        $proof = $proof -and $missing.Count -eq 0
    }
    $code = $result.ExitCode
    if ($code -eq 0 -and (-not $proof -or $findings.Errors.Count)) { $code = 1 }
    Complete-UERun $context $run $code "$($data.count) Blueprint assets selected under $AssetRoot; all compile records and clean completion marker: $proof; tool exit $($result.ExitCode). No assets are saved." @{ Tool = $result; Inventory = $report; MissingCompileRecords = $missing; Errors = $findings.Errors; Warnings = $findings.Warnings }
    exit $code
} catch { Write-UEFailure $context $run $_.Exception.Message; exit 2 }
finally { $env:FUHPUH_VALIDATION_REQUEST = $previousRequest }
