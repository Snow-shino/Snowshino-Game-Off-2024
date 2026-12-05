# Open the Noir Runner editor. The Unreal MCP server starts on port 8002 (Config/DefaultEditorPerProjectUserSettings.ini).
$ErrorActionPreference = 'Stop'
$Project = Join-Path $PSScriptRoot '..\GameOff24.uproject'
$Editor = 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe'
if (-not (Test-Path $Project)) { throw "Project not found: $Project" }
if (-not (Test-Path $Editor)) { throw "Unreal Editor not found: $Editor" }
$Listener = Get-NetTCPConnection -LocalAddress 127.0.0.1 -LocalPort 8002 -State Listen -ErrorAction SilentlyContinue
if ($Listener) { Write-Host 'Port 8002 already has a listener: a Noir Runner editor is probably open already.' }
Start-Process -FilePath $Editor -ArgumentList @("`"$Project`"") -WorkingDirectory (Split-Path $Project)
