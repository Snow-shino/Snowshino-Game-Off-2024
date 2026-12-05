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
