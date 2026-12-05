# Menus: main menu, level select, pause

## Status and evidence
Assets exist; not tested in 5.8. No level uses the main-menu game mode, so there is no menu map yet (2026-12-03).

## Owner and contract
- Main menu: `WBP_MainMenu`, game mode `GM_MM`, controller `P_MM` (`/Game/Levels/`). Level list enum `E_Levels`.
- `WBP_LevelSelect`, `WBP_Pause`, `WBP_LevelComplete`, `WBP_Intro`.
- `GameDefaultMap` and `EditorStartupMap` are `L_prototype` (`Config/DefaultEngine.ini`).

## Required validation
Screenshots of each menu at 1280×720; keyboard/mouse navigation; level select loads each level; pause → resume / restart / menu.

## Open issues
- Make a menu map using `GM_MM` and set it as `GameDefaultMap` (ask Taylor which level art to use).

## Log
### 2026-12-04: pillar created (Claude)
### 2026-12-05: C++ replacement written, not yet compiled (Claude, for Taylor's "redo all the systems in C++")
New owner classes, flow and status: [GAME_SYSTEMS.md](../GAME_SYSTEMS.md). The Blueprint system above stays until levels switch.
