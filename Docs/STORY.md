# Story and setting

**From Taylor, 2026-12-05** (project chat):

- You are a **detective from the living world who got murdered**. The whole game is you trying to find out **who killed you**.
- You're in **purgatory, a kind of hell**. The people you fight are souls who died and went there; you kill demons.
- **Lenny**, a little demon, helps you.
- Along the way you **solve local murders among the dead**: each level is one of those cases ([Features/cases.md](Features/cases.md)).

## How the cases carry the main mystery (Claude's placeholder, 2026-12-05; Taylor to change freely)

Each level's case is a murder in purgatory. Closing it gives the detective one piece of their own murder (the case's `ClosedLine`, shown on the complete screen). A cold case gives no piece. Placeholder thread: a matchbook from **the Ember Room** (a club, alive and in hell), a torch singer who sang the night you died, a box of your own cigars bought in your name. Chapter 1 is the Ember Room crowd.

## The detective's office (Taylor, 2026-12-31)

The detective remembers going to the Ember Room to meet someone they trusted. They remember the song, the smoke and their order. The face across the table is missing.

Between cases, return to the detective's office in hell. While the next level loads, Lenny slides a fresh file across the desk. After the first case, the detective sees their name in the doorman's ledger beside the word "early." Lenny slips the ledger into a drawer before the detective can read the rest of the page.

Lenny appears beside the dialogue box and gives a little wiggle as he talks. His portrait is `/Game/assets/gui/lenny` (`Content/assets/gui/lenny.uasset`). Older case text calls him "the imp."

This is the approved story direction. The office transition and talking animation are planned. The existing `UNoirScreenWipeWidget` handles the menu-to-level swipe.
