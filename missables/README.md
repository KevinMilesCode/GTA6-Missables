# Missables v1.0

A PengVIn story-mode mod for GTA VI 1.0.2.1, ABI 1.10. The launcher and mod log show version 1.0.0. The launcher entry starts disabled. Use a spare story slot. The game can save the resulting progress.

## 1010 and the Cheetah

1. In PengVIn’s mod settings or **Pause → PengVIn → Mods → Missables**, switch on **1010 next load**. Load the intended Chapter 3 story. The setting applies to the next story loaded and switches itself off. Save any unrelated progress you want to keep before reloading.
2. Wait for free roam. The mod checks the existing collab announcement during loading. If unopened, it marks that one post delivered and read by Lucia. The game creates the five clues and the hunt. The mod records missing photos only once it can see the hunt objectives.
3. When the mod reports **Southside Storage objective active**, go to the shutter behind Slator Towing. Walk up to the small keypad beside the door and enter **1010**. Opening the garage and claiming the Cheetah are yours to do.

If the collab has already started, use **1010 · Southside Storage** in free roam without reloading. It also checks whether the garage step is already active. Repeating it leaves existing photos, posts and completed objectives alone. It never writes a keypad code, ownership, money or quest outcome.

An early story, an unrecognized post table or a closed competition stops the shortcut. No announcement is inserted or removed. The mod leaves the game's actual feed visible. A missing or partially registered event can require a reload. The post and objective layouts are specific to this game build and PengVIn memory layout. A different layout can disable the shortcut.

## Other actions

Select one action, then resume play. Each checks its item group before recording missing finds. Loading another story or disabling the mod interrupts pending scans.

| Action | Next step |
| --- | --- |
| Finish AHOL scans | Wait for the Diablo Roofing message after 112 scans. Walk up to the middle of the shutter and use **Open**. The game also initiates a $25,000 payment. |
| No Flusher · Thrax clues | From Chapter 3, skip the 15 tags. Follow the group chat, wait for the HQ invitation and check the note by its keypad. Investigation, theft and registration remain playable. |
| Check Vanessa’s keypad | Read-only. If the laptop and garage objectives match, go to Del Rio Boulevard and enter 92665. This check cannot restore a missed laptop visit. |
| The Vault Radio | Count three venue posters, then check the station list. |
| The Sniper of La Perle | Count four posters, then check Unique Playlists. |

**Jason hair**, **Lucia hair** and **Lucia makeup** optionally allow selected magazine styles through script visibility and availability checks. The switches start off. Reopen the shop to compare. The shop handles prices and purchases. In-store availability and liveries remain unverified.

## Verification

Version 1.0 keeps the gameplay code tested in 0.2.0. The following results come from those in-game tests on disposable saves.

On a disposable Chapter 3 copy, the garage objective stayed active until the player walked up and used the keypad. The game then marked the garage objective complete. In a separate run, pressing the button twice with the garage active left it active. A story with the closing post kept its original progress.

The final build ran on a fresh Chapter 3 copy without test movement or clock controls. Starting from an unread post and no photos, the game displayed **1010 Murals Complete** and activated the Southside Storage objective. The one-time switch turned itself off. Later chapters and reopening the post from the phone after completion remain untested.

Other Chapter 3 checks used separate story copies.

- **No Flusher** reached 15/15. The game displayed **No Flusher Tags Complete**, Cal discussed Node in WhatUp and the group welcomed both characters. The separate HQ invitation, keypad and mansion remain unverified even after advancing the lab clock.
- **Vanessa** had an **Enter Code** prompt below the purple bow on a save with her laptop already solved. The keypad check distinguished that state from a used keypad on another save.
- **AHOL** reached 112/112, showed a pending $25,000 payment and presented **Open** at the closed Diablo Roofing shutter. Notifications were still displaying earlier counts. The test stopped before opening the shutter.

For a comparison, use an isolated story copy and record the initial state, run a single action, then repeat it. Check the actual phone message, objective or door prompt before claiming a vehicle. A scan count alone is insufficient.

## Build

Run `bash src/build.sh test` from the mod directory with Bash and G++ supporting C++17. The script builds `libmissables.so` and runs a simulated host. Lab movement and clock controls are excluded from the mod.
