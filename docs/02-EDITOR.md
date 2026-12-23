# Native Unreal Editor authorability
This is a hard requirement, not polish. The owner must be able to open .uproject, browse assets, edit a map or Blueprint, press Play, and package without an AI. The first project should use ordinary UE5 template conventions. Algorithm implementations in C++ or HLSL are allowed; not every algorithm is expected to be editable as a graph.

## Proposed asset organization
Content/UnwrittenLands/{Core,Characters,Cameras,Worlds/Maps,Worlds/Generation,Worlds/Biomes,Environment/Terrain,Environment/Vegetation,Environment/Rocks,Water/Materials,Water/Profiles,Atmosphere,Weather,Audio,Gameplay,Engineering,UI,Developer}. Retain template assets and redirects until safe migration. Use BP_, DA_, M_, MI_, MF_, NS_, MS_, WBP_, L_ conventions; don't create empty folders for their own sake.

## Editor-facing API
Expose appropriate UPROPERTY EditAnywhere/EditDefaultsOnly, BlueprintReadOnly or BlueprintReadWrite and BlueprintCallable/Pure functions. Use categories, units, min/max metadata, sensible defaults, tooltips and validation. Make changes visible via native actors, editable Blueprint subclasses, Data Assets, PCG and material instances. Do not expose authority-sensitive runtime mutation to untrusted clients merely to make a field editable.
Proposed assets: BP_WorldGenerator / DA_WorldProfile / DA_BiomeProfile / BP_PlayerCharacter / BP_Ocean / DA_OceanProfile / BP_Atmosphere / L_Exploration / L_DevWater. Names are suggestions; record actual names.

## Authoring workflow
- Normal level editing and placed actors always available. Provide a small editable demo map and clear default map.
- World generator preview: expose seed, world extent, ocean level, mountain amplitude, noise scales, coastline shape, moisture, material slots, species and densities. Generate/clear preview via explicit CallInEditor actions or an Editor Utility Widget. Bound preview size; no unbounded OnConstruction regeneration, no silent saves.
- Manual placement lives outside generated transient actor ownership. Keep persistent authored actors/data layers distinct. Provide selectable/inspectable preview where practical, even when runtime instancing limits individual selection.
- Native Landscape sculpt/paint: runtime procedural meshes do not support these tools automatically. Provide native heightmap export/import or bake-to-Landscape pathway for selected finite regions; use Landscape-native materials/foliage where applicable. Early version may expose generator settings and manual actor placement only; clearly disclose terrain sculpt limitations. Do not pretend a procedural mesh is a Landscape.
- Later: bake static meshes or Landscape, bake PCG placements to authored actors/instances, protected region masks, local regeneration, reusable landmark templates, deterministic authored overrides with explicit merge rules.
- Use editor transactions/undo for authored changes where supported, ask before destructive overwrite, keep authored inputs versioned; generated cache rebuild must not erase manual changes. If an owner manually edits generated assets, offer promotion to authored assets rather than losing changes.

## Visual control
Native material graphs and instances for terrain and water; named parameter groups (color, roughness, scattering, normal detail, foam, displacement); assign meshes in Data Assets or Blueprint; native Niagara, MetaSounds, UMG, animation Blueprints when used. Code supplies simulation data, not hardcoded art. Authoring UI must not require proprietary external runtime.

## Verification
Open project with editor, adjust one exposed parameter (e.g., camera distance or material tint), save and replay, revert or retain deliberately; place a test actor, regenerate preview, confirm it survives. Test clean reopen and build. Record exact Content Browser paths and a short human how-to for actual controls. Never invent assets or instructions before implementation.

## 2026-12-18 · Tangible playable progress

For visible improvements, expose actual native tunables and give a short repeatable edit/replay instruction when authorability is part of the change. Show the improvement on the ordinary map rather than only a specialized editor test scene; verify retained manual edits, native dependencies and packaged behavior separately. Do not create duplicate asset trees or external tooling simply to produce evidence. See [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md).

## 2026-12-18 · The First Expedition expansion (current scope)

New landscape generation profiles, species/habitat, modular character and clothing, construction and furnishings, equipment, engineering ports and watercraft all use editable native source/assets and actual documented tuning. Coordinate exclusive binary writers, version references and ensure authored changes survive generation. Test native reopen, user-edit/replay and clean builds with permitted dependencies; no separate custom editors or proprietary asset duplication. See [guide 43](43-EXPANSION-INTEGRATION.md).

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Expose individual component geometry, type/version, material/rating, connection/contact regions, mount/axis, solver settings and assembly templates through native editability. Preserve individual identities with efficient representations; no engine fork or monolithic opaque prefabs.

## 2026-12-21 · Project Quill

[Quill](102-QUILL.md) brings the authoring workflow into one optional native Unreal Editor panel. Keep Details, assets, Blueprint, manual placement, direct level editing and ordinary Play available without it. The owner must be able to change a real forest, preview a selected region, compare lighting from the same view, inspect cost and keep or undo the result. Full scope includes landscape and inland water, weather, PCG, cinematics and versioned world inputs.

Use the [integration contract](103-QUILL-INTEGRATION.md) for isolated previews, scoped transactions, protection of authored edits and runtime independence. Qualify the [owner journey](104-QUILL-QUALIFICATION.md) and publish actual menu paths only after verifying them. The [implementation prompt](105-QUILL-LAUNCH.md) describes the requested work.
