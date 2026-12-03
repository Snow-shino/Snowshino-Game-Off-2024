# Noir Runner — Claude instructions

**Read [AGENTS.md](AGENTS.md) first.** It is the single shared source of truth for every AI agent on Noir Runner. This file only adds Claude-specific reminders. If anything here conflicts with `AGENTS.md`, `AGENTS.md` wins — report the conflict.

@AGENTS.md

## Claude checklist

1. **Read before acting:** `AGENTS.md`, then `README.md`, `Docs/README.md`, `Docs/AGENT_PROTOCOL.md`, `Docs/MCP_SETUP.md`.
2. **Inspect the real project:** Git state, then the actual Blueprints and assets (Unreal MCP `noirrunner-unreal` on port 8002). Chat history and memory are not the source of truth; the repository is.
3. **C++ is limited to `Source/GameOff24`** (the new player, approved by Taylor 2026-12-03). Keep gameplay data in Data Assets and Blueprints; don't add more modules unless Taylor asks.
4. **Run the full loop** (Read → Inspect → Plan → Implement → Compile → Test → Fix → Document → Commit → Push) without stopping to ask about small steps.
5. **Never touch `C:\GAMEDEV\RavenskeepUE`** from this project.
6. **Report** Changed / Validation (PASS / FAIL / NOT RUN) / Remaining, plus commit SHA and push state. Taylor often follows from their phone: send screenshots as files and keep reports short.
