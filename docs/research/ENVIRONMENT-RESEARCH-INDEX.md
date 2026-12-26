# The Unwritten Lands — environment engineering research

**December 26, 2026 · Research and engineering evidence, not a release declaration**

These documents explain the professional techniques informing the Hanami/verdant overhaul, the physical and rendering contracts, what our project has already measured, and what still requires actual gameplay verification. They are living research records, not replacements for the governing game design documents.

## Read in this order

1. [Professional environment overhaul — project-wide overview](PROFESSIONAL-ENVIRONMENT-OVERHAUL.md): why the current art requires a coordinated redesign and how the research connects.
2. [Professional forest floors and biome landscapes](HANAMI-PROFESSIONAL-FOREST-FLOORS-AND-BIOME-LANDSCAPES.md): forest structure, 3D ground layers, real habitat, procedural placement, and the distinctive cherry valley.
3. [Radiance — KappaPT-inspired rendering](RADIANCE-KAPPAPT-INSPIRED-RENDERING.md): the actual lighting transport, ground truth, foliage transmission, reflections, fog and motion quality.
4. [Dense grass geometry and rendering](HANAMI-DENSE-GRASS-GEOMETRY-RENDERING.md): actual projected source geometry, root/wind qualification, performance and streaming.
5. [Water, shoreline, wind waves and particles](HANAMI-WATER-SHORE-WIND-PARTICLES.md): coherent watershed geometry, real wet boundaries, light transport, wave motion and visual environmental life.

For authoritative design, see [Hanami](../Hanami/README.md), [Verdant II](../54-VERDANT-II.md), [Radiance](../69-RADIANCE.md), [Water](../06-WATER.md), and [the project tracker](../PROJECTS.md).

## Evidence language

- **Research**: an independently attributed technique or explanation, not a claim that we have implemented it.
- **Source implementation**: code or art rules exist, but a native build and render may still be untested.
- **Portable verification**: a deterministic mathematical/geometry/source test passed its explicit scope.
- **Native evidence**: actual Unreal execution/readback; technical evidence does not automatically prove the player-facing art.
- **Playable/accepted**: ordinary launch, destination selection, gameplay and visual review actually completed at the stated revision.

The next research revisions will preserve those distinctions. Source references are linked directly to primary documentation, developer interviews or original research; private vendor content and personal captures remain outside this repository.
