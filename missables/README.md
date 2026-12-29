# Missables player guide

[Installation](https://github.com/KevinMilesCode/GTA6-Missables#install) · [Cheetah](#cheetah) · [Blista](#blista) · [Thrax](#thrax) · [Growler](#growler) · [Radio](#radio) · [Magazine styles](#magazine-styles)

## Using the mod menu

**Enabling Missables in the launcher leaves your progress alone.** Make a separate manual save, wait for free roam and open **Pause → PengVIn → Mods → Missables**. Choose each shortcut individually.

- **Hunt buttons** run once when you resume play. For example, **The Vault Radio** counts only its three posters. To get **The Sniper of La Perle** as well, reopen the menu and select it separately.
- **1010 next load** starts off. Turn it on only when you’re ready to load the save you want to use. It switches itself off after that load.
- **Magazine styles** start off. Each switch stays on until you turn it off.
- **Check Vanessa’s keypad** only reports whether the garage is ready.

## Cheetah

The 1010 collab starts in Chapter 3. Pick the option that matches your save.

| Where you are | What to select |
| --- | --- |
| You haven’t opened the collab post | Turn on **1010 next load** in the launcher or pause menu, then load the Chapter 3 save you want to use. The switch turns itself off after that load. |
| The collab is underway | Choose **1010 · Southside Storage** in free roam. You can keep playing without a reload. |
| You’ve taken all five photos | Choose **1010 · Southside Storage** to check whether the garage objective is active. |

When you use **1010 next load**, Missables marks the opening post as read by Lucia. It stays in the feed. The game creates the clues, then Missables fills in the missing photos. The shortcut won’t reopen a closed competition.

Wait for **Southside Storage objective active**. Drive behind Slator Towing, get out and walk right up to the small keypad beside the shutter. Standing in front of the garage door can leave you out of reach.

<details>
<summary>Show the Southside Storage code</summary>

Enter **1010** at the keypad.

</details>

If the garage prompt is missing, check the collab on your phone and use **1010 · Southside Storage** again in free roam. The mural completion notification can appear before the garage is ready.

## Blista

Choose **Finish AHOL scans** to fill in the remaining artwork. There are 112 pieces, so you may still see notifications for earlier scans after the collection is complete. The game can also issue a $25,000 payment.

Watch for the Diablo Roofing message. At the garage, get out and walk up to the **middle of the shutter** for the **Open** prompt.

## Thrax

From Chapter 3, choose **No Flusher · Thrax clues** to fill in the 15 tags. Open WhatUp and follow the messages from Cal and the No Flusher group.

The message about locating Node and the invitation to HQ are separate. The shortcut covers the tags and starts the conversation. The HQ invitation and keypad remain unconfirmed. If the invitation arrives, follow its directions and inspect the note by the keypad. You’ll still need to investigate, steal the Thrax and register it.

## Growler

Choose **Check Vanessa’s keypad** to find out whether the Del Rio Boulevard garage is ready. This only checks progress. You still need to solve Vanessa’s laptop puzzle in Chapter 3, and the check can’t restore a missed visit.

If the keypad is active, walk up to the purple bow at the garage and look for **Enter Code**.

<details>
<summary>Show the Del Rio Boulevard code</summary>

Enter **92665** at the keypad.

</details>

## Radio

- **The Vault Radio** fills in three venue posters. Check your station list.
- **The Sniper of La Perle** fills in four posters. Check **Unique Playlists**.

## Magazine styles

Turn on **Jason · magazine hair**, **Lucia · magazine hair** or **Lucia · magazine makeup**, then reopen the shop. These experimental options may make additional styles available. You still pay the usual price. All three switches start off.

## If a scan stops

Loading another story or turning off Missables interrupts a scan. Return to free roam and choose the same hunt again to continue from your existing progress. To undo progress that the game has saved, load your earlier manual save.

---

[Back to Missables](https://github.com/KevinMilesCode/GTA6-Missables) · [Credits](CREDITS.md) · [Terms of use](LICENSE)

<details>
<summary>Build from source</summary>

You’ll need Bash and a C++17 compiler (G++). Run `bash missables/src/build.sh test` from the repository root. The script builds `missables/libmissables.so` and runs the host simulation. Install the library alongside `missables/mod.toml`.

</details>
