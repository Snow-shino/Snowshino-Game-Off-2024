# Agent development protocol (Unreal Engine)

## 1. Scope first
Before changing anything, read `AGENTS.md`, `README.md`, this doc, [ARCHITECTURE.md](ARCHITECTURE.md), [TESTING.md](TESTING.md) and the affected [feature pillars](Features/README.md). Check git status and target branch, and whether a build, editor or PIE session is already running (another agent may have the working copy open). Check the existing C++ API, assets and tests. Restate one player-visible acceptance check and the **single authoritative owner**. Search for existing implementations; avoid feature drift and giant refactors.

## 2. Correct home for work
- **Native runtime:** `Source/GameOff24/` (the new player: `ANoirCharacter`, `UNoirMovementComponent`, `UNoirCardComponent`, `UNoirCardData`, `ANoirCardPickup`). Respect `GameOff24.Build.cs` and runtime-only dependencies. Automation tests go in `Source/GameOff24/Private/Tests/`.
- **Editor tooling:** Python scripts in `Tools/` (tests in `Tools/Tests/`), Editor Utility tools; never put `UnrealEd` into the runtime module.
- **Authored definitions:** Data Assets (cards `Content/BPS/Player/Cards/DA_Card_*`, enemies, clues). Immutable definitions, not live runtime state.
- **Game flow and level content:** Blueprints in `Content/BPS/` (`GM_Runner`, enemies, clues, finish line). Level Blueprints only for level-specific triggers.
- **Presentation:** flipbooks, UMG (`Content/BPS/Widgets/`), materials and post-process (`Content/Mats/`), Niagara (`Content/Niagra/`). They read state; they don't decide damage, ammo, cards, the timer or clues.

## 3. Smallest safe iteration
Read → locate owner → inspect git / current editor state → write the test or acceptance check → make one cohesive change → compile the affected target only when code changed → sync editor reflection / compile Blueprints when relevant → verify in PIE / Automation with screenshots → run available regression checks → update the living doc → review diff → commit/push as authorized. Keep a running note of files, Unreal assets, public API changes, dependent features, verification and outstanding risks.

## 4. Unreal-specific safety and speed
Native layout/reflection changes (`UCLASS/USTRUCT/UPROPERTY/UFUNCTION`, constructor-created components) require closing the editor, building and relaunching. Do not assume Live Coding refreshes structural reflection. Keep the editor open for materials, UMG, Data Assets, levels and existing Blueprint graphs. Reuse official Unreal MCP; no simulated desktop clicks. Save assets and read back graph connections and references. Changes made to level actors from editor Python must call `modify()` on the actor/component, or the level save can drop them. Batch C++ edits to avoid repeated builds.

Do not kill active builds or wipe `DerivedDataCache/`, `Binaries/` or `Intermediate/` by default.

## 5. One authority and separation
One owner each for movement, held cards and ammo, pickups, enemy count and level clear, clues, the run timer, the finish and the leaderboard ([ARCHITECTURE.md](ARCHITECTURE.md)). Use stable APIs and events (`OnCardsChanged`, `OnBurnStarted`, …) rather than reaching into another owner's state. Prefer composition over huge manager objects. Never introduce a second mechanism under a different name. While the old `CBP_Player` and the new `BP_NoirPlayer` coexist, one level uses one of them; don't make a system that needs both.

## 6. Test evidence
Run the relevant UE Automation tests and PIE verification. A native build ≠ Blueprint compile ≠ editor-loaded reflection ≠ PIE ≠ packaged build. Report exact PASS / FAIL / NOT RUN with the command, map, observed result, logs and **screenshots** (see [TESTING.md](TESTING.md#screenshots-are-part-of-the-evidence)). Acknowledge unavailable editor environments.

## 7. Documentation / commit checklist
Update the affected `Docs/Features/*.md`: actual source/asset paths, owner, APIs, dependencies, changed behaviour, test evidence, failures, remaining work, and any decision Taylor made (dated, named). Update README status only on verified implementation. Check for accidental generated files, secrets, unrelated plugin changes, broken redirectors, hard-coded local paths, new compile dependencies, uncommitted `*.uasset/*.umap` and destructive diffs. Never force-push. Use focused commits.

Completion response: **what changed | owner | files and asset paths | checks (PASS / FAIL / NOT RUN) | editor / PIE / reflection state | screenshots | docs | commit / branch | next blocker**.

## Minimum viable feature specification (MVFS)

Before implementing or revising a visual or gameplay feature, capture **only essential information** in its living pillar:

1. **Owner and boundaries:** the actual C++ class / Blueprint / widget responsible; what is presentation versus authoritative state.
2. **Goal and reference:** one-sentence player-visible behaviour and any art or screenshot reference from Taylor. Record design requirements, not an assertion that the reference has been implemented.
3. **Data contract:** fields needed, the actual API or asset providing each, and how changes notify the UI.
4. **Interactions:** keyboard/mouse (and controller if supported) inputs; failure handling.
5. **States:** normal, empty (no card / cigar), disabled, burning, error.
6. **Layout constraints:** at 1280×720, scale behaviour, clipping/overlap, legibility over the noir post-process.
7. **Validation:** smallest automation / Blueprint / PIE assertions plus a screenshot review.
8. **Known gaps:** exact unresolved editor, asset or data dependency. Mark absent features Planned, not Done.

Use this as a lightweight specification, not permission to overbuild. A good reference is binding for appearance, not proof of game logic.

## Artist reference → editor implementation loop

Inspect the **real asset** (widget, flipbook, material) through a live MCP tool, preserve functional names and bindings, then modify the real asset. Compile/save/read back, capture a PIE screenshot, compare to Taylor's reference and iterate. Placeholder art must look intentional; never ship the default white image block or visible `Text Block` strings. Do not claim a successful PIE, flipbook, material or UI interaction without running it. Follow [MCP recovery](MCP_SETUP.md) instead of repeated blind retries.
