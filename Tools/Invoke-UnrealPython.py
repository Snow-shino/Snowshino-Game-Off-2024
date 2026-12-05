"""Run a Python file in the already-open Noir Runner editor through Epic's remote execution.

Usage: python Tools/Invoke-UnrealPython.py path/to/script.py
Needs [/Script/PythonScriptPlugin.PythonScriptPluginSettings] bRemoteExecution=True (Config/DefaultEngine.ini).
"""
import json
import pathlib
import sys
import time

sys.path.insert(0, r"C:\Program Files\Epic Games\UE_5.8\Engine\Plugins\Experimental\PythonScriptPlugin\Content\Python")
import remote_execution

PROJECT_NAME = "GameOff24"

remote = remote_execution.RemoteExecution()
try:
    remote.start()
    time.sleep(2)
    nodes = [n for n in remote.remote_nodes if n.get("project_name") == PROJECT_NAME]
    if len(nodes) != 1:
        raise RuntimeError(f"Expected one running {PROJECT_NAME} Python endpoint, found {len(nodes)}")
    remote.open_command_connection(nodes[0]["node_id"])
    result = remote.run_command(pathlib.Path(sys.argv[1]).read_text(encoding="utf-8"))
    result.pop("command", None)
    print(json.dumps(result, indent=2))
    if not result["success"]:
        sys.exit(1)
finally:
    remote.stop()
