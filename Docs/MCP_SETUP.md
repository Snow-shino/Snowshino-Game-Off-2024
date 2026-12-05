# Unreal MCP

Epic's official `ModelContextProtocol` and `AllToolsets` plugins (and `PythonScriptPlugin`) are enabled in `GameOff24.uproject`. `Config/DefaultEditorPerProjectUserSettings.ini` starts the server automatically on **port 8002** when the editor opens. Agents connect through `.mcp.json` as **`noirrunner-unreal`** at `http://127.0.0.1:8002/mcp`. MCP analytics are off (`ModelContextProtocol.EnableAnalytics=0` in `DefaultEngine.ini`).

Port 8002 is deliberate: Ravenskeep's editor uses 8000 and another configuration uses 8001, so both projects can be open at once.

## Connecting

1. Open `GameOff24.uproject` in UE 5.8 (or run `Tools/Start-NoirRunnerEditor.ps1`) and wait for the editor to finish loading.
2. Check the listener: `Get-NetTCPConnection -LocalPort 8002 -State Listen`. An open port alone doesn't prove the right editor is behind it.
3. Make one read-only editor tool call (for example list the level's actors) before promising any asset edit.
4. Agent clients read `.mcp.json` at startup: restart the agent session after changing it.

## If it fails

- **Editor open but no port 8002:** run `ModelContextProtocol.StartServer 8002` in the editor console (or through Unreal Python), then reconnect.
- **Listening but calls fail:** check for a stale agent session, the wrong project, or a single unavailable tool. Make one bounded diagnostic attempt, not endless retries.
- **Still blocked:** say exactly what is missing, ask Taylor for that one step (open the editor, restart the agent), and mark editor work NOT RUN. Never kill the editor or click through its windows without permission.

## Python fallback

When MCP lacks an operation or isn't connected, `python Tools/Invoke-UnrealPython.py <file.py>` runs a Python file in the editor that is already open, through Epic's remote execution (enabled in `Config/DefaultEngine.ini` on 2026-12-04; needs an editor restart to take effect). It refuses to run unless exactly one `GameOff24` editor answers, so it can't hit Ravenskeep by mistake.
