# Technical references and public-repository asset policy
Reference check: 2026-12-16. Epic documentation currently presents UE5.9; actual local engine version is unknown. Use matching installed-version docs and verify APIs; do not upgrade simply because docs show a newer version.

## UE documentation
- [Third Person Template](https://dev.epicgames.com/documentation/unreal-engine/third-person-template-in-unreal-engine): baseline character and level.
- [Networking Overview](https://dev.epicgames.com/documentation/en-us/unreal-engine/networking-overview-for-unreal-engine): authority and replication.
- [PIE multiplayer options](https://dev.epicgames.com/documentation/unreal-engine/play-in-editor-multiplayer-options-in-unreal-engine): local network testing.
- [PCG development guides](https://dev.epicgames.com/documentation/unreal-engine/pcg-development-guides): runtime/hierarchical placement and World Partition integration.
- [Water System](https://dev.epicgames.com/documentation/unreal-engine/water-system-in-unreal-engine)
- [Water Waves Asset](https://dev.epicgames.com/documentation/unreal-engine/simulating-waves-using-the-water-waves-asset-in-unreal-engine): default Gerstner model and extensibility.
- [Single Layer Water](https://dev.epicgames.com/documentation/unreal-engine/single-layer-water-shading-model-in-unreal-engine): optical shading.
- [Packaging](https://dev.epicgames.com/documentation/unreal-engine/packaging-your-project): build/cook/stage/package and UAT.

## Ocean research
Nigel Ang, Andrew Catling, Francesco Cifariello Ciardi, Valentine Kozin (Rare), The Technical Art of Sea of Thieves, SIGGRAPH 2018 Talks, DOI [10.1145/3214745.3214820](https://doi.org/10.1145/3214745.3214820). [Author presentation paper](https://history.siggraph.org/wp-content/uploads/2022/09/2018-Talks-Ang_The-Technical-Art-of-Sea-of-Thieves.pdf). Describes FFT ocean, scattering and foam shaping, local GPU water effects, cloud and rope approaches. Both pages reviewed. Jerry Tessendorf, Simulating Ocean Water, SIGGRAPH course notes (2001), cited by Rare; consult original notes before implementing spectral math. Xing Mei, Philippe Decaudin, Bao-Gang Hu, Fast hydraulic erosion simulation and visualization on GPU, PG 2007, referenced by Rare for local water simulation. These are research directions, not permission to reuse source/assets. Independent implementation and distinctive artistic identity required.

## Asset provenance
This repository is public. Do not upload raw Fab/Marketplace/Megascans content, Epic template assets, engine code, plugin source or third-party content unless its specific license explicitly permits the intended public redistribution. A free download or permission to ship a cooked game is not automatically permission to redistribute source assets. Check applicable EULA/license and version; when uncertain keep restricted assets local or in an access-controlled permitted location and document acquisition/install instructions, or use original/explicitly redistributable alternatives. Git LFS is storage, not a license exception. Never upload credentials, personal info, local machine paths, private media or paid plugin code. Do not invent an open-source license for the game; owner decides.
Maintain asset manifest with ID, original URL/provider, license/terms/version, acquired date, permitted use/redistribution, attribution, local path and replacement/fallback. Use original procedural assets and clearly licensed content where possible. Distinguish generated assets from third-party source. Verify clean clone workflow with permitted dependencies; if project is not self-contained publicly because of license restrictions, say so and provide legal setup steps. No asset purchases or account creation without authorization.

## 2026-12-18 · Tangible playable progress

Actual-game evidence follows the same public-repository rights and privacy rules as source assets. Store raw captures, private photos, restricted character meshes, logs, local paths and private dependencies in approved local/access-controlled evidence; publish only sanitized, redistributable artifacts or reproducible evidence identifiers. Confirm permitted clean-checkout asset setup and exact dependency identities; avoid promising a self-contained package when local dependencies are needed. [Guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md) requires actual implementation evidence, not concept images. This does not change prior reference-check dates or asset licenses.

## 2026-12-18 · The First Expedition expansion (current scope)

All seven newly authorized tracks obey public-repo asset policy. Original or licensed vegetation, animals, clothing, instruments, architecture, machinery and vessels; no copying proprietary games, proprietary UI or third-party source. Record catalog manifests, exact compatible asset versions/hashes and permitted setup/fallback. Private photos/notes/appearance data and raw restricted capture assets stay local; only sanitized, redistributable evidence. Reference verification dates historical; confirm installed API/version for implementation. See [guide 43](43-EXPANSION-INTEGRATION.md).

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. For geometry/contact, mechanics, hydraulics, electricity and controls use appropriate primary/technical references when needed and document approximation assumptions and provenance. No unnecessary research loops or restricted asset import; distinguish visual inspiration from original assets and actual captures.
