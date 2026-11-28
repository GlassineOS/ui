# Handwriting fonts for outside entries

The fonts shipped for showing the words of entries the planner didn't write (planner spec 002 FR-016:
a handwriting font, the fallback until the handwriting generator ships). Each is copied byte for byte
from google/fonts at commit `0b58fb370093f9a9f4ff785d94405710b79de67c` (the commit `tools/fetch-fonts`
pins for Interleaf's fonts), with its licence beside it. All are under the SIL Open Font License 1.1
and none names a Reserved Font Name. The set is the user's choice: Patrick Hand (the default font) and Itim.

| Font | Folder in google/fonts | Copyright | File | sha256 |
|---|---|---|---|---|
| Patrick Hand | `ofl/patrickhand/` | (c) 2010-2012 Patrick Wagesreiter | `PatrickHand-Regular.ttf` | `0f173b3e6cb6d1af25babf7f0057c5ac4ee11f9992b0469bb817e967ef4ad0fc` |
| | | | `PatrickHand-OFL.txt` | `377f4f9c19e935228552478eb68cc2ed82910988a60ba60e2ac73b09f32d02d1` |
| Itim | `ofl/itim/` | (c) 2015 Cadson Demak, (c) 2014 Pablo Impallari | `Itim-Regular.ttf` | `9164d7eb92ca717b53b07193e3445c96782222d24215151b8d2851b576b17645` |
| | | | `Itim-OFL.txt` | `1f00d1f970b4ea469b6936e599b599bb217edaab792e586658ef2e71cf438685` |

Left out: Mali (too close to a typed face at agenda size), Architects Daughter (thin strokes, weak on e-ink), Short Stack, Delius and Gochi Hand (each reserves its name, so a cut-down copy would need
renaming), Comic Neue (already Interleaf's fallback for the person's hand).
