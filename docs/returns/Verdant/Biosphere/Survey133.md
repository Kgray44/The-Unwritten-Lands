# Survey133B · exact native footprints

**PASS** for one portable replay on the two-visit native survey at Core `440bc3b2`. This supersedes the estimated floor receipts above for those inputs. No new native launch. The regenerated events remain a preview. The earlier, unmodified v2 lower-layer counts and every event-first lower-layer ID receipt matched the first preview. The Corrie15 veto also held.

All 49,053 XY positions matched. Native Underwood consumes stock transforms by mesh slot, then Vale by form, then the special flower buffer. The older offline fixture used generation order for stock plants and inserted coastal groups after Vale. Reordering alone does not reproduce the native stamp. Use the actual doubles consumed by `Keep`, including the 3 m cap. Preserve larger masks separately where applicable.

| World | Initial count / native stamp | Late A32 (111 / 112 / 311) | Late ID receipt | Event-first A32 / receipt |
|---|---|---|---|---|
| Wildwood | 17,550 / `9840758fb45879d0` | 262 (182 / 36 / 44) | `bda509262bc5c533` | 473 / `e6b20b34dc009313` |
| High Corrie | 15,403 / `ac90b91b5634d864` | 221 (145 / 36 / 40) | `fc4cf35578cb3763` | 378 / `4c0e4997680bd5bb` |
| Ridge | 16,100 / `217c4cba6137bbe3` | 276 (208 / 39 / 29) | `a79cbd693881f0de` | 494 / `8071c7f370cb864e` |

Only Shale (slot 20, 181 sites) and Scarp (slot 24, 2,605 sites) differed by more than a micrometre. The old HeldFaces boxes used only the first detail level. UE 5.9 StaticMeshBuilder combines each level's float source bounds. Apply the mesh's 11 / 11 / 3 cm extension to that union before transforming it. All 2,786 stone radii matched this projection within 5.58 × 10⁻¹⁴ m. The largest additional reach was 52.818 mm for Shale and 35.153 mm for Scarp. The editor can also read cached mesh description bounds. Keep the measured input as the authority.

Corrie Scarp 5094 at (−44.383552, −306.238592) m changed the padded gap for Steeple 999671508452 at (−41.953, −304.368) m from +19.894 mm to −4.382 mm. This removed exactly one tree from each candidate order. All retained A32 rows matched the earlier control, with no additions.

| World | Regenerated events | Prefix | Through A32 | Final |
|---|---|---|---|---|
| Wildwood | `935b84b7db428fe9` | `6a00a60508b4ab5f` | `21372936f66f167c` | `a7e27dd95fd95b30` |
| High Corrie | `fba3cc9e3a8e10b2` | `367ab71fd7754c14` | `5232fac5d9063d60` | `4fa3da28664780e2` |
| Ridge | `27500f930539f60c` | `d4ca14adf48527c5` | `2c49f9569f979c4a` | `5858a98cb10ce38b` |

All 999 original parts passed the captured prefix. The independently regenerated V6 parts changed no event keys or ordinals and differed by at most 5.69 × 10⁻¹⁴ m per scalar. Use their exact stamps. The full rebuild with those parts had zero crossings. No change to saved recipes or clearance thresholds.

For reproduction add `BIOSPHERE_SURVEY133` to the EventV3 fixture. Provide each native initial inventory as `<World>MixedNative.csv` and its regenerated V6 packet as `<World>-LiveClaims.txt`. Late runs before adding any early claims. For the bound audit, retain the original Late and Preview outputs as `<World>MixedOldLate.csv` and `<World>MixedOldPreview.csv`. Run `python -B Tests/Verdant/Biosphere/SurveyBounds.py <capture-folder>` from the repository root. The diagnostic compares the LOD0 and render paths per mesh. Never select radii per placement from those comparisons.
