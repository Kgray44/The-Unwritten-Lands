# Core integration · ordinary shore

**Private draft #203. Source only.** No queue record, execution authority or native acceptance. The first patch joins the existing solo game. The optional developer bank is a separate patch. Use the [classified contract](../../../Tests/Aether/CoreContract.json) for per-path ownership and native cases.

## Reproduce without changing a checkout

Use a private, clean checkout at the full tested SHA in the disabled PR return. The base is `35fca37187338a94d7e1e3136ba2f9dc2989d015`. Prior evidence ends at `d3797bd63f71964a977e97e755218abf4e380c43`. The runtime source and ReturnGuard are fixed at `22f17168ea5541c2c5af6190d6dfd8e06ec49c39`. No optional PR headers are in the ordinary build.

```sh
H=$(git rev-parse HEAD)
D=$(mktemp -d)
python3 Tools/AetherPacket.py --head "$H" --out "$D/aether"
python3 Tools/AetherPacket.py --head "$H" --check "$D/aether" --onto 35fca37187338a94d7e1e3136ba2f9dc2989d015
python3 Tests/Aether/CorePacket.py
```

Compare H with the immutable PR return first. Requires Python 3.10+, Git with all changed source blobs available locally and GCC or Clang C++20 for the test. Replace the last SHA on the check line with the local Core candidate SHA for a dry run. An overlapping preimage or changed pinned input blocks the check. Other project drift is listed for review. A clean application says nothing about ABI compatibility, terrain, gameplay or cooking.

The generator writes four text patches and a manifest to a new private directory. It replays the pinned range in an isolated index and object directory, compares the full tree, then reverses to each intermediate tree and the base. Manifest entries include the expected owner role, part, mode and before/after blob IDs. The manifest contains both the exact head and patch checksums. No engine, profile, raw save or binary assets are copied. No external actions are performed.

## Core boundary

| Part | Paths | Scope |
| --- | ---: | --- |
| 01-ordinary | 91 | 57 production model files, 13 caller and 13 owner interface paths, seven Wayfinder UI files and Riverbank.cpp with 22 native automation registrations. Apply together. |
| 02-developer | 6 | Optional bank, control lists, Quartermaster practice hooks and developer menu. Five additional editor cases. |
| 03-portable | 125 | Six portable or optional adapters and 119 controls, drivers, inputs and packet tools. No peer authority comes from this part. |
| 04-records | 35 | Returns and status tracking. |
| Vendored assets | 0 | No new modules, game content or plugin settings. |

The ordinary tree on the pinned base is `8f41196299787e19403275e7dbb3474a8d08bc4c`. The ordinary patch SHA-256 is `d7e095b8fbaf41b86d42c13099c913f1c07f97b84d2b728135f1f995d984b1a6` on the hosted Git configuration. Use the exact postimage tree as the canonical check. The smallest tested runtime unit includes Session and its full model because Riverbank, workshop, input and persistence reference it directly. Never cherry-pick only the new seven-file guard commit onto main. For an existing checkout at the preceding draft, inspect the incremental diff from the prior SHA instead of applying the whole range twice.

Core can review `git apply --check "$D/aether/01-ordinary.patch"` in a separate clean candidate after owner reconciliation. To stage on a disposable exact base use `git apply --index "$D/aether/01-ordinary.patch"` and compare `git write-tree` to the ordinary tree above. To roll back, reverse only applied parts with `git apply --index --reverse` in descending order and compare the resulting tree to the starting tree. Stop on any mismatch. Preserve unrelated work, original slots and private profiles. The generator never stages in the real index.

## What a native host must establish

