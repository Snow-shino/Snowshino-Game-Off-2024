# B&W cel post process (`M_BNW_Cel`)

Every level's unbound PostProcessVolume runs two blendables, both after tonemapping, in this order:

1. `M-Outlinetest` (Sobel outline; skips pixels whose CustomStencil > its `test` param)
2. `MI_BNW_Cel` (instance of `M_BNW_Cel`), which replaced `M_BNW`. `L_prototype` also keeps `MS_ToonShader` and `M_Posterize` at weight 0.

`M_BNW` (the old pass, left as it was) passed any pixel with CustomStencil > 0 through in color and desaturated everything else.

`M_BNW_Cel` is a copy of `M_BNW` with a new graph: one Custom node fed by PostProcessInput0, BaseColor and CustomStencil.

- **World:** luminance → contrast/brightness → `Bands` hard steps between `ShadowColor` and `HighlightColor` (`CelAmount` 0 = smooth gray).
- **Exempt objects:** CustomStencil in [`Exempt Stencil Min`, `Exempt Stencil Max`] (1..2) show their true color, unlit: `max(pow(BaseColor, BaseColorGamma) * BaseColorBoost, scene)`. GBuffer BaseColor ignores scene lighting, so lit sprites read flat. Taking the max with the lit scene keeps Unlit and emissive objects, which write no BaseColor, at their own color. `UnlitAmount` 0 = lit scene color, as in `M_BNW`.

Tune the look in `MI_BNW_Cel`.

## Stencil values

| Stencil | Who |
|---|---|
| 1 | `CBP_Enemy` (`FB_Idlef` and `Sprite0`), `BP_Clues`, `BP_EnemyBullet`, old player arms `CBP_Player`; C++ `ANoirEnemy`, `ANoirEnemyProjectile`, `ANoirClue`, `ANoirFinishLine` |
| 2 | weapon card pickups `PBP_PickupAbility`, `PBP_PickupAbilityTUT`, `BP_CardPickup`, C++ `ANoirCardPickup` (added 2026-12-05 after Taylor saw grey cards in tests); new player hands `BP_NoirPlayer` (C++ `ANoirCharacter`); `ANoirTutorialTrigger` |

To exempt something new, turn on Render CustomDepth Pass and set CustomDepth Stencil Value to 1 or 2 on its visible mesh or sprite component. The project needs `r.CustomDepth=3` (custom depth with stencil), which is already set.

The new player's hands are exempt since 2026-12-05 (stencil 2).
