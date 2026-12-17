# O02 · Reject impossible meadow draws

Optimization lead · `codex/optimization-meadow-chance` · [Core 057](https://github.com/Kgray44/The-Unwritten-Lands/commit/552d4c094055a7c24fe723006ae223e8afcb6e73). Core owns Meadow.cpp, placement, the map and the renderer. This branch prints a review diff only.

## Observation

The closed Tufts screenshot route logged 31 changed tiles in preview and 62 calls on 56 distinct tiles in PIE. The six repeated PIE placements matched kept, trimmed, removed and fringe counts. Median / p95 / maximum were 119 / 291 / 470 µs for the reported PIE calls. Unaffected tiles are omitted. Placement ends before HISM creation, registration and instance submission. These calls cannot establish compliance with the 1.5 ms update target. Visual review and timing are separate.

A square metre near a rock now gets up to nine extra candidates. Each qualifying candidate evaluates four habitat noise fields before its acceptance decision. The patch computes the deterministic density roll and pocket first. In Habitat.h every ramp has range [0,1]. The positive terms of cover sum to at most .36 + .37 + .29 = 1.02, woodland subtracts from this, slope and beach can only reduce it and path cover is at most one. For finite, authored cover [0,4], a roll at least cover × patch chance × 1.021 cannot pass. The extra .001 allows for rounding. Keep the original final predicate for every survivor. The hash checks must be revisited with any change to these definitions.

No change to the terrain, river queries, rock selection, face ties, slope, scale, fit order, refitting, gust allowance, wind, density or collision. A stateless hash supplies each random draw. The diagnostic flag is off by default, unavailable in Shipping and restricted to standalone. Omitting the print-only patch restores the original evaluation order as well.

## Reproduce

After storage and workload admission, from an x64 MSVC developer shell at 057 with this return applied, use

```powershell
python -B -m unittest Tools.Performance.Meadow.Chance.TestChance
python -B Tools/Performance/Meadow/Chance/Trial.py --patch | git apply --check -
python -B Tools/Performance/Meadow/Chance/Trial.py --verify
python -B Tools/Performance/Meadow/Chance/Trial.py --pairs
```

**PASS** for patch preimages, dry application, C++20 x64 /O2 /fp:precise /W4 /WX and 2,638,458 decisions. Both disabled and enabled trial code matched the 629,755 accepted site indices and width, breadth and height bits in order. The enabled path made 1,247,591 calls to HabitatAt, saving 1,390,867 calls across the test matrix, including zero cover. Versions 2–5, three fields, nine cover values and explicit boundary probes. Those proportions have no gameplay weighting.

The replay uses the pinned density expressions, production terrain heights and jitter, with synthetic 85 cm half-width square obstacles and a 96 × 96 m grid around the origin. It does not reconstruct actual rock hulls, creek bed overrides or the saved cover value. Timing only includes acceptance and sizing, with preallocated outputs. The oracle comparison runs outside each clock. Each arm computes the same output, including the control with no fringe.

## Results

Two warmup pairs then twelve alternating pairs per case. A sample is the mean of five full passes. One resident editor, idle-priority standalone process, 27.2% sampled CPU load. No other observed editor, game or compiler at the measurement endpoints. An intentionally unsafe .70 bound failed parity as expected.

| Rock spacing / cover | Sites / fringe | Habitat calls | Original → trial median ms | Median paired saving ms / % | Min to max saving ms | Faster pairs |
|---|---:|---:|---:|---:|---:|---:|
| None / 2.35 | 9,216 / 0 | 9,216 | .8816 → .9294 | −.0172 / −1.91 | −.2664 to .3222 | 4/12 |
| 14 m / 1.00 | 12,027 / 2,811 | 5,767 | 1.1651 → .7321 | .4474 / 37.41 | .2212 to .7917 | 12/12 |
| 14 m / 2.35 | 12,027 / 2,811 | 10,761 | 1.1991 → 1.2160 | −.0172 / −1.45 | −.3864 to .6167 | 5/12 |
| 7 m / 2.35 | 22,422 / 13,206 | 16,796 | 2.5245 → 2.0119 | .4443 / 16.81 | .1039 to .6790 | 12/12 |
| 7 m / 4.00 | 22,422 / 13,206 | 19,058 | 2.2682 → 2.1702 | .1073 / 4.77 | −.1312 to .5453 | 10/12 |

The two 12/12 cases also won every pair in an earlier one-pass pilot (36.24% and 15.54% paired median savings). **FAIL** for a universal benefit. Dense cover on open ground can save zero calls. The 14 m / 2.35 effect changes sign across runs. Leave these differences unresolved. The median of paired percentages uses each pair's own baseline.

## Integration decision

**NOT RUN** for native component submission, UE timings, visibility, VSM pressure, gameplay, network behavior or approval. Keep the trial opt-in. Compare the unpatched code, flag off and flag on with fixed placement inputs. Require per-tile ordered transforms, both clearance modes, preserved river margins, settled populations, no new gaps at tile edges, and moving views of the two rocks in stillness and Tempest. Record all placement, registration, submission, queue, removal and total update costs separately. Sample B05 and B07 with screenshots disabled and retain the slowest addition. Do not attribute the 057 paired slowdown to a density calculation from this test.

## 058 · Keep the authored face direction

The only 058 Meadow.cpp change replaces the old 45° face formula with StoneOutline::Yaw. Preserve its 16-plane rock alignment, eight-plane banks and complete post-acceptance path. Bind each reviewed meadow source to its matching clearance header. **PASS** for four tests, dry application to 057 and 058, and rejection in both crossed configurations. Habitat and terrain inputs are identical. The synthetic rock timing table does not measure the added support planes. **NOT RUN** for actual 058 tile timings.
