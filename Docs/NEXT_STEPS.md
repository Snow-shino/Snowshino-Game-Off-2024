# Noir Runner: next steps

Written 2026-12-05 by Claude after merging every open branch into `main` (Taylor, 2026-12-05: "push all to main"; Taylor, 2026-12-04: "leave a note on what needs to happen next"). Each item links to the doc that owns it. Status words follow [TESTING.md](TESTING.md): nothing below is claimed as hand-played.

## 1. Play it by hand (most important)

Every level has passed scripted PIE checks (load, start, kills, finish), but **no one has played the merged game by hand yet**. Play the main menu, the tutorials, L_0-0 through L_1-5, the purgatory greybox maps and the boss test, and note anything that feels off: movement, card pickups, enemy pressure, clue spots, finish line, restart speed.

## 2. Decisions for Taylor

- **Rank target times** (S/A/B/C) are guesses where set and missing on the older levels. Set real ones after hand runs ([Features/leaderboard.md](Features/leaderboard.md)).
- **Steam App ID.** `Config/DefaultEngine.ini` still uses the test ID `SteamDevAppId=480`. Replace it with the real ID and create the leaderboards in Steamworks as listed in [Features/leaderboard.md](Features/leaderboard.md).
- **Weapons:** what the Tommy gun's right click does, and whether the revolver keeps 6 shots ([Features/weapon-cards.md](Features/weapon-cards.md)).
- **Menu splatter:** keep the approved hover splatter and current buttons (Taylor, 2026-12-31) ([Features/menus.md](Features/menus.md)).
- **Ink look:** Taylor asked (2026-12-05) for mostly white and black with only thin gray line-like shadows, plus a blotchy toon ink-spatter vignette. Not done yet; make it as a copy beside `M_BNW_Cel`, which stays ([BW_CEL_POSTPROCESS.md](BW_CEL_POSTPROCESS.md)).

## 3. Art and content swaps (Taylor)

- Enemy art (current flipbooks are placeholders), boss visuals, and the menu map art.
- Clue names and text are placeholder; real clue cases per level ([Features/](Features/README.md) clue and lore docs).
- **L_1-2 … L_1-5 are copies of L_0-3.** They need real layouts.
- Purgatory greybox maps (L_2-0 … L_6-0) need building art on their planes.
- Move the clue spots in L_0-1 and L_0-2 to places on the route.

## 4. Engineering follow-ups

- **2026-12-31 (Astra):** eight rebuilt maps, all 21 configured levels and the merged gameplay suite passed scripted checks. See [TESTING.md](TESTING.md) for failures, fixes and screenshots. Next is hand play, then the ink copy and a fresh package.
- Folder rule (Taylor, 2026-12-05): work only in `E:\GAMEDEV\NoirRunner`, never extra worktrees or folders in `E:\GAMEDEV`.
- Enemy behaviour: enemies should move and pressure the player, not stand still (purgatory thread notes).
- Bosses: visual fixes after a hand play of The Coroner.
- Level complete screen: show best time and rank from `UNoirLeaderboardSubsystem`.
- `EditorStartupMap` is still `L_prototype`, and `L_prototype` is not migrated to the C++ game mode. Switch or remove it.
- Run a fresh **packaged Win64 build** of the merged game (last packaged PASS was before the C++ systems landed; see [UPGRADE_5_8.md](UPGRADE_5_8.md)).
- Once every level is verified on the C++ systems, remove the old Blueprint systems (`CBP_Player`, Blueprint timer/enemy count, `BP_TutorialSlide`) after checking references.
- Unreal MCP answered a read-only list_toolsets call during PIE on port 8002 ([MCP_SETUP.md](MCP_SETUP.md)).

## 5. Rules that still hold

- Every Unreal run on Taylor's PC uses `-nosound` (Taylor, 2026-12-05).
- Gameplay tests come with screenshots ([TESTING.md](TESTING.md)).
- Never touch `C:\GAMEDEV\RavenskeepUE` from Noir Runner work.
