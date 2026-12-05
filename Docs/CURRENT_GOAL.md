# Current goal: the new player in a real level

Set by Taylor on 2026-12-03 ([AGENTS.md](../AGENTS.md#current-design-priority)). Tick a box only with recorded evidence (PASS + where the evidence is, with screenshots for gameplay). Unticked means not done or not verified.

## Player

- [x] C++ player builds; automation tests pass — 2026-12-03, [PLAYER_CONTROLLER.md](PLAYER_CONTROLLER.md#status)
- [x] Scripted PIE in `L_MoveTest`: movement, slope jump, cards, burn — 16/16 PASS 2026-12-03, screenshots `Saved/ClaudeTransfer/screens/`
- [ ] Hands-on feel test with mouse and keyboard (Taylor)
- [ ] New player's attacks damage and kill `CBP_Enemy`
- [ ] Taylor's `HotHands` burn flipbook in place

## Game flow with the new player

- [ ] `GM_Runner`, `BP_Clues`, finish line work with `BP_NoirPlayer` (no `CBP_Player` casts left)
- [ ] HUD shows cards and ammo from `UNoirCardComponent`
- [ ] First real level switched to `BP_NoirPlayer` and played start → finish

## Ship

- [ ] Packaged Win64 build (fails today on `GameFeatureData`, see [TESTING.md](TESTING.md#known-issues))
- [ ] Main-menu map as `GameDefaultMap`
- [ ] Leaderboard service checked
- [ ] `upgrade-5.8` merged into `main` (Taylor)
