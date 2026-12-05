# Noir Runner — shared AI agent instructions

**This file is the single shared source of truth for every AI agent working on Noir Runner** (Claude, Codex and any future agent). Codex reads `AGENTS.md` natively; Claude reads it through [CLAUDE.md](CLAUDE.md), which imports this file. Agent-specific files may add tool mechanics for that agent only; they must not redefine Noir Runner architecture, priorities or Git rules. If an agent-specific file ever conflicts with this one, this file wins and the conflict must be reported and fixed.

Noir Runner is **Taylor's GitHub Game Off 2024 entry** (repo `Snow-shino/Snowshino-Game-Off-2024`, itch: snowshino.itch.io/noir-runner): a noir detective speedrun FPS with hand-drawn 2D arms over a toon, posterized, outlined world. It is an **Unreal Engine 5.8 project** (upgraded from 5.4 on 2026-12-03), mostly Blueprint, with one C++ module `Source/GameOff24` for the new player (Taylor approved C++ on 2026-12-03). Building needs Visual Studio with the C++ game workload. Do not confuse it with Ravenskeep (`C:\GAMEDEV\RavenskeepUE`), which is a separate project: never edit Ravenskeep from Noir Runner work.

**Where to work:** `E:\GAMEDEV\NoirRunner` (the EXTY USB SSD). Project file: `GameOff24.uproject`. If another agent has a branch checked out there with the editor open, do not switch branches under it: use a separate clone or `git worktree` and coordinate.

**Precedence:** explicit instruction from Taylor in the active task > this file > canonical `Docs/` design contracts > agent-specific notes > generic Unreal conventions. Implementation details (class names, asset paths, verified status) come from the repository docs and actual code and assets, not from this summary or chat memory. If chat instructions conflict with repository documentation, name the conflict before proceeding.

## Current design priority

**The new player (Taylor, 2026-12-03):** rebuild the player in C++ with fast, great-feeling movement, alongside the old `CBP_Player`, then move real levels over one at a time. Design rules, code and status: [Docs/PLAYER_CONTROLLER.md](Docs/PLAYER_CONTROLLER.md); the per-system pillars are [Docs/Features/player-movement.md](Docs/Features/player-movement.md) and [Docs/Features/weapon-cards.md](Docs/Features/weapon-cards.md). Checklist for the current goal: [Docs/CURRENT_GOAL.md](Docs/CURRENT_GOAL.md).

Taylor's design rules (2026-12-03), binding until Taylor changes them:

- Fast, Neon White-like runs: clear the enemies to progress; pickups are hand-placed and don't respawn, so the route is the strategy. (Taylor worries it may feel too close to Neon White; keep that in mind when proposing features.)
- **Base moves are always available:** wall run, single jump (coyote time allowed), slide. **No resource meter.**
- **Weapon cards are the resources.** A card gives a weapon and an ability (Revolver = double jump, Brass Knuckles = ground slam, Switchblade = dash, Tommy Gun = rapid fire, fists/cigar = none). Spend it either by attacking with its limited ammo or by using the ability once; then the weapon burns away and you're back to the unarmed cigar.
- First-person hands are PaperZD / Paper2D flipbooks drawn by Taylor. Taylor focuses on art; agents make the feel work.

Design docs are not proof of implementation. Older decisions are kept in the dated sections of the docs they belong to.

---

## 1. Product goal — every task moves Noir Runner toward a great run

Ship and polish Noir Runner as a tight, replayable speedrun game. Priority order when choosing or scoping work:

1. A fun, readable run: movement, weapon cards, enemies, timer, clues, finish.
2. The noir look: toon / posterize / Kuwahara / outline post-process and Taylor's hand-drawn arms.
3. Level count and level polish.
4. Stability and a working packaged build.
5. Sustainable architecture that supports this without unnecessary complexity.

Avoid endless refactoring, overengineering, feature creep and polishing systems a player cannot feel. When two designs both work, prefer the one that gets a player-visible result sooner. If a task looks like it is drifting away from that, say so.

## 2. Standing user preference — minimize usage

Do only the requested work. Inspect narrowly, batch necessary reads, keep output concise, and avoid unsolicited features, artifacts, broad refactors and repeated checks. Validate as needed for the change and repeat checks only when changes, failures or unresolved concerns justify it. If work becomes substantially larger than expected, explain before expanding. If blocked, explain the blocker and propose a bounded next step before extended diagnosis or repeated retries. Preserve existing work.

## 3. Repository first — Git is the memory

**The Git repository is the source of truth.** Do not rely on previous chat context, remembered implementation details, old plans or generic Unreal conventions where the repository says otherwise. Do not make Noir Runner depend on any agent remembering Noir Runner: anything a future agent needs must live in docs, code, comments, tests or Data Asset schemas. **Decisions Taylor makes are written into this file or the relevant doc with the date and Taylor's name** (for example "Taylor, 2026-12-03").

