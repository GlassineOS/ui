# Handwriting fonts for outside entries

Proposed fonts for showing the words of entries the planner didn't write (planner spec 002 FR-016:
a handwriting font, the fallback until the handwriting generator ships). Each is copied byte for byte
from google/fonts at commit `0b58fb370093f9a9f4ff785d94405710b79de67c` (the commit `tools/fetch-fonts`
pins for Interleaf's fonts), with its licence beside it. All are under the SIL Open Font License 1.1
and none names a Reserved Font Name. The final set is the user's choice.

| Font | Folder in google/fonts | Copyright | File | sha256 |
|---|---|---|---|---|
| Patrick Hand | `ofl/patrickhand/` | (c) 2010-2012 Patrick Wagesreiter | `PatrickHand-Regular.ttf` | `0f173b3e6cb6d1af25babf7f0057c5ac4ee11f9992b0469bb817e967ef4ad0fc` |
| | | | `PatrickHand-OFL.txt` | `377f4f9c19e935228552478eb68cc2ed82910988a60ba60e2ac73b09f32d02d1` |
| Mali | `ofl/mali/` | 2018 The Mali Project Authors (Cadson Demak) | `Mali-Regular.ttf` | `e3212f0f9be130743d32a4f174b7d79628daa5db0d72ca4c63c799ae465597bb` |
| | | | `Mali-OFL.txt` | `bc1175730d609233043cde47e48f69831f012e85537c5ec1a2cf4836757c1540` |
| Itim | `ofl/itim/` | (c) 2015 Cadson Demak, (c) 2014 Pablo Impallari | `Itim-Regular.ttf` | `9164d7eb92ca717b53b07193e3445c96782222d24215151b8d2851b576b17645` |
| | | | `Itim-OFL.txt` | `1f00d1f970b4ea469b6936e599b599bb217edaab792e586658ef2e71cf438685` |
| Architects Daughter | `ofl/architectsdaughter/` | (c) 2010 Kimberly Geswein | `ArchitectsDaughter-Regular.ttf` | `6159718a08898e34bc1cb7354086141a5f9a70b73e54dbec27ead0d59a697359` |
| | | | `ArchitectsDaughter-OFL.txt` | `0e441ae9f18ad0c294cc5b6ae3974c2db1614cab220598578b1b58c4cc334485` |

Left out: Short Stack, Delius and Gochi Hand (each reserves its name, so a cut-down copy would need
renaming), Comic Neue (already Interleaf's fallback for the person's hand).
