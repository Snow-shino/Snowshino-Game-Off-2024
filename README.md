# Noir Runner

A noir detective speedrun FPS, made for **GitHub Game Off 2024** by Snowshino. Play it on itch: [snowshino.itch.io/noir-runner](https://snowshino.itch.io/noir-runner).

Race the clock through timed levels: take down enemies, collect the clues, reach the finish line and post your time to the leaderboard. Fight with fists, brass knuckles, a switchblade, a revolver or a Tommy gun, drawn as hand-drawn 2D arms over a toon, posterized, outlined world.

## Project

- **Engine:** Unreal Engine **5.8** (upgraded from 5.4 on 2026-12-03, branch `upgrade-5.8`). Blueprints plus one C++ module (`Source/GameOff24`, the new player; needs Visual Studio to build).
- **Open:** `GameOff24.uproject`.
- **Plugins:** PaperZD (Fab, must be installed in the engine), ActorPalette (ships with the engine), Unreal MCP (`ModelContextProtocol`, `AllToolsets`) for AI-agent editor access.
- **Levels:** `Content/Levels/Ch0` (tutorial, L_0-0 … L_0-3) and `Content/Levels/Ch1` (L_1-0 … L_1-5).
- **Source art:** `AssetArtwork/` (Affinity Designer files and PNGs, not imported).

## Docs

- [AGENTS.md](AGENTS.md): rules for AI agents working on the project ([CLAUDE.md](CLAUDE.md) for Claude).
- [Docs/PLAYER_CONTROLLER.md](Docs/PLAYER_CONTROLLER.md): the new C++ player (movement, weapon cards, burn-away).
- [Docs/README.md](Docs/README.md): index of every doc: testing, architecture, feature pillars, Unreal MCP setup and the 5.8 upgrade notes.
