# Noir Runner docs

Agents start here. **The repository is the memory:** decisions (dated, with who made them), verified status and known problems go into these docs in the same commit as the work, so the next agent (or Taylor) doesn't depend on any chat history or an agent's private memory.

| Doc | What it covers |
|---|---|
| [../AGENTS.md](../AGENTS.md) | Shared rules for every AI agent: goal, current priority, workflow, engineering standards, Git, reporting |
| [../CLAUDE.md](../CLAUDE.md) | Claude-specific checklist (imports AGENTS.md) |
| [AGENT_PROTOCOL.md](AGENT_PROTOCOL.md) | How to make one change safely; MVFS template for UI/visual work |
| [TESTING.md](TESTING.md) | Verification gates, commands, existing tests, screenshots rule, known issues |
| [ARCHITECTURE.md](ARCHITECTURE.md) | Who owns each mechanic; old vs new player |
| [CONTENT_LAYOUT.md](CONTENT_LAYOUT.md) | Where assets live; add a card / enemy / level |
| [CURRENT_GOAL.md](CURRENT_GOAL.md) | Checklist for the current priority; ticked only with evidence |
| [Features/](Features/README.md) | One pillar per system (movement, cards, enemies, run flow, clues, HUD, menus, levels, look, audio) |
| [PLAYER_CONTROLLER.md](PLAYER_CONTROLLER.md) | The new C++ player: movement, weapon cards, burn-away, tests |
| [Features/level-ranks.md](Features/level-ranks.md) | Level ranks: S/A/B/C target times per level, old ranking system notes |
| [Features/leaderboard.md](Features/leaderboard.md) | Steam leaderboards and local best times: API, Steamworks setup, status |
| [GAME_SYSTEMS.md](GAME_SYSTEMS.md) | C++ run flow, enemies, clues, saved progress, HUD and menus (2026-12-05) |
| [NEXT_STEPS.md](NEXT_STEPS.md) | What needs to happen next after everything merged into main (2026-12-05) |
| [MCP_SETUP.md](MCP_SETUP.md) | Unreal MCP (`noirrunner-unreal`, port 8002): connecting and recovery |
| [UPGRADE_5_8.md](UPGRADE_5_8.md) | The UE 5.4 → 5.8 upgrade: what changed and what is left |

Editor scripts: [../Tools/Invoke-UnrealPython.py](../Tools/Invoke-UnrealPython.py) (run a Python file in the open editor), [../Tools/Start-NoirRunnerEditor.ps1](../Tools/Start-NoirRunnerEditor.ps1) (open the editor), scripted tests in [../Tools/Tests/](../Tools/Tests/).