Before significant work:

1. Check Git (`git status`, `git branch --show-current`, `git log --oneline -n 10`). Assume another agent or Taylor changed the repo since your last session.
2. Read this file, [README.md](README.md), [Docs/README.md](Docs/README.md), [Docs/AGENT_PROTOCOL.md](Docs/AGENT_PROTOCOL.md), [Docs/ARCHITECTURE.md](Docs/ARCHITECTURE.md) and [Docs/TESTING.md](Docs/TESTING.md).
3. Read the affected pillar in [Docs/Features/](Docs/Features/README.md) and any design doc linked from it. Search for Markdown recursively; do not assume all docs live in one folder.
4. Inspect the actual code and assets. Search for an existing equivalent (C++ classes, Blueprints, Data Assets, widgets, enums, feature terms) before creating anything — never make a second pickup, timer or weapon system because you missed the first.
5. If documentation conflicts with implementation, determine which is newer and whether the code drifted, the doc is stale, or the architecture intentionally changed. Do not silently pick one; report it and fix the stale side as part of the work.

Do not reread every file for a tiny task, but for a new system or architecture change read all documentation relevant to that system.

## 4. Unified Unreal development workflow

### One integrated agent

Own the complete requested development loop in the current task, from source through editor assets, verification and Git. Do not start additional agents or parallel development sessions unless Taylor explicitly requests them. Do not edit shared source concurrently with another active build or agent. Detect conflicting work (another branch checked out, an editor open, an active build) and report it before proceeding.

### Tool priorities and desktop restrictions

1. Use local source and build tools for C++.
2. Use Epic's official Unreal MCP (`noirrunner-unreal`, port 8002) for editor-facing operations.
3. Use supported Unreal Python ([Tools/Invoke-UnrealPython.py](Tools/Invoke-UnrealPython.py) into the open editor, or `-ExecCmds="py <file>"` in an editor you started), Editor Utility tools, or other noninteractive Unreal APIs when the MCP operation is insufficient.
4. Use manual desktop automation only after explaining a genuine limitation of those routes and obtaining explicit permission for that operation.

Do not use simulated mouse movement, clicks, keyboard input, window-control agents, screen-coordinate navigation, PyAutoGUI, AutoHotkey, SendKeys, remote desktop or screenshot-driven GUI automation by default. Unreal screenshot capture is allowed for verification, but screenshots do not authorize desktop automation. Keep authoring and temporary validation scripts outside `Content/` (repo scripts go in `Tools/`, throwaway output in `Saved/`). Never fabricate `.uasset` or `.umap` binaries.

### MCP connection and editor lifecycle

Reuse the configured `noirrunner-unreal` connection at `http://127.0.0.1:8002/mcp` when it matches the active project. Verify the real listener and at least one actual editor tool call. Preserve unrelated MCP connections (Ravenskeep uses 8000) and do not install a duplicate bridge. A configured connection is not proof of a reachable editor. See [Docs/MCP_SETUP.md](Docs/MCP_SETUP.md).

The Unreal Editor and its MCP server must be running for editor calls. If a connection fails, distinguish editor closure, server shutdown, stale connection and a tool-specific failure. Use a bounded diagnostic rather than repeatedly calling an unavailable server. Continue independent C++ work when MCP is unavailable, and explicitly track dependent editor work.

Batch related C++ changes before compiling. Track three distinct states for each native feature — **source written, target compiled, and running editor reflection synchronized**. A successful build or Live Coding response does not establish that the current editor loaded new types or layouts. For `UCLASS`, `USTRUCT`, `UPROPERTY`, `UFUNCTION`, constructor or component changes, prefer an editor-closed build and a fresh editor launch before creating dependent Blueprint assets.

When a restart is required, first check active builds, PIE and unsaved work. Save relevant editor assets through MCP when possible and verify the result. Explain the reason and ask Taylor to close or restart Unreal normally. **Never force-close, kill or control editor windows you did not start.** Run your own test editors with a separate `-userdir`. Do not stop active builds without permission. Do not make MCP calls while the editor is closed.

Keep Unreal running for work confined to existing reflected APIs: UMG, Blueprint graphs, Data Assets, input mappings, materials and level content.

### Mandatory feature completion workflow

The loop is **Read → Inspect → Plan → Implement → Build → Test → Fix → Document → Commit → Push**, in detail:

