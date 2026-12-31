# Noir Runner ink and sound concepts

Taylor, 2026-12-31. The Brass Knuckles ground slam sets the standard for all effects, including bullets. The sound is jazz noir in hell. The following designs are proposals. [Slam reference](https://drive.google.com/file/d/1F64qhq6XM2BEZsF58csh2pqVWkv8iv3V/view) · [Weapon rules](weapon-cards.md) · [Audio](audio.md)

[12 visual studies](https://drive.google.com/file/d/1Mfr0K-s05nfsIFE98mdXwrw6sRWDOtTn/view) — the ricochet drawing shows a cosmetic wall impact. The round still pops on contact.

## How the ink moves

At contact, show a hard white accent inside a black silhouette. Pull the ink in the direction of force, then break it into a few drops. Let the edges dry away before the next decision. A gunshot is a pinprick. A slam gets the whole floor. Save the camera dip for heavy impacts.

Use the card's existing accent. Green belongs to the knuckles. Red, yellow and blue in the studies are provisional. Hostile rounds always have a bright core, a dark outline and a short hooked tail. Players should recognize danger even in grayscale. Never cover a safe gap with a trail.

The existing slam uses /Game/Niagra/InkSlam/M_FX_Ink and the ring, drop and splat masks. Use those shapes where they fit. Keep the color through the cel pass with CustomDepth stencil 1 or 2. Leave M_BNW_Cel intact.

## Weapons and pickups

| Action | Ink | Sound |
|---|---|---|
| Cigar idle | A thin smoke curl breaks at the tip. | A faint ember tick in quiet rooms. |
| Pickup | A short border snaps around the card and folds into the hand. | Card flick and one dry vibraphone note. |
| Burn and swap | A white edge eats through the card. Colored paper curls turn black and fall away. | A match strike, paper crackle and a short click when the next hand is ready. |
| Revolver | A white star at the barrel and a single thin slash to the actual hit. | Dry report, cylinder click, short room reflection. |
| Double jump | Two rising crescents peel off the bottom corners. Drops fall beneath the player. | Air rush with a quick upward muted brass bend. |
| Knuckle punch | Three compressed green lobes push out from the fist. A hit flattens them into a black stamp. | Leather thump with a tight floor tom on contact. |
| Ground slam | Keep the existing white flash, black splat, green rim, upright crown and three expanding rings. | A single low drum hit on landing. A reversed cymbal breath on descent, then a short distorted bass resonance and a few wet ticks. |
| Switchblade stab | A narrow triangular cut ends in a pinhole. | Steel click on extension, short cloth rip on contact. |
| Switchblade dash | Two tapered lines run straight back from the blade. Each enemy crossed gets a separate cut. | One fast brush sweep. A dry tick per strike, with the last one strongest. |
| Tommy Gun | Short broken dashes and tiny muzzle stars. When recoil lifts the player, the strokes stream opposite the motion. | Tight mechanical attack. Let the actual firing cadence supply the rhythm. |
| Tommy burst | A compact cluster of streaks ends in a single broken arc on the final shot. | One rising rattle and a sharp stop. Keep the burst provisional. |

## Bullets and demons

| Event | Ink | Sound |
|---|---|---|
| Enemy spots you | A white eye opens for a beat, then narrows. | A short breath from the enemy's position. |
| Windup | A small red mark contracts toward the muzzle. Keep the existing warning timing. | A mechanical click before the shot. Hold it long enough to locate the shooter. |
| Gunman | One round with a short teardrop tail. | One dry pop and a distinct chamber tick. |
| Strafer | A sideways brush stroke at the feet, then a normal round. | A shoe scrape moving across the stereo field. |
| Typewriter | A dotted chain of separate rounds with open space between them. | Staccato key strikes under the burst. One tail per volley. |
| Sniper | A narrow sight line snaps shut into a white point before the long dart leaves. | A thin rising reed tone, then a sharp crack. |
| Near miss | A tiny edge streak on the passing side. | A fast directional whistle only on close passes. |
| Wall impact | A flat ink star on the surface with two or three angular chips. | Stone tick or metal ping. Keep the debris cosmetic. |
| Enemy hit | A white cut opens at the contact point and closes into a black fleck. | A brief wet snap. |
| Demon death | The silhouette tears into black drops. The eye is the last thing to go out. | A breath pulled inward through a detuned brass note. |
| Player hit | Keep the red edge ink. Pulse harder on the last hit and leave the center clear. | A low heartbeat and one muffled impact. Drop the music briefly on death. |

## Movement and cases

| Event | Ink | Sound |
|---|---|---|
| Run and landing | A heel stamp on hard landings. Keep ordinary steps quiet visually. | Alternating shoe taps and a heavier landing. |
| Jump and wall jump | A short crescent at the launch surface, tipped toward the travel direction. | A shoe scuff followed by an air cut. |
| Slide and wall run | A low streak under the slide. On walls, a broken brush line follows the contact side. | A dry brush scrape that stops on release. |
| Clue and exposure | A paper corner turns. Cleared suspects lose their outline and the killer gets one sharp frame. | A paper snap, then a distinct two-note vibraphone answer on exposure. |
| Closed or cold | A clean stamp for closed. A broken stamp for cold. | A resolved chord or a clipped, sour interval. |
| Exit and rank | A white edge travels across the exit as it opens. Rank lands like a rubber stamp. | A latch release and a short brass punctuation at the result. |

## The Coroner

Use the same hostile rounds as ordinary enemies. A low volley gets a floor shadow, a high volley a clear band of empty space beneath it. Preserve the true gaps and collision heights. Give every pattern one audible entrance.

| Attack | Visual and sound |
|---|---|
| Aimed burst | A tightening sight mark and a counted series of dry taps. |
| Fan | A paper fan opens at the muzzle. One brushed snare sweep. |
| Ring | A broken circle expands at the actual firing height. A single struck rim. |
| Spiral | Separate dotted arms turn around the boss. A rotating brush sound follows the sweep. |
| Curtain | Two ink edges frame the actual gap. A low chord cuts out as the opening passes. |
| Charge | A forward ink wedge and a dragging heel before the rush. |
| Summon and revival | A seam opens under each minion. On revival, black thread stitches the silhouette together. A needle click and a short string pull. |
| Relocate | The old shape folds flat and the new one opens at the destination. A dry page turn. |
| Shield, damage and defeat | A blocked hit bounces off a white seam with a metallic clink. A damaging hit tears a stitch with a dry snap. On defeat the seams unwind into black drops and the bass falls silent. |
| Phase change | One large ink wash behind the boss. In phase two, double the drum activity and bend the brass out of tune. Keep the attack warnings distinct. |

## Music and mix

The office gets upright bass, brushed snare and a lonely muted trumpet. In the run, keep the bass moving and let the drummer leave space for gunfire. Hell comes through in breath played backward, brass that slips out of tune and reflections that arrive from the wrong side of the room. Keep the opening sound of a threat at its real position.

Lenny's little talking wiggle gets a short reed chirp at the start of a line. When he hides the ledger, let the drawer click land in silence. Leave speech and the clue cue clear of the music.

* **Priority:** imminent threats and damage first, player input next, then music and ambience. A swarm gets one warning and a short shared tail. Avoid stacking a full sound on every projectile.
* **Ownership:** keep card sounds on UNoirCardData and use UNoirCardComponent events for contact and burn timing. Use ANoirEnemy windup and shot hooks, ANoirEnemyProjectile::Pop for impacts, and UNoirBossData for boss cues. The existing hostile mesh is a sphere. The proposed art changes presentation only.
* **First test:** compare a gunman shot in L_RunTest, a Typewriter burst in the enemy-types test and a Coroner curtain in L_BossTest against the slam. At 1280×720, check that the gap, aim point and player hands remain visible. Capture each beat. Run Unreal with -nosound. Audition isolated cues outside Unreal and have Taylor judge the final mix separately.
* **Status:** concept only. Implementation, PIE and listening checks NOT RUN.
