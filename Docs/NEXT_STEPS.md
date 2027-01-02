# Noir Runner: next steps

## Demo integration

The astra/demo-playtest branch includes the movement and controller work, Roll Call, demon animation, ink projectiles and case results. The editor opens on L_MainMenu. The local best is visible on results. See [menus](Features/menus.md) and [HUD](Features/hud.md) for the current test evidence.

2027-01-01. First Night waterfront and the three Chapter 0 clue moves are in the integrated branch. See [pickup checks](Features/clues.md). Standalone campaign progression PASS 21/21 through the last return to the menu. [Screenshots](https://drive.google.com/file/d/1HUOLpv1k412wY3u69awtA5MI5Vuj0kTh/view). Tools/Tests/noir_campaign_test.py starts at L_T-1 with isolated saves and Steam offline. It uses invulnerability, teleporting to clues and one finish per map, direct damage and the Next Level action. This checks progression, not traversal or hand play. See Saved/AstraQA/FerryCampaign2/run.log.

Win64 Development BuildCookRun PASS (Saved/AstraQA/PlayPack.log). All 21 maps and menu cooked. Packaged main menu and timed direct launches of L_T-1, L_0-1 and L_6-0 PASS. See [startup captures](https://drive.google.com/file/d/1xsqveKhih7sTvvWlsucKspyCxRPyY8uA/view) and [First Night at frame 47](https://drive.google.com/file/d/1_zxKFtWC4wF3quAvtZLC4Q183YgA8FvL/view). The first startup capture for L_T-1 preceded geometry display. Local launcher Saved/AstraQA/NoirRunnerPlay/Windows/Play Noir Runner.cmd keeps saves under NoirRunnerPlay/Player and uses -nosound. Full packaged traversal and human controller feel NOT RUN.

The [L_0-1 gallery Strafer](Features/enemies.md) passed PIE after packaging. The L_0-2 Typewriter also passed PIE after packaging. L_0-3, L_1-0 and L_1-1 passed the [jam firing lane checks](Features/enemies.md) after packaging. Next design distinct layouts for L_1-2 through L_1-5 with their own encounters in order, starting with L_1-2. L_0-0 has no enemies. Keep the older notes below as history.

Written 2026-12-05 by Claude after merging every open branch into `main` (Taylor, 2026-12-05: "push all to main"; Taylor, 2026-12-04: "leave a note on what needs to happen next"). Each item links to the doc that owns it. Status words follow [TESTING.md](TESTING.md): nothing below is claimed as hand-played.

## 1. Play it by hand (most important)

Every level has passed scripted PIE checks (load, start, kills, finish), but **no one has played the merged game by hand yet**. Play the main menu, the tutorials, L_0-0 through L_1-5, the purgatory greybox maps and the boss test, and note anything that feels off: movement, card pickups, enemy pressure, clue spots, finish line, restart speed.

## 2. Decisions for Taylor

- **Rank target times** (S/A/B/C) are guesses where set and missing on the older levels. Set real ones after hand runs ([Features/leaderboard.md](Features/leaderboard.md)).
- **Steam App ID.** `Config/DefaultEngine.ini` still uses the test ID `SteamDevAppId=480`. Replace it with the real ID and create the leaderboards in Steamworks as listed in [Features/leaderboard.md](Features/leaderboard.md).
- **Weapons:** what the Tommy gun's right click does, and whether the revolver keeps 6 shots ([Features/weapon-cards.md](Features/weapon-cards.md)).
- **Menu splatter:** pick the hover splatter version ([Features/menus.md](Features/menus.md)).
- **Ink look:** Taylor asked (2026-12-05) for mostly white and black with only thin gray line-like shadows, plus a blotchy toon ink-spatter vignette. Not done yet; make it as a copy beside `M_BNW_Cel`, which stays ([BW_CEL_POSTPROCESS.md](BW_CEL_POSTPROCESS.md)).

## 3. Art and content swaps (Taylor)

- Enemy art (current flipbooks are placeholders), boss visuals, and the menu map art.
- Clue names and text are placeholder; real clue cases per level ([Features/](Features/README.md) clue and lore docs).
- **L_1-2 … L_1-5 are copies of L_0-3.** They need real layouts.
- Purgatory greybox maps (L_2-0 … L_6-0) need building art on their planes.
- Move the clue spots in L_0-1 and L_0-2 to places on the route.

## 4. Engineering follow-ups

- **Rebuild 8 greybox maps.** Commit c2784a6 fixed the Python layouts (lower void/water planes, darker fire glow, closer overview camera), but the committed `.umap`s still have the old planes, which hide the L_T-4 pit floor and the L_2-0 vault. Rerun `noir_greybox_build.py` for L_T-1..6, L_2-0 and L_5-0, then their greybox PIE tests.
- **Re-run the in-game tests on the final state.** The final merge (13b7f32) built and passed automation 18/18, but the level, run, boss, menu and standalone PIE tests and the new `Tools/Tests/noir_health_pie_test.py` were NOT RUN after the player-health change (4 hits, red hit vignette, faster strafe), which changes death in the run and boss tests. Taylor asked to stop for now (2026-12-05).
- The main folder `E:\GAMEDEV\NoirRunner` was switched to this code on 2026-12-05; its compiled binaries are from the old branch, so build (or let the editor rebuild) before opening it.
- Folder rule (Taylor, 2026-12-05): work only in `E:\GAMEDEV\NoirRunner`, never extra worktrees or folders in `E:\GAMEDEV`.
- Enemy behaviour: enemies should move and pressure the player, not stand still (purgatory thread notes).
- Bosses: visual fixes after a hand play of The Coroner.
- Level complete screen: show best time and rank from `UNoirLeaderboardSubsystem`.
- `EditorStartupMap` is still `L_prototype`, and `L_prototype` is not migrated to the C++ game mode. Switch or remove it.
- Run a fresh **packaged Win64 build** of the merged game (last packaged PASS was before the C++ systems landed; see [UPGRADE_5_8.md](UPGRADE_5_8.md)).
- Once every level is verified on the C++ systems, remove the old Blueprint systems (`CBP_Player`, Blueprint timer/enemy count, `BP_TutorialSlide`) after checking references.
- The Unreal MCP connection (port 8002) and the AllToolsets Python toolsets still don't start in the editor ([MCP_SETUP.md](MCP_SETUP.md)).

## 5. Rules that still hold

- Every Unreal run on Taylor's PC uses `-nosound` (Taylor, 2026-12-05).
- Gameplay tests come with screenshots ([TESTING.md](TESTING.md)).
- Never touch `C:\GAMEDEV\RavenskeepUE` from Noir Runner work.
