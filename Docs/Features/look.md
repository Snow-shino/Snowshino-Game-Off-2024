# Look: noir post-process, materials, effects

## Status and evidence
Existing. Renders in 5.8 (2026-12-03 smoke-test screenshots). No visual comparison with the 5.4 build has been made.

## Owner and contract
- Post-process chain in `/Game/Mats/`: `PostProcess-Settings`, `MS_ToonShader`, `M_Posterize` (+ `_Inst`), `M-KuwaharaFilter` / `MI-KuwaharaFilter`, `M-Outline` / `MI-Outline`, `M_BNW`.
- Card burn: `/Game/Mats/Burn/M_SpriteBurn` (`Burn`, `EdgeColor`, `EdgeIntensity`, `EdgeWidth`, `NoiseScale`).
- Effects: `/Game/Niagra/NS_BulletBurst`, `NS_GroundSlam`.
- Hands and pickups are Taylor's hand-drawn Paper2D sprites/flipbooks (`/Game/assets/arms/`) animated with PaperZD.

## Required validation
1280×720 PIE screenshots before/after any change; check outline, posterize and that the 2D hands stay readable. Compare with Taylor's reference.

## Log
### 2026-12-04: pillar created (Claude)

## Environment art direction

Taylor, 2027-01-01. Keep the simplicity of Neon White in a stylized, flooded 1930s city in purgatory. The world should read at sprint speed. [Four first-person concept paintings in Drive](https://drive.google.com/file/d/1UbTlU8TsxXiPCVbWb8CB0DQx1rOh-a7C/view). These are proposals for composition. The saved maps and encounter placements remain unchanged.

Taylor, 2027-01-01, lighting feedback. The four compositions are close. Use Neon Graveyard (lower right) as the mood reference across the city. Keep the bold silhouettes and reduce the area of bright white on screen for player comfort.

### Lighting approach to test

Let the sky, water and undersides of structures carry large dark shapes. Use softer paper tones on broad lit surfaces and save pure white for small focal points and landing edges. Preserve crisp ink shadows and separation around enemies. Each district can have its own hour of the day.

For First Night, try a dusk sky, a pier mostly in railway shadow and a luminous clock face reflected in broken streaks on black water. Check the first turn at speed and replay it several times on a large display. Look for glare from the sky and reflections, abrupt brightness changes under the tracks and any landing that disappears into shadow. Comfort still needs player feedback.

### What to draw

- Start with the view through the player's camera. Give each stretch one recognizable destination. Use repeated pillars, roof edges and reflections to point toward it. Leave clear sky or a blank facade behind enemies. The player should see the next landing before takeoff.
- Build large, simple Art Deco forms with flat surfaces. Spend geometry on silhouettes, traversable edges and openings. Taylor can draw distant buildings, signs and ornament on planes. Keep seams and decorative trim off running surfaces.
- Use paper tones and solid ink black. Reserve gray for thin shadow accents and separating distant silhouettes. Keep cloud edges expressive, water reflections broken and distant windows sparse. Reflections should never suggest another landing.
- Preserve Taylor's colored sprite arms, cards, enemies and clues. The red figures on the board indicate target placement. Keep the existing color art. Use the ground slam's graphic burst, spatter and ripple as the effects reference. Keep projectiles visible across both light and dark. Let the edges carry the ink vignette.
- Give the city a jazz-noir pulse. Rain on water, an elevated train overhead and uncanny distant echoes can establish place between fights. Leave attacks and pickups audible.

### Lessons from the five references

| Reference | Research takeaway | Apply in Noir Runner |
| --- | --- | --- |
| [Neon White, building Smackdown](https://gameinformer.com/feature/2022/11/16/how-a-neon-white-level-is-made) | The team cut cards and enemy setups that suggested the wrong action. | Show where the next ability pays off when the player picks up the card. Remove misleading cues before adding instructions. |
| [Bloodthief, developer diary at 5m17s](https://www.youtube.com/watch?v=4WMusTf6m40&t=317s) | Treat a level like a skatepark where players invent lines. | Shape skylights into ramps, leave walls uninterrupted and let a window or rail offer a faster exit. Preserve speed on landing. |
| [MadWorld, PlatinumGames art notes](https://www.platinumgames.com/official-blog/article/997) | Two-tone rendering can hide paths and enemies. Contrast needs deliberate placement. | Check targets against both sides of each shadow boundary. Simplify the background if a silhouette disappears. |
| [DUSK, level analysis](https://www.pcgamer.com/dusks-incredible-fps-levels-continue-where-quake-left-off/) | Recognizable objects make directions easy to remember. | A player should be able to describe the route using places like the ferry, the water tank and the badge. |
| [ULTRAKILL, developer interview](https://80.lv/articles/ultrakill-devs-on-the-game-s-mechanics-npc-ai-and-early-access-experience) | Clean room geometry supports quick decisions at speed. | Keep dodge lanes and exits visible through combat. Push intricate details above or beside the action. |

### Reading the concept board

| Panel | First-person composition | Movement check |
| --- | --- | --- |
| Upper left, First Night | A white waterfront pier curves toward a municipal clock tower. A ferry balances the receding railway columns. Black water reflects the skyline. | Movement only. Follow the bend without braking or a tutorial interruption. Keep the tower in view. |
| Upper right, Six Bullets | A single sloping skylight points across a roof gap. A water tank and fire escape frame the gunman. | See the target and landing together. Keep the tank legs clear of the aiming line. |
| Lower left, Roll Call | Tall windows stripe the precinct floor with shadow. The winged badge crowns the main stair. | Give the steps smooth collision. Both routes should pass readable clues without a stop or a blind reversal. |
| Lower right, Neon Graveyard | A white causeway curves over the void toward a grieving angel eclipsing the moon. Floating graves sit outside the route. | Reveal the far edge through the turn. Keep the broken halo distinct from the exit and any pickup cues. |

### First prototype review

Start with First Night. Sketch the main line and shortcut overhead, then match the upper-left painting at player height using a small kit of pier spans, columns, rail deck and stepped tower pieces. Compare the approach, bend and arrival at the gameplay field of view before expanding to other levels. Check the route without HUD or arrows, then with hands and cards. Capture first-run and fast-run evidence separately. Hand play decides whether momentum feels good.
