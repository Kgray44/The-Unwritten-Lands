# Windward fittings · catalogue 1

## Inputs

Use Core's UE 5.9 High template and the current Git LFS assets. All asset paths below are relative to `Content/UnwrittenLands/Characters`. Use the original [Wren](../E01/Wren.md) portrait and [CC0 graphical sources and attribution](../E01/Portrait.md). Keep the local Quinn skeleton and bindings outside Git. See [Hill](../E01/Wanderer.md) and [Ridge](../E01/Ridge.md) for the local binding procedure and fit history.

For an authorized second checkout with the template installed, use `Tools/LocalOutfit.py`'s `install(source, target)` with resolved project roots. It validates both bindings before writing, declines redirected or changed files and creates only missing copies. Do not replace a hand edit. Run `python -B Source/UnwrittenLands/Identity/Tests/CheckFittings.py` from the project root. The checks contain exact SHA-256 pins for ten project dependencies and import the two approved binding hashes. They check that both private bindings are untracked. They do not certify a cook.

## Fit family and append-only identifiers

Catalogue 1 uses the Windward Wren portrait, the game's existing template rig and the original walking capsule. The numbers below are stable pairs of slot and item. Never reorder or repurpose them. A new rig family or wider identifiers require another codec and an explicit reader for the old one.

| Slot | Items in ID order from 0 | Fit, coverage and response |
| --- | --- | --- |
| 0 skin, 1 iris, 2 hair | 7 complexions, 6 irises, 6 hair pigments | Linear swatches in `ExplorerIdentity.cpp`, applied through `FExplorerAppearance` and the existing portrait material. Hair retains the existing clumping and wet response. |
| 3 tips, 4 face | Natural, trimmed, long · Classic, narrow, broad | Tips use 0.45, −1 and 2 cm. Portrait local Y scales by 1, 0.935 or 1.075. Keep the parent bone, origin, rotation and original scale on X and Z. |
| 5 outer | Ridge tunic, base jacket | `Tailor/SK_RidgeTunic`, Hill cloth, leader pose and existing LOD-dependent tunic contact. The tunic includes its belt and leg layer. Turning it off reveals the covered base. |
| 6 feet | Hill boots, base shoes, black leather | `Tailor/SK_HillBoots`, leader pose and Welt leather. ID 2 changes Oxhide and Buffed leather. The same heel samples and left/right waterline remain active. |
| 7 cloak | Juniper, off, madder, indigo, ochre | The existing mantle uses neck and shoulder pose, tunic separation, wind, gravity, wetness and contact. Change the two Salt wool dyes together. The existing procedural section culls at 49 m. |
| 8 hat | Off, Ferry felt, Sounder | Original spun patterns attached to Portrait. Wide pinched crown or closer rolled brim. One rigid section with 931 vertices and 1,728 triangles. No collision or navigation. Default cull 38 m. Darkens up to 47% from the existing hair wetness, quantized to 64 intervals. |
| 9 eyebrows | Natural, fine, full | Preserve the authored material density and half-width at reset. Fine uses 0.59 and 0.204 cm. Full uses 1.0 and 0.402 cm. The existing material still animates the brow. |
| 10 backpack | Off, trail pack | Original SM_TrailPack and M_TrailCanvas, default spine_03 mount with 60 m cull distance. Embodiment mounts the pack, fits the cloak to it, keeps the existing strap response and uses the current fabric wetness. No inventory slots or mechanical bonuses. |

The base surface uses `M_WandererBase`. The wardrobe's existing Cover call controls both ordinary and near-body masks. The skin followers use their authored bounds and engine LOD selection. The two hats share `M_SaltWool` with a private material instance, one fixed topology and no additional solver. Like the portrait, they retain a hidden shadow in first person. Check actual fit in all views before admitting another rig. Hair, cape and body physics remain in Embodiment. These are cosmetic choices with no gameplay stats.

## Recovery and privacy

A 32-bit selection carries the version in bits 27–31 and eleven item IDs. Seven take three bits each. The outer layer uses bit 15, brows use bits 16–17, boots use bits 18–19 and the pack uses bit 20. All earlier selections retain their numeric values. The stock all-zero items have a nonzero version. A bare zero means no previous look. The profile holds a local GUID, active selection, optional previous look, up to six clothing-only records and a CRC over the canonical text. No seed, notes, player name or raw asset paths. The CRC detects accidents and provides no authentication.

The local file lives beside Wayfinder preferences in the active player directory. No file is created by just opening the book. Unknown versions, malformed records, duplicate names or bad checksums fail closed. Apply checks the last text before writing, verifies a temporary record, then uses a same-directory replacement on Windows. Simultaneous writers to one profile are unsupported. Missing local wardrobe prerequisites leave Core's original walker or existing fallback outfit and skip editing. The profile survives. The new component has no per-frame network stream. Only submitted selections use a world GUID and packed ID. The authority checks the current owner, current world, readiness and allowlist, delegates the fitting to Attire and carries additional trim in 16 bits. Names, draft and personal identifier stay local.
