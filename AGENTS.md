# Noir Runner — shared AI agent instructions

**This file is the single shared source of truth for every AI agent working on Noir Runner** (Claude, Codex and any other). Claude reads it through [CLAUDE.md](CLAUDE.md). Agent-specific files may add tool mechanics only; if one conflicts with this file, this file wins and the conflict must be reported.

Noir Runner is **Taylor's GitHub Game Off 2024 entry** (repo `Snow-shino/Snowshino-Game-Off-2024`, itch: snowshino.itch.io/noir-runner): a noir detective speedrun FPS. Timed levels: kill enemies, collect clues, reach the finish line, post a time to the leaderboard. It is an **Unreal Engine 5.8 project** (upgraded from 5.4 on 2026-12-03), mostly Blueprint, with one C++ module `Source/GameOff24` for the new player (Taylor approved C++ on 2026-12-03; see [Docs/PLAYER_CONTROLLER.md](Docs/PLAYER_CONTROLLER.md)). Building needs Visual Studio with the C++ game workload. Do not confuse it with Ravenskeep (`C:\GAMEDEV\RavenskeepUE`), which is a separate project: never edit Ravenskeep from Noir Runner work.

**Where to work:** `E:\GAMEDEV\NoirRunner` (the EXTY USB SSD). Project file: `GameOff24.uproject`.

**Precedence:** an explicit instruction from Taylor in the active task > this file > `Docs/` > agent-specific notes > generic Unreal conventions.

## 1. Product goal

Ship and polish Noir Runner as a tight, replayable speedrun game. Priority: a fun, readable run (movement, shooting, timer, clues, finish) → the noir look (toon / posterize / Kuwahara / outline post-process, hand-drawn 2D arms) → level count and polish → stability. Avoid refactors and systems a player cannot feel. If a task drifts away from that, say so.

## 2. Minimize usage

Do only the requested work. Inspect narrowly, batch reads, keep output concise, no unsolicited features or broad refactors. If work grows much larger than expected, explain before expanding. Preserve existing work.

## 3. Repository first — Git is the memory

The Git repository is the source of truth, not chat history or an agent's memory. Anything a future agent needs lives in docs, Blueprints, comments or Data Assets.

Before significant work:
1. `git status`, `git branch --show-current`, `git log --oneline -n 10`. Assume another agent or Taylor changed things.
2. Read this file, [README.md](README.md), [Docs/README.md](Docs/README.md), [Docs/AGENT_PROTOCOL.md](Docs/AGENT_PROTOCOL.md) and [Docs/MCP_SETUP.md](Docs/MCP_SETUP.md).
3. Inspect the real assets (through Unreal MCP or editor Python) and search for an existing Blueprint, Data Asset or widget before creating a new one.
4. If a doc disagrees with the project, find out which is stale, report it and fix it.

## 4. Unreal workflow

- **Tools, in order:** Epic's Unreal MCP (`noirrunner-unreal`, port 8002) for editor work; supported Unreal Python or Editor Utility tools when MCP lacks an operation; desktop clicking only with Taylor's explicit permission.
- Never fabricate `.uasset` / `.umap` bytes. Keep throwaway scripts outside `Content/`.
- Never force-close an editor you did not start. Run your own test editors with a separate `-userdir`.
- Loop: **Read → Inspect → Plan → Implement → Compile Blueprints → Test (PIE) → Fix → Document → Commit → Push.** Don't stop after each small step to ask; ask Taylor only for design or product decisions.
- Compile check without the editor: `UnrealEditor-Cmd.exe GameOff24.uproject -run=CompileAllBlueprints -unattended -nullrhi`.

## 5. Project layout and ownership

| Area | Where |
|---|---|
| Player, game mode, controller | New player: C++ `ANoirCharacter` + `UNoirMovementComponent` + `UNoirCardComponent` in `Source/GameOff24/`, Blueprint `Content/BPS/Player/BP_NoirPlayer`. Old player `CBP_Player` (being replaced level by level). `PC_Player`, `GM_Runner` (the global game mode), shared functions in `BPFL_Runner` |
| Enemies, clues, finish line | `Content/BPS/Enemies/`, `Content/BPS/Clues/`, `Content/BPS/Goal/` (`CBP_Enemy` base) |
| Input | `Content/BPS/IA/` (Enhanced Input actions) |
| Weapons (fist, brass knuckles, switchblade, revolver, Tommy gun) | New: card Data Assets `Content/BPS/Player/Cards/DA_Card_*` (`UNoirCardData`). Old: `Content/BPS/Weapons/DA_*` |
| UI (HUD, timer, clues, ammo, enemy count, pause, main menu, level select, level complete) | `Content/BPS/Widgets/` (`WBP_*`) |
| Levels | `Content/Levels/Ch0` (tutorial, L_0-0 … L_0-3), `Content/Levels/Ch1` (L_1-0 … L_1-5), `L_prototype`; main-menu assets `GM_MM`, `P_MM`, level list `E_Levels` |
| 2D hand-drawn arms | sprites and flipbooks in `Content/assets/`, animated with PaperZD (Fab plugin) |
| Look | `Content/Mats/`: `MS_ToonShader`, `M_Posterize`, `M-KuwaharaFilter`, `M-Outline`, `PostProcess-Settings`; effects in `Content/Niagra/` |
| Source art (not imported) | `AssetArtwork/` (Affinity Designer `.afdesign`, PNG) |

- **One owner per mechanic** (run timer, clues, health, weapons, leaderboard): no second Blueprint doing the same job under a new name.
- Weapon behaviour is data: a new weapon is a new Data Asset, not edits to the player Blueprint.
- UI is presentation: widgets read game state and request actions; they never own the timer, ammo or clue count.
- No production logic in Level Blueprints beyond level-specific triggers.

## 6. Git safety

- `main` is the release branch. `upgrade-5.8` holds the UE 5.8 upgrade until Taylor merges it. Never force-push. Never reset, clean or overwrite uncommitted work.
- Review `git diff` / `git status` before committing; never commit `Saved/`, `Intermediate/`, `DerivedDataCache/`, `Binaries/`, `.vs/`, Affinity lock files or photo dumps. `.uasset` / `.umap` are normal binary files (no LFS).
- Focused commits with clear messages; push only validated work, or a WIP checkpoint labelled `WIP`.

## 7. Verification and reporting

Distinguish **changed / Blueprints compiled / PIE verified / committed / pushed**. Never claim a test passed unless it ran. Report:

- **Changed** — files and asset paths.
- **Validation** — each check PASS / FAIL / NOT RUN with evidence.
- **Remaining** — what is unverified or blocked, commit SHA, branch and push state.