1. Inspect the existing implementation, relevant docs and the task's acceptance check.
2. Check Git changes and active source/editor work. Preserve uncommitted work.
3. Identify the smallest necessary C++ batch and its editor dependencies.
4. Implement native code and Blueprint-facing APIs.
5. Compile the required target and run the relevant automation tests.
6. When structural changes require it, coordinate one normal editor restart with Taylor.
7. Verify MCP connectivity and the actual loaded reflection.
8. Create and configure real editor assets through MCP or the supported fallback APIs.
9. Compile the resulting Blueprints and save the modified assets without discarding unrelated unsaved changes.
10. Read back properties, references, widget hierarchies and graph connections.
11. Run the relevant PIE checks, **with screenshots** ([Docs/TESTING.md](Docs/TESTING.md)).
12. Report exact results, partial states, untested behaviour and restart dependencies.
13. Update the affected docs (section 8), then commit and push verified changes to the requested branch (section 7). Explicitly label any user-requested unverified checkpoint `WIP`.

Do not stop after C++ compilation when editor work is in scope. Do not equate a native class, a script or an asset-creation response with a working feature. Never claim a test passed unless it ran. Once the outcome is clear, run the whole loop without stopping after each small step to ask whether to continue; ask Taylor only when a decision genuinely changes game design or product intent.

## 5. Engineering standards

### Ownership and data

Always ask **who should own this data?**

- Configuration shared by a type (a weapon card, an enemy type, a clue) → a Data Asset. Immutable at runtime.
- Runtime state (ammo left, cards held, run time, clues found, enemies left) → a runtime component or actor; never inside the Data Asset.
- **One authoritative owner per mechanic**; no duplicate managers and no second mechanism under a new name. Never store the same authoritative state in both a widget and a gameplay owner. See the ownership map in [Docs/ARCHITECTURE.md](Docs/ARCHITECTURE.md).

### C++ and Blueprint split

C++ (only `Source/GameOff24`) owns the new player (movement, input binding, weapon cards and pickups) and, since **Taylor, 2026-12-05 ("redo all the systems in a clean way in C++")**, the game systems too: run flow (game mode, timer, enemy count, finish, death/restart), enemies and their bullets, health, clues, saved progress, the level list and the run screens (HUD, start, level complete, pause, main menu). Blueprints and Data Assets own level content, art, tuning and presentation: Data Assets (`DA_`) for types, Blueprint children (`BP_`, `WBP_`) for art and styling. The old Blueprint systems stay alongside until each level is switched and verified. No production logic in Level Blueprints beyond level-specific triggers, no copy-pasted graphs, and no parallel C++/Blueprint implementations of the same state. Don't add more C++ modules unless Taylor asks.

Modern UE C++: clear ownership, narrow interfaces, `TObjectPtr` for `UPROPERTY` object members, weak references where ownership is not intended, defensive validation and meaningful logs. Avoid god classes, hard-coded paths and stringly typed behaviour. Gameplay code must not depend on editor-only modules. Keep header churn low for build speed.

**Naming:** follow existing conventions — `Noir`-prefixed C++ types (`ANoirCharacter`, `UNoirCardComponent`, `UNoirCardData`); Blueprints `BP_` / `CBP_` (character) / `PBP_` (pickup), Data Assets `DA_`, widgets `WBP_`, materials `M_` / `MI_`, Niagara `NS_`, levels `L_<chapter>-<number>`. New player assets go in `Content/BPS/Player/`. Inspect before naming; don't rename production assets without checking references. Folder layout: [Docs/CONTENT_LAYOUT.md](Docs/CONTENT_LAYOUT.md).

**Designer experience:** Taylor should make content (cards, levels, art) without editing C++. Expose only genuine tuning controls in clear categories (the movement tuning lives under **Noir** on the Character Movement component), with tooltips and sensible defaults. A missing required asset (flipbook, card data) must fail loudly in development, not silently.

## 6. Existing design contracts (binding)

### Canonical documentation and cross-system protocol

Start from [README.md](README.md), [Docs/README.md](Docs/README.md), [Docs/AGENT_PROTOCOL.md](Docs/AGENT_PROTOCOL.md), [Docs/ARCHITECTURE.md](Docs/ARCHITECTURE.md) and [Docs/TESTING.md](Docs/TESTING.md). Read the affected document(s) in `Docs/Features/` before changing a mechanic. The editor/MCP/restart rules in section 4 remain mandatory.

For every bounded iteration: **read → identify the owner → inspect implementation and dirty files → modify → validate the affected behaviour → run available regression checks → update living docs → inspect diff → report**. Report exact PASS/FAIL/NOT RUN, environment and reason; never infer a successful build, reflected class, Blueprint compile, PIE test or visual result from a source edit.