Start with the [ordinary control card](Riverbank.md#proposed-control-card-for-core). Use the existing 5.9 project and authorized Windward baseline content. The contract pins project, module, config, targets, source inputs and map by Git identity. Map metadata alone cannot establish local licensed content, loadability or cooked dependencies. Homestead supplies Cube, Sphere, BasicShapeMaterial and EmissiveTexturedMaterial. The developer bank also uses Cylinder. No Fab asset or Niagara plugin is required. Leave optional mappings empty. No private binary is included.

1. Solo F10 Settings → World rules · Aether calls FirstLight::Enable. Homestead resolves the exact host-built lantern. Owner samples and traces must accept the dry approaches and water. Island tick calls FirstLight::Step, which resolves on-foot input, owner geometry, contact and the shared Session. Inspect, sketch, recover, gather, assemble, equip, Light, aim, cast, steer, bind and stow. The Grimoire and inventory read the same model. Loose shore specimens are site supplies. A registered tree retirement, harvested binder, generated workshop, long timber and mobile support remain unproved. No grant follows from a survey.
2. K on dry ground enters SaveWaymark. Capture validates the inner journal and optional machine. VerifySave decodes the actual reflected Waymark before slot creation and compares world, seed, terrain, HomeData and RiverLight. Store compares the written bytes. A legacy mark with no extension bypasses the new check. Visit decodes pending data before travel and commits only after home restoration and successful landing. Unpossession interrupts control and island teardown releases the presentation.
3. Quit fully and load the identical slot twice in fresh processes. Measure the residual and subsecond remainder. Select Natural while funded. Ordinary flame switching stays available. Moving, packing and removing the host must fail until release. Return to Awakening, switch the flame off and recover the residual once. Old missing or displaced hosts must never burn against substitute contact. Check other lamps and depletion independently.
4. Run the nine contract cases with exact candidate, process and slot identities. Record actor counts, controls and rendering separately. The editor model case Unwritten.Aether.WaymarkRoundTrip cannot establish process restart. The current game route is standalone only. Real network participation remains blocked. No developer practice, local pipe or successful editor build qualifies a packaged player journey.

## Shared draft review

The ordinary patch applied and reversed in temporary indexes at both exact heads below. **Both are held.** The strict `--onto` check rejects each before staging. The review commands intentionally measure the conflicts and run a separate portable study. A successful study exits zero even when it reproduces the known bare-header failure. Use `--onto` as the blocking preflight.

```sh
python3 Tests/Aether/CorePacket.py --review 170
python3 Tests/Aether/CorePacket.py --review 181
```

These optional studies require the specified private Git commits and candidate source blobs already available locally. No branch checkout, edit, cherry-pick, queue claim or merge is needed.

* [#170](https://github.com/Kgray44/The-Unwritten-Lands/pull/170) at `ffa801440e8b51c4b3859bfd74559eff9f2c97c4` differs on nine reviewed inputs. The portable study retains the base CoastRill and Quartermaster FieldStack while exercising the candidate FirstPaddle, HomePhysics and HomeSpan. Core must keep current ownership and stale-card checks. The older FieldStack omits OtherOwner, Unsuitable and MatchesFieldCard. Keep the candidate fitted-item guard alongside the new paid lamp guard in HomePlacement. Review host and builder resolution in Homestead.h and the 8,192-byte HomeData envelope in Homestead.cpp. Preserve wardrobe fitting and apply MantleRain once where Sample passes rain to the sheet.
* [#181](https://github.com/Kgray44/The-Unwritten-Lands/pull/181) at `7fa3f5735a3ac9ce16beb6494944f708ca655105` differs on two reviewed inputs. The study retains only base CoastRill and exercises candidate FirstPaddle. Both studies reproduced the ordinary guard, Nightwatch and shore cold pairs with 109 portable source dependencies. No native panel or specialist acceptance follows.
* **FAIL on both unmodified pins.** GCC 14 rejects the bare CoastRill.h include even without Aether. In the out-of-class template definition at line 229 remove only the default from `RockStrike* strike=nullptr`. Leave the public wrapper default intact. Both calls pass the pointer explicitly. The test verifies this single replacement matches base blob `79668c8928d4433a01c2e2115f67d6c75e9a9da9` exactly. No changes to a shared draft or canonical geometry were made.

## Hosted evidence

* **PASS** Isolated ordinary patch, three writer/reader pairs, all intermediate and reverse trees. Changed package members, extra files, unknown paths, ambiguous classification and vendor files refused. At 20 s the suspended lamp retained 200 J. All 63 false contact combinations preserved the journal. The next valid second consumed 5 J, one unbind returned 195 J and the core held 495 J. Repeated unbind failed. Prepared staff, recharge grant, ink kit, gift and hull shortcuts were refused.
* **PASS** `python3 Tools/Aether.py`, `python3 Tests/Aether/Candidate.py` and all 18 existing `Tests/Aether/*Return.py` scripts. The ordinary full suite runs 63 model programs with 39 cold pairs. Candidate.py substitutes selected private owner headers only. The complete draft pins have the separate holds above.
* **PASS** Independent C++20 Quartermaster FieldStack, FieldMatch and BasketOrigin plus Ingenuity TestWaterBank, TestWaterDrive and TestWaterLift against main-based source. The unrelated unchanged ExplorerDrapeTest line 388 baseline failure remains open.
* **NOT RUN** UHT, native compilation, actual input, save slots, rendered walk, Unreal peers, vendor trial and packaging. The source contract is disabled. Only Core can admit a new combined head after ownership review and fresh qualification.
