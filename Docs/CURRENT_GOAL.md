# Current goal: the new player in a real level

Set by Taylor on 2026-12-03 ([AGENTS.md](../AGENTS.md#current-design-priority)). Tick a box only with recorded evidence (PASS + where the evidence is, with screenshots for gameplay). Unticked means not done or not verified.

## Player

- [x] C++ player builds; automation tests pass — 2026-12-03, [PLAYER_CONTROLLER.md](PLAYER_CONTROLLER.md#status)
- [x] Scripted PIE in `L_MoveTest`: movement, slope jump, cards, burn — 16/16 PASS 2026-12-03, screenshots `Saved/ClaudeTransfer/screens/`
- [ ] Hands-on feel test with mouse and keyboard (Taylor)
- [x] New player's attacks kill enemies: `CBP_Enemy` is replaced by the C++ `BP_NoirEnemy` in every game level; the revolver killed every enemy in all 10 levels, scripted PIE 2026-12-05 ([Features/levels.md](Features/levels.md))
- [ ] Taylor's `HotHands` burn flipbook in place

## Game flow with the new player

- [x] Game mode, clues and finish line work with `BP_NoirPlayer`: replaced by the C++ `NoirGameMode`, `BP_NoirClue`, `BP_NoirFinishLine` in every game level; no level references `CBP_Player` / `GM_Runner` (2026-12-05, [GAME_SYSTEMS.md](GAME_SYSTEMS.md))
- [x] HUD shows the card and ammo from `UNoirCardComponent` (`UNoirHUDWidget`, e.g. "Revolver 9"; run-flow screenshots 2026-12-05)
- [x] Real levels switched to `BP_NoirPlayer` and run start → finish: all 10, scripted PIE with teleports, 10/10 each, 2026-12-05 ([Features/levels.md](Features/levels.md)). Not yet played by hand.

## Ship

- [ ] Package and launch the merged Win64 game. The previous GameFeatureData blocker was fixed on 2026-12-04.
- [x] `L_MainMenu` opens the first tutorial `L_T-1` through Play. Standalone PASS 2/2, 2026-12-31 ([TESTING.md](TESTING.md)).
- [ ] Leaderboard service checked
- [x] UE 5.8 upgrade merged into main.
