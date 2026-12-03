# Agent development protocol (Blueprint-only Unreal project)

## 1. Scope first
Read `AGENTS.md`, `README.md`, this doc and `MCP_SETUP.md`. Check Git status and branch, and whether an editor or PIE session is already running. State one player-visible acceptance check and the single Blueprint that owns the mechanic. Search for an existing Blueprint, Data Asset or widget first.

## 2. Where work goes
- **Gameplay rules:** the owning Blueprint in `Content/BPS/` (player, game mode, enemies, pickups, finish line).
- **Tunable data:** Data Assets (weapons in `Content/BPS/Weapons/`), not hard-coded numbers in graphs.
- **UI:** widgets in `Content/BPS/Widgets/` read state and call into the owner; they never hold the timer, ammo or clue count.
- **Look:** post-process and materials in `Content/Mats/`; effects in `Content/Niagra/`.
- **Level-specific triggers only** in Level Blueprints.

## 3. Smallest safe iteration
Read → locate the owner → inspect the real asset through MCP → make one cohesive change → compile and save the Blueprint → test in PIE → update the docs → review the diff → commit. Read assets back after saving (graph connections, references, Data Asset values).

## 4. Evidence
Blueprint compile ≠ PIE tested ≠ packaged build. Report PASS / FAIL / NOT RUN with the map, the command or test, and what was observed. Capture a screenshot for anything visual. Never claim a run you did not do.

## 5. Commit checklist
No `Saved/`, `Intermediate/`, `DerivedDataCache/`, `Binaries/`, Affinity lock files or photo zips. No accidental changes to unrelated levels. No hard-coded local paths. Focused commits; never force-push.

Completion report: **what changed | owner | files and asset paths | checks (PASS / FAIL / NOT RUN) | docs | commit and branch | next blocker**.