Core rules:
- One owner each for the run timer, enemy count / level clear, clues, health, held cards and ammo, pickups and the leaderboard.
- Weapon behaviour is data: a new weapon is a new card Data Asset, not edits to the player.
- UI is presentation: widgets read state from the owner and request actions; they never own the timer, ammo, cards or clue count.
- Pickups are placed by hand in levels and do not respawn in normal levels.
- For every change update the affected `Docs/Features/` pillar: actual files and assets, owner, inputs/outputs, verification evidence, open issues. Update README status only upon validation.
- Never make broad engine switches, destructive Git operations, force-pushes, level overwrites or plugin rewrites implicitly.

### Minimum viable feature specification (MVFS) and visual gate

Before any UI or visual task write a compact feature contract in the affected `Docs/Features/` pillar: **owner, player-visible goal, required data and source, interactions, layout/reference, empty/error states, dependencies, asset paths, tests and objective acceptance criteria**. Template: [Docs/AGENT_PROTOCOL.md](Docs/AGENT_PROTOCOL.md#minimum-viable-feature-specification-mvfs).

**Visual work is not finished when a widget or material exists or compiles.** Inspect and change the actual asset through MCP, compile, save and read back, and capture a PIE screenshot at 1280×720. Compare against the reference (Taylor's art or screenshot). Never claim a screenshot comparison if no screenshot was captured.

If MCP is unavailable, follow [Docs/MCP_SETUP.md](Docs/MCP_SETUP.md) recovery steps **once**, then report the exact blocker and editor-dependent work NOT RUN. Do not write fake `.uasset` files.

### Gameplay tests come with pictures (Taylor, 2026-12-04)

Every gameplay (PIE) test captures screenshots of the moments it checks, and the agent sends them to Taylor with the report. Taylor often follows from their phone: send screenshots as files and keep reports short. Details in [Docs/TESTING.md](Docs/TESTING.md#screenshots-are-part-of-the-evidence).

## 7. Git safety and agent collaboration

- Before substantial work: `git status`, `git branch --show-current`, `git log --oneline -n 10`. Know your branch. Taylor switches between agents — assume another agent may have pushed; the repository wins over your expectations, and never overwrite another agent's valid work.
- Never blindly reset, clean, checkout, stash-drop or overwrite uncommitted user work. Never force-push unless explicitly instructed. Never delete code, assets or "unused-looking" systems without verifying references.
- Before committing: review `git diff` and `git status`; exclude build artifacts (`Binaries/`, `Intermediate/`, `DerivedDataCache/`, `Saved/`, `.vs/`), caches, secrets, Affinity lock files and photo dumps. `.uasset`/`.umap` are committed as normal binary files, not Git LFS. Do not migrate history to LFS. Use focused commits with understandable messages.
- Fetch and reconcile the requested remote branch safely before pushing (fast-forward or a clean merge/rebase of your own commits). If a conflict requires a product or design decision, stop and report it instead of choosing for Taylor.
- **Push completed, validated work to the authorized branch when the active task or established workflow authorizes it.** Never push broken or unverified work as complete; a user-requested checkpoint is allowed but must be labelled `WIP`/unverified in the commit message.
- Branches: `main` is the release branch (last updated 2024-12-14). `upgrade-5.8` holds the UE 5.8 upgrade (PR #5 into `main`) until Taylor merges it; feature work branches from it. Keep the active branch unless Taylor requests another; do not retarget the remote default or switch branches implicitly.

## 8. Documentation is part of implementation

When a design or architecture decision changes — movement, cards, enemies, game flow, UI ownership — update the relevant Markdown in the same body of work, with the date and who decided. Record actual file and `/Game/` asset paths, owners, dependencies, evidence and remaining issues in the affected `Docs/Features/` pillar. Keep "approved design", "source present", "compiled", "editor verified" and "PIE verified" visibly distinct. Discovered technical debt that does not block the task is documented, not fixed opportunistically. If a reusable rule emerges, add it here or to the canonical doc it belongs to — not to an agent-specific file or an agent's private memory.

## 9. Verification and reporting — no fake completion

Code being written is not completion. Distinguish **implemented / compiled / automation tested / Blueprints compiled / editor verified / PIE verified / packaged / committed / pushed** — these are not equivalent. Gates and commands are in [Docs/TESTING.md](Docs/TESTING.md). Documentation-only changes need Markdown/link/diff validation, not a rebuild. If something could not be tested, say so explicitly; never state "everything works" without evidence.

Report concisely after work:

- **Changed** — meaningful changes, files and asset paths.
- **Architecture** — decisions made and owners.
- **Validation** — builds/tests actually run, each **PASS / FAIL / NOT RUN** with evidence (and screenshots for gameplay).
- **Remaining** — incomplete, unverified or blocked items, editor/restart dependencies, commit SHA and branch/push state.

Do not paste giant logs unless needed.
