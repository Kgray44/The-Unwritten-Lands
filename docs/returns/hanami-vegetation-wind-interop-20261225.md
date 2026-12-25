# Hanami expanded vegetation: wind and material interoperability

This is a source-only qualification design, not imported asset evidence.
The two new cherry packs have distinct advertised capabilities. At the time of
this record neither newly purchased pack had yet been located in the local
native asset inventory; actual authored material graphs and mesh hierarchies
must be inspected. Existing Yoshino, Hanami V7 and the spring-floor A/B remain
separate. No purchased assets, texture pixels or private source manifests belong
in this repository.

## Engine constraints verified in UE 5.9

The installed DynamicWind plugin's *DynamicWindProvider.cpp* defines
`DynamicWind.Mode` as a single process-level CVar. Mode 0 uses stateless
cardinal animation; mode 1 enables stateful wind drag and per-instance forces.
Changing that CVar recreates render state. It cannot safely choose one mode per
tree family. Existing Studio runs mode 0 because the existing optical measures
qualified it; do not change this in a new population trial.
`DynamicWindData.cpp::GetUniqueAnimationCount` returns directional slices
plus the resolved minimum active pool. Current Studio's
`StudioWindBudget.h` admits exactly eight cardinal poses and a conservative
half of the 22-bit packed offset address space; `ProviderFor` also enforces
the present exact source roster. A new source with a nonzero minimum pool is
not silently reset to zero or counted as compatible. First separately measure
its actual provider/pose capacity. Replace fixed roster count only in a later
authenticated allowlist backed by actual asset admissions, never an unbounded
asset count.

The plugin exposes a world subsystem's external velocity-volume and force
interfaces, including explicit speed units, transforms and generation-safe
registration handles. These belong in separate force-mode qualification; the
current mode-0 path cannot represent local per-instance force response. No
claim that sharing one global owner vector proves true terrain shelter or gust
propagation. Existing `SetStudioWind` forwards world wind to the subsystem
and existing foliage MPC. That foliage MPC direction phase came from a specific
SimpleWind graph and must not be copied into unrelated Pivot Painter shaders.

## Ultimate Cherry Blossom (skeletal)

Independently inspect native root/skin hierarchy, actual assembled parts,
actual per-material slots, DynamicWind metadata, source graph hard dependency
closure, native bone/pose count, static switches and resolved Nanite state.
Preserve authored original packages and editable authoring resources. Any
runtime graph migration strips only proven author-only links and preserves
actual native materials, bones, bind-space geometry and data.

Admit only one real flowering mesh per chosen age/state initially. Do not load
the advertised seasonal Blueprint if it creates multiple mesh components or
hard-references all seasons. Use a narrow exact selected asset manifest,
soft source identifiers for unselected seasons, and measure actual loaded
packages, GPU memory and streaming before adding any further seasonal state.
A later transition should explicitly acquire the target source, retain stable
physical instance identity and contact, and retire only after new source
readiness. No all-season concurrent default.

Native witness: actual assembled source height/crown/trunk and root contact;
multi-view fixed main viewport at source scale under ordinary HWGI/VSM with
actual shader/texture residency; calm, moderate controlled gust, reverse and
recovery. Include actual provider slots and GPU transform readback on tracked
distinct woody branches, stem/ground controls, matched shadow-independent
images and representative Lit. Report authored branch geometry and actual
root-frame differential, not wind motion inferred from a changed shadow or
leaf silhouette. Separate population performance at 2560x1600 output from
close optical qualification.

## The8 Cherry Blossom and RiverRock PP wind

First determine whether the actual authored material uses PP1, PP2 or its own
variant. For PP2, the native texture parent index, origin/extent and axis
decode must be proven from the actual graph, not filenames. Observe sampler
filter/address/color space, texture source dimensions, exact UV channel on
the mesh, data textures and active hierarchy switches. Decode each used
mesh element and its ancestors through the authored relationship; require
acyclic parent graph with actual roots, distinct woody branches, active
depth within the real shader's enabled levels, and no guessed semantic role
from hierarchy rank. PP1 or a vendor custom decoder needs its own explicit
source contract. The source-only helper validates decoded PP2 self-root data;
it is not an assumed decoder for these packs.

Preserve original PBR surface and actual opacity/normal/transmission/SSS.
For wind input, verify the actual authored WPO and normal paths, material
parameter collection or local material inputs and real unit/direction
mapping. Read the library's authored defaults, compare actual source
parameters and isolate only wind-controlled fields in derivative instances.
Calibrate direction under two opposite real owner vectors before using
parameter mapping, and use actual clock and local velocity samples from
Living Air. No copied phase from prior BlackAlder/Hornbeam experiments. If
the original graph only accepts one world MPC, qualify a coherent global
breeze first, then choose a proven per-region/local data path; never label old
global input as local shelter. Do not multiply direction, speed and strength
arbitrarily or use CPU actor rotation as substitute.

Prove actual rooted trunk and at least two woody branch motion differentials
using stable fixed close-pose capture, separate shadow-independent and Lit
witnesses; observe source mesh normals, WPO enable/cull distance and actual
surface material on each slot. Include conventional-vs-Nanite state only where
the source actually supports it. Record VSM cache invalidation, silhouette
stability and GPU cost on a bounded actual placement trial. A static tree that
does not meet wind quality can be considered separately only for an
ecologically compatible truly sheltered/specific role, not default living
canopy or misrepresented motion.

No forced conversion of PP→skeletal: conversion is a separately derived
geometry/rig resource only when actual authored parent/axes and mesh
associations support that joint hierarchy, with original assets preserved,
bind-space parity, skin assignments, physical scale and independent
subsequent native motion/collision qualification. No duplicated foliage WPO
on an already skinned branch.

## Scope and evidence

`VegetationWindInterop.py` supplies a strict source-only validator: exact
current dynamic roster and reserve accounting, decoded PP2 hierarchy and
branch identity, exact material parameter parity, and shared SI wind/clock
witness. Synthetic tests exercise refusals; these are not evidence of any
newly purchased asset's motion or compatibility. Actual import/inventory and
native optical/physical/performance qualification remain separate and must
stay private.

Primary references:
- Epic UE 5.9 [Pivot Painter 2.0](https://dev.epicgames.com/documentation/unreal-engine/pivot-painter-tool-2-0-in-unreal-engine)
- [Pivot Painter 2.0 MAXScript reference](https://dev.epicgames.com/documentation/unreal-engine/pivot-painter-tool-2-0-maxscript-reference-in-unreal-engine)
- [Pivot Painter material functions](https://dev.epicgames.com/documentation/unreal-engine/painter-tool-2-0-material-functions-in-unreal-engine)
- [Nanite foliage](https://dev.epicgames.com/documentation/unreal-engine/nanite-foliage)
- [Procedural Vegetation Editor](https://dev.epicgames.com/documentation/unreal-engine/procedural-vegetation-editor-in-unreal-engine?application_version=5.9)
- Installed UE 5.9 plugin source, DynamicWindParameters.h,
  DynamicWindSubsystem.h, DynamicWindData.cpp, DynamicWindProvider.cpp.
