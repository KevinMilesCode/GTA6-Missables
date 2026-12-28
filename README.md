# Missables

Native C++17 PengVIn mod for GTA VI story build 1.0.2.1. Disabled by default.
The ABI 1.10 header comes from KevinMilesCode/GTA6-Suppressor-Alerts.
Build with `bash missables/src/build.sh`. No automatic install or game connection.

## Current draft

PengVIn → Mods → Missables has one experimental radio action. The Vault request
runs once on a script tick. A successful dispatch does not verify an unlock.
The station ID, persistence and behavior during save changes need in-game verification.
No build or tests have been run.

## Remaining controls

Each car and its garage should be restored together without overwriting an existing vehicle.
These candidate save identifiers are reference data only. They do not establish live setters.

| Reward | Model | Preset | Property |
|---|---|---|---|
| 1010 Cheetah | 0d4e5f4d | 757c3544 | 6a1e2fa5 |
| AHOL Blista | 3dee5eda | 7bc324cb | 242f09fb |
| Vanessa's Growler | 4dc079d7 | 2d44696c | 03a8c82a |
| Andrew Node's Thrax (availability only) | 3e3d1f59 | 9f91b4b6 | — |

The second playlist needs its own verified identifier and unlock method.
Discoverable liveries should retain shop prices. Optional hair and makeup
controls should affect only discoverable styles. No completion flags or
garage slots are edited by this draft.
