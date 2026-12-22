# Export as a standalone Source model

`mmdhl_export_source_model` turns an imported character into an ordinary Source model that loads in
Garry's Mod **without this addon or its native modules**, the way the offline
[Simple Character Model Importer](https://github.com/SheepyLord/Gmod-Simple-Character-Model-Importer)
does. It reuses the hot loader's import (PMX/PMD, VRM, FBX/glTF/DAE), bone assignment and fit, then writes
the model's real mesh into the MDL instead of the empty carrier.

## Use

1. Import the character (PMX/PMD, VRM, FBX, glTF/GLB, DAE) and spawn it.
2. As the game's host, look at it and run `mmdhl_export_source_model [name] [female|male]`
   (an asset id may come first). `female` (default) or `male` picks the animation set.
3. Restart the game. `garrysmod/addons/mmd_export_<name>_<id6>/` holds the addon: a ragdoll, a
   playermodel with first-person hands, and a friendly and an enemy NPC ("Exported characters").

To publish: add a 512x512 JPG icon, then `gmad create -folder <addon folder>` and
`gmpublish create -addon <file>.gma -icon <icon>.jpg`.

## Materials

Own folder `materials/mmd_export/<name>/`. The hot loader's VMT recipe without `$vertexcolor`;
parts that are mostly partial alpha, or faded by the model, use `$translucent`, others `$alphatest`.
The three shared `materials/mmdhl/scmi/*.vtf` textures are included.

## Limits

- Skinned to the 56 ValveBiped bones: no jiggle for hair or skirts, no facial flexes.
- 128 materials at most; 65535 vertices per material bodygroup.
- Fitting and writing runs on the server thread, so the game pauses while it works.
- Many models forbid redistribution. Check their terms before sharing.

## Code

`planBodyGeometry`/`writeBodyGeometry` (`rig_geometry.cpp`), `native/source_export.cpp`
`exportSourceAddon`, `ExportSourceModel` (`module.cpp`, server), `addon/lua/mmdhl/source_export.lua`.
Default carriers are unchanged.
