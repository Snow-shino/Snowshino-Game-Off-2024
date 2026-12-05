# UE 5.4 → 5.8 upgrade (2026-12-03, branch `upgrade-5.8`)

**Base:** `upgrade-5.8` starts from `cook` (`645f2cf`, "weapon swap work"), not `main`: `cook` is `main` plus the two newest commits (2025-04-05: ability respawn, display and ammo-count fixes, weapon swap work) and is the only branch with the main-menu assets (`GM_MM`, `P_MM`, `WBP_MainMenu`).

## Changed

- `GameOff24.uproject`: EngineAssociation 5.4 → 5.8. Added `ModelContextProtocol`, `AllToolsets` and `PythonScriptPlugin` (agent editor access). PaperZD and ActorPalette unchanged.
- Every asset (323 files) resaved in the 5.8 format with `-run=ResavePackages -projectonly -IgnoreChangelist`. No redirectors were found to fix.
- `Config/DefaultEngine.ini`: removed `r.Mobile.VirtualTextures` (removed from the engine; it raised an ensure at startup; `r.VirtualTextures=False` was already set). MCP analytics turned off.
- `Config/DefaultEditorPerProjectUserSettings.ini` (new): Unreal MCP server on port 8002. `.mcp.json` (new): `noirrunner-unreal`.
- Agent docs: `AGENTS.md`, `CLAUDE.md`, `Docs/`. README added.
- Untracked the Affinity lock files and the two iCloud Photos zips in `AssetArtwork/` (still on disk, now ignored by `.gitignore`).

## Verified

- **Plugins:** PaperZD (Fab, `Engine/Plugins/Marketplace/PaperZD…`) and ActorPalette (`Engine/Plugins/Experimental`) are installed for UE 5.8. PaperZD logs a harmless warning about its own `BasePaperZD.ini` name.
- **Blueprints:** `-run=CompileAllBlueprints` in 5.8: **0 errors, 0 warnings, 0 failed to load**, both before and after the resave.
- **Resave:** completed with no errors.
- **Startup noise:** "Asset Manager settings do not include an entry for assets of type GameFeatureData". It comes from engine plugins, the same in other 5.8 projects, and is harmless here.
- **Packaged build (2026-12-04):** that message was fatal for a packaged Win64 Shipping build. Fixed by adding a `GameFeatureData` entry to `[/Script/Engine.AssetManagerSettings]` in `Config/DefaultGame.ini`. BuildCookRun Win64 Shipping now succeeds (cook 0 errors; one PaperZD ini-name warning) and the exe runs into `L_prototype` with HUD and post-process (screenshot `Saved/UpgradeTest/packaged.png`, not committed). While another UE 5.8 editor has Live Coding on, package with `-nocompileeditor -unrealexe="<UE_5.8>\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"`.

## Tested after the upgrade (2026-12-03, recorded 2026-12-04)

- **Level smoke test:** PASS 11/11. Each level loaded in PIE and ran 30 s with no input; HUD shows. Screenshots and logs `Saved/UpgradeTest/` (contact sheet `contact_sheet.png`).
- **AllToolsets** Python toolsets fail to start in the editor.

## Not done / NOT RUN

- **Playing with input:** nothing has been played by hand; PaperZD arms, the post-process look, the timer and the leaderboard are untested beyond loading.
- **Main menu map:** no level in the repo uses `GM_MM` or `WBP_MainMenu`, so there is no menu map to set as GameDefaultMap. GameDefaultMap and EditorStartupMap are still `L_prototype`.
- **Leaderboard:** whatever online service it uses has not been checked.
- **Unreal MCP:** configured; a real tool call has not been recorded yet.
