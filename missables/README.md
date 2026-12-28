# Missables

An experimental PengVIn story-mode mod for GTA VI 1.0.2.1, ABI 1.10. In free roam, open **Pause → PengVIn → Mods → Missables**. Select one hunt and resume play. The action records missing scans in the current story and can persist on the next save. Use a spare story slot.

| Action | What it counts | What to do afterward |
| --- | --- | --- |
| 1010 mural photos | Five photos in the Grotti collab | Use with the collab active. Wait for 1010’s message, visit Southside Storage and enter 1010 yourself. The message and keypad still need confirmation in Chapter 3. |
| Finish AHOL scans | 112 pieces of street art | Look for the Diablo Roofing message and marker. The game controls its payout and garage interaction. |
| No Flusher · Thrax clues | 15 tags | Investigate the clues at the hideout. The mansion visit, theft and registration are playable steps. |
| The Vault Radio | Three poster locations | Check the station list. |
| The Sniper of La Perle | Four posters | Check Unique Playlists. |

The buttons run individually. Each action checks the group and every item before adding scans, skips existing finds, and records up to one per script tick. Disabling the mod or loading a story cancels pending work. Select the same action again to resume. The mod never writes ownership, money, mission outcomes or keypad codes.

The optional **Jason hair**, **Lucia hair** and **Lucia makeup** switches allow selected magazine styles through the game's script visibility and availability checks while enabled. They start off. Reopen the shop to compare. The mod leaves prices and purchase handling to the shop. Shop listings and purchases still need an in-store test.

## Test status

On isolated PengVIn story copies the game reported all five murals, 112 AHOL scans, 15 No Flusher tags, both playlist sets and the additional unlocked radio station. The early story copy at Southside Storage showed a closed door without a keypad prompt. The photo button does not restore an expired collab. Wait for an active collab before using it. The Diablo Roofing visit and the Thrax quest transition are unverified. Vanessa’s laptop and the livery shop need separate progression mappings.

For a repeatable comparison, load an isolated copy before the hunt, record its count, run one action, then repeat it. Check that the second run adds zero. Check the phone or site before claiming anything. A count alone cannot establish that an encounter fired.

## Build

Run `bash src/build.sh test` from the mod directory with Bash and G++ supporting C++17. The script builds `libmissables.so` and runs a simulated host. The launcher entry starts disabled.
