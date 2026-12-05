# Noir Runner — Claude instructions

**Read [AGENTS.md](AGENTS.md) first.** It is the single shared source of truth for every AI agent on Noir Runner. This file only adds Claude-specific reminders; it does not redefine architecture, priorities or Git rules. If anything here appears to conflict with `AGENTS.md`, `AGENTS.md` wins — report the conflict.

@AGENTS.md

## Claude checklist

1. **Read before acting.** `AGENTS.md`, then the docs it lists (`README.md`, `Docs/README.md`, `Docs/AGENT_PROTOCOL.md`, `Docs/ARCHITECTURE.md`, `Docs/TESTING.md`) and the affected `Docs/Features/` pillar.
2. **Inspect the real code and assets.** Check Git state, search for existing systems, and confirm classes and assets exist before relying on them (Unreal MCP `noirrunner-unreal`, port 8002). Chat history and memory are not the source of truth; the repository is.
3. **Follow established architecture.** One owner per mechanic, weapon cards as Data Assets, UI as presentation. C++ only in `Source/GameOff24` (Taylor, 2026-12-03).
4. **Run the full loop:** Read → Inspect → Plan → Implement → Build → Test → Fix → Document → Commit → Push. Do not stop after each small step to ask; ask Taylor only for genuine design or product decisions.
5. **Update documentation** in the same body of work whenever design, ownership or verified status changes, with the date and who decided.
6. **Push to the authorized branch only when authorized**, and only validated work or a clearly labelled `WIP` checkpoint. Never force-push or discard unrelated work.
7. **Report** Changed / Architecture / Validation (PASS / FAIL / NOT RUN with evidence) / Remaining, plus commit SHA and push state. **Send screenshots of every gameplay test** as files; Taylor often reads from their phone, so keep reports short.
8. **Never claim an untested feature works.** Source written ≠ compiled ≠ editor-reflected ≠ PIE verified.
9. **Never touch `C:\GAMEDEV\RavenskeepUE`** from this project.

Claude's private memory holds only working preferences, never project facts: those go in the repo.
