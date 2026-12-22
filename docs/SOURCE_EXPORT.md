# Export as a standalone Source model

`mmdhl_export_source_model` turns an imported character into an ordinary Source model that loads in
Garry's Mod **without this addon or its native modules**, the way the offline
[Simple Character Model Importer](https://github.com/SheepyLord/Gmod-Simple-Character-Model-Importer)
does. It reuses the hot loader's import (PMX/PMD, VRM, FBX/glTF/DAE), bone assignment and fit, then writes
the model's real mesh into the MDL instead of the empty carrier.

## Use

1. Import the character as usual and spawn it, or look at it.
2. In the console of the game's host (single player, or the listen-server host):

   ```
   mmdhl_export_source_model [asset id] [name] [ragdoll|player|citizen|combine]
   ```

   With no asset id the model you are looking at is exported. `name` is the file and folder name
   (ASCII, 20 characters at most). The type is the carrier role; `player`, `citizen` and `combine` add that
   type's animations.
3. The result is `garrysmod/data/mmd_hotloader/exports/source/<name>-<key8>.gma`. Copy it into
   `garrysmod/addons/` (or unpack it with `gmad.exe`). The model is
   `models/mmd_export/<name>/<name>.mdl`.

## What is in the package

| File | Content |
|---|---|
| `.mdl` `.vvd` `.dx90.vtx` | the carrier's 56 ValveBiped bones (+ eyes), hitboxes, attachments and animations, with the whole mesh: bodypart `body` (materials from the 32nd on), then one bodygroup per material (up to 31) with a visible and an empty model, so materials can be hidden |
| `.phy` | the 18 fitted collision hulls and joint limits (the ragdoll PHY the addon uses), written by the engine's own collision code |
| `materials/mmd/...` | each material's VMT and VTF (same recipe as the hot loader) |
| `materials/mmdhl/scmi/*.vtf` | the three shared SCMI textures the VMTs use, read from the addon when the export runs |

## Limits

- Skinning keeps 3 weights per vertex on the 56 carrier bones. Hair, skirt and other secondary bones are
  merged into their nearest carrier bone and do **not** jiggle: Source has no softbody simulation.
- Facial morphs are not exported (no flex animation in the VVD).
- One bodygroup may hold at most 65535 vertices (Source's limit per model); the export stops with the
  name of the material if one is larger.
- It runs in the server realm (the PHY needs the engine's VPhysics) and only for the host.
- Many MMD and VRM models forbid sharing or use in games. Exporting does not change that; check the terms.

## Code

`native/rig_geometry.cpp` `planBodyGeometry` / `writeBodyGeometry` (the arms writer's sibling),
`carrierFiles(rig, nullptr, &model)` in `native/rig.cpp`, `native/source_export.cpp` `exportSourceModel`,
`ExportSourceModel` in `native/module.cpp` (server module), `addon/lua/mmdhl/source_export.lua`.
Default carriers are unchanged: the new code runs only when a body model is passed.
