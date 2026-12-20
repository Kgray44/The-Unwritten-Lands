# Coastal deer • first adult trial

**Solo asset provenance.** Wildlife/Coastal contains two Unreal reductions, skeleton, material, three textures, five replacement animations and a native set. The original GLB and full authoring mesh remain outside the repository. The five-action import SHA-256 is `894a090124e5ff28c26a8d98c66b39ce749270ccc48f696bcab73e6ce1bef3b1`. The original study follows. The review source is the **rigged** [Grab3D red deer stag](https://grab3d.com/models/animals/red-deer-stag/), USD 0, SHA-256 `38e6ab533258c65d242ac473cdf35a0f52c3b01a761de4b8ac61cf061c128231` (16,430,492 bytes). Both embedded metadata and [publisher terms](https://grab3d.com/license/) identify [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/), permitting commercial use, modification and raw redistribution. Keep provenance with the derivative. No endorsement or third-party rights warranty. The publisher [describes AI-assisted steps for some models](https://grab3d.com/how-we-make-models/). Specific production history, weights and visual acceptance remain open for art review.

Run `python -B Tests/Wildlife/Stag.py <source.glb>` with Python 3.11+ on the approved local copy. Reads the binary, compares all 48 bind joints, reconstructs the original five animation timelines, authors five alternative actions in memory and checks encoded float keys plus midpoints. Additional `--stage <new-private-file.glb>` is solely for a coordinated, storage-admitted art session. It creates a new full-resolution derivative with the same weights and original clips. Never point import at the original. Native skeletal reduction should preserve all bones and UV seams, antler tips, hooves and skin weights. Inspect silhouette, textures and sole contacts after reduction and compression before enabling any trial.

On the pinned input the original run seam reaches 0.2817 m, and the look-around foretoe reaches 0.5150 m. Bone names are misleading. Vertex 1424 near the muzzle has most weight on the left ear parent. The replacement bends the neck while keeping skull, ears and jaw together. No independent chewing or ear flicks pending reweighting. The adult deliberately matches Coastal deer length 1.60 m at 0.752579 scale, shoulder joint 0.957 m. This is smaller than an adult [red stag](https://bds.org.uk/information-advice/about-deer/deer-species/red-deer/) and remains a study for the existing fictional group leader. Preserve the other adult and calf. Low woody browse and alert head lift suit a woodland edge. The existing twilight rhythm and host-selected stride distances remain authoritative.

The dry pass produced 59,836 animation bytes. Rest, Watch and Browse kept the four sampled soles fixed. Walk and Flight maximum errors against the commanded hoof paths were 0.674 and 0.445 mm at game scale, respectively. Muzzle height during Browse was 0.244–0.266 m. All five endpoint joint gaps were below 0.01 mm. These are flat-plane measurements on selected weighted points. Full surface, slope, crossfade, compressed playback, GPU cost and contact in gameplay remain unverified.

## Other candidates

* [North American beaver](https://grab3d.com/models/animals/north-american-beaver/) and [river otter](https://grab3d.com/models/animals/river-otter/) list free rigged choices under the same publisher terms. Their walk, run, idle, sit and sniff need distinct swimming, submergence, bank transition and tail motion. Inspect the actual grants and skeletons before use.
* [Rabbit](https://grab3d.com/models/animals/rabbit/) and [squirrel](https://grab3d.com/models/animals/squirrel/) are static references. A [GiM European rabbit](https://gim.studio/european-rabbit/) has rig and alert, sniff, leap and digging examples. Its [Fab listing](https://www.fab.com/listings/0bca0ffe-e6ba-4c9b-82b3-8939229998ba) is a private alternative only, price unverified. The [standard grant](https://www.fab.com/eula) does not permit independent raw public redistribution. No purchase, download or replacement. Keep species identity and fit the live aperture and bark contacts before adopting any rig.

## Native trial after art admission

Create the native Wild Stag Set data asset `/Game/UnwrittenLands/Wildlife/DA_CoastalStag` in the admitted private editor. Use the reduced body in centimetres, minimum two render LODs, at most 50,000 near and 12,000 distant triangles. Keep 48 joints, the neck and four distinct toe names. Set GroundPivot under the torso at rest and rotate the imported nose to local +X. Assign the five corresponding Coastal sequences with exact durations and root motion disabled. Inspect bind, weights, whole rack, contact and materials before approving for trial. Do not replace the palette.

Use the same signed Wildwood BookRoute walk in standalone Development Editor, `-WildTravel -WildsAudit`, first without and then with `-WildStag`. Watch the lead deer from 30 m, approach within 22 m, pause through feeding, walk into alert range, follow a run, retreat beyond 26 m, then return. Check `WILDS_STAG` against `WILDS_PATH kind=8` for the same member on both visits. Compare jaw reach, pitch on slopes, leg compression, stance slide at stride blends, sightlines and shadows in slow motion. Check narrow tree gaps, the whole rack above the corridor, photographic target continuity, three members throughout, section replacement, visibility, time and frame cost. Repeat with one missing clip or approval off for complete fallback. A second observer or networked game must retain ordinary presentation. No live trial has run.

## Private reduction

StagLOD.py prepares a separate editable duplicate through the [Unreal skeletal mesh editor](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/SkeletalMeshEditorSubsystem). During an admitted private editor session only, inspect the new staged GLB and its five additional sequences, then import its full mesh as `/Game/UnwrittenLands/Wildlife/Staging/SK_CoastalAuthor`. The duplicate name SK_CoastalReduced must be free. Invoke `author()` once in that session. Review the returned duplicate before saving. Preserve the approved binary and skeleton. The script requests 46,000 and 10,500 triangles, with extra weight on the muzzle, rack and toes. Any unsatisfied limit or missing landmark stops the operation. A failed draft must be inspected separately. Recheck both silhouettes, toe and muzzle tests after compression. No reduction operation has run yet.

## Isolated Coastal146 import

Source only. In a private, admitted UE 5.9 authoring session Core can run
`Tests/Wildlife/StagImport.py` with `-AuthorCoastal146`.
Use `-CoastalStage=Coastal146B` for a separate empty trial. With
`-SaveCoastal146` the script explicitly saves only its own imported objects,
the reduction and the draft DA last. Omit that switch to review in the editor.
The import creates a local five-clip GLB for reimport and can create packages
even without explicit saving. Preserve partial output and use a different tag
after failure. Never use a live or existing destination.

Read-only preflight from the project root uses Python 3.11+.

```text
python -B Tests/Wildlife/TestStagImport.py Local/Fauna/CoastalStag-146.glb
```

The pinned 16,503,508-byte derivative is the only accepted input. The five
Coastal animations use 192 Hz so even Flight retains its 72 source intervals.
The bind check uses all 48 original joints. The script checks the imported
raw component poses every quarter cycle including both endpoints within
2.5 mm in unscaled component space. Spot checks do not certify reduced skin,
compression, material fidelity or foot contact. Review all four soles, the
muzzle and the antler tips through the entire motion. The source is asymmetric.
Root X and Y project to the ground beneath the body. Toe joints sit above
the hoof surfaces and are unsuitable as a floor datum. The unscaled mesh
faces +Y, so the correction is -90 degrees. Keep whole-head motion until the
muzzle weights are corrected. Preserve root bob without extracting root motion.

The new DA under /Game/UnwrittenLands/Wildlife/Staging/Coastal146 stays
unapproved. The earlier live lookup remains separate. Core alone can promote a
reviewed asset to that path after checking both LODs, including loaded render
face counts. No asset edits or activation follow from the portable checks.
