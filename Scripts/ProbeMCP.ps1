<#
.SYNOPSIS
Read-only integration check for Epic Unreal MCP (running editor required).
.EXAMPLE
.\Scripts\ProbeMCP.ps1
#>
[CmdletBinding()]
param(
    [string]$Url = 'http://127.0.0.1:8000/mcp',
    [string]$ExpectedMap = '/Game/RetroPrototype/Maps/L_Prototype',
    [string]$OutputPath = (Join-Path $PSScriptRoot '../Saved/Automation/MCP/probe.json')
)
$ErrorActionPreference = 'Stop'
try {
    $uri = [Uri]$Url
    if (-not $uri.IsLoopback -or $uri.Scheme -ne 'http') { throw 'Only a local loopback HTTP MCP endpoint is allowed.' }
    $headersMcp = @{Accept='application/json, text/event-stream'}
    $requestId = 1
    function Invoke-McpRequest([string]$Method, [hashtable]$Parameters) {
        $body = @{jsonrpc='2.0'; id=$script:requestId; method=$Method}
        $script:requestId++
        if ($null -ne $Parameters) { $body.params = $Parameters }
        $response = Invoke-WebRequest -UseBasicParsing -Uri $Url -Method Post -Headers $headersMcp -ContentType 'application/json' -Body ($body | ConvertTo-Json -Depth 30 -Compress) -TimeoutSec 45
        $session = $response.Headers['Mcp-Session-Id']
        if ($session) { $headersMcp['Mcp-Session-Id'] = [string](@($session)[0]) }
        $json = $response.Content | ConvertFrom-Json
        if ($json.error) { throw ($json.error | ConvertTo-Json -Compress) }
        if ($json.result.isError) { throw ($json.result.content | ConvertTo-Json -Compress) }
        return $json.result
    }
    function Invoke-ReadTool([string]$Toolset, [string]$Tool, [hashtable]$Arguments = @{}) {
        Invoke-McpRequest 'tools/call' @{name='call_tool';arguments=@{toolset_name=$Toolset;tool_name=$Tool;arguments=$Arguments}}
    }
    function Get-ToolValue($Result) {
        if ($Result.structuredContent) { return $Result.structuredContent.returnValue }
        foreach ($block in $Result.content) {
            if ($block.type -eq 'text') {
                $parsed = $block.text | ConvertFrom-Json
                if ($null -ne $parsed.returnValue) { return $parsed.returnValue }
                return $parsed
            }
        }
        throw 'Missing result content'
    }
    $initialize = Invoke-McpRequest 'initialize' @{protocolVersion='2025-06-18';capabilities=@{};clientInfo=@{name='fuhpuh-readonly-probe';version='1.0'}}
    $headersMcp['MCP-Protocol-Version'] = $initialize.protocolVersion
    Invoke-WebRequest -UseBasicParsing -Uri $Url -Method Post -Headers $headersMcp -ContentType 'application/json' -Body '{"jsonrpc":"2.0","method":"notifications/initialized"}' -TimeoutSec 20 | Out-Null
    $tools = Invoke-McpRequest 'tools/list' @{}
    foreach ($name in @('list_toolsets','describe_toolset','call_tool')) {
        if ($name -notin $tools.tools.name) { throw "Expected Epic meta-tool missing: $name" }
    }
    $catalog = Invoke-McpRequest 'tools/call' @{name='list_toolsets';arguments=@{}}
    $scene = 'editor_toolset.toolsets.scene.SceneTools'
    $actor = 'editor_toolset.toolsets.actor.ActorTools'
    $schemas = @{}
    foreach ($name in @($scene,$actor,'EditorToolset.LogsToolset')) {
        $schemas[$name] = Invoke-McpRequest 'tools/call' @{name='describe_toolset';arguments=@{toolset_name=$name}}
    }
    $level = Invoke-ReadTool $scene 'get_current_level'
    $levelValue = Get-ToolValue $level
    if (-not ([string]$levelValue).StartsWith($ExpectedMap)) { throw "Unexpected active level: $levelValue (expected $ExpectedMap)" }
    $found = Invoke-ReadTool $scene 'find_actors' @{name='';tag='';collision_channels=@();actor_type=@{refPath='/Script/Engine.PlayerStart'}}
    $actors = @(Get-ToolValue $found)
    if ($actors.Count -eq 0) { throw 'No PlayerStart found on active level' }
    $components = Invoke-ReadTool $actor 'get_components' @{actor=@{refPath=$actors[0].refPath}}
    $logs = Invoke-ReadTool 'EditorToolset.LogsToolset' 'GetLogEntries' @{category='LogModelContextProtocol';pattern='registered|server|Server';maxEntries=5}
    $report = [ordered]@{status='passed';checkedAt=(Get-Date).ToString('o');url=$Url;initialize=$initialize;metaTools=$tools;toolsets=$catalog;currentLevel=$level;playerStarts=$found;components=$components;mcpLogEntries=$logs;readOnly=$true}
    $outputFull = [IO.Path]::GetFullPath($OutputPath)
    New-Item -ItemType Directory -Force -Path (Split-Path $outputFull) | Out-Null
    $report | ConvertTo-Json -Depth 50 | Set-Content -LiteralPath $outputFull -Encoding UTF8
    Write-Host "MCP PASS: $levelValue; PlayerStarts=$($actors.Count); report=$outputFull"
    exit 0
} catch {
    Write-Error "MCP probe failed: $_" -ErrorAction Continue
    exit 1
}
