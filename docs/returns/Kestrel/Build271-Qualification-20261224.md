# Kestrel — Windows 271 qualification, 2026-12-24

Status: **normal game release published locally** at 02:01 ET.
The exact integrated source is [470d6336](https://github.com/Kgray44/The-Unwritten-Lands/commit/470d63368d613a76da2f89a3f56a218bdc12d1e3).
The Kestrel, Atmosphere and ExplorerGear source trees are byte-identical to PR #130's head 7bef935b (verified by Git diff). The integrated candidate includes other gameplay and UI changes, so this is not an independent build of the entire PR branch.

## Native measured evidence

| Probe | Result |
|---|---|
| Actual Editor game flight matrix | 11/11 passed |
| Packaged practice matrix | 17/17 passed |
| Natural launch, flight and dry landing | 198.90 m, 20.89 s airborne, 19.79 s loaded; no rescue |
| Straight stall recovery (package) | 12.948 s after release; zero lift outage; 202.64 m |
| Banked stall recovery (package) | 42.30 degrees maximum bank; 4.646 s after release; zero lift outage; 61.26 m |
| Ordinary swoop (editor) | 20.183 m/s initial speed; 4.050 m/s climb; 1.230 m rise; dry landing |
| High-speed swoop (editor) | 40.058 m/s initial speed; 2.237 m/s climb; 0.382 m rise; dry landing |
| Inventory / craft / save-resume | Actual pre-cook Artisan pass; both packaged Artisan tests passed |
| Native world-travel / return smoke | Passed; release pointer updated |

Build 270 was correctly rejected for a separate Slate zero text-scale ensure. Build 271 reserves bounded text columns on the provenance browser, and independently runs actual Artisan gameplay before cooking. No gate was relaxed. The private Lantern Hollow comparison is excluded from this normal release and has its own required visual and motion qualification.

This is measured qualification of the integrated normal Windows game, not owner acceptance, performance on other hardware, a claim that all possible glider trajectories are safe, or a substitute for protected-main checks.

## Independent PR #130 native editor qualification

On December 24 at 03:06 ET, a fresh isolated Windows editor snapshot of exact PR head [908520c4](https://github.com/Kgray44/The-Unwritten-Lands/commit/908520c4dc6c2359f460e1c0b95f2f7675f36f14) passed all eleven required actual game flight probes: cruise, flare, natural launch, bank, mouse steering, flight, low jump, straight and banked stall recovery, ordinary swoop and high-speed dive. The source was based on current main e08d6358. All 37 portable Python qualification/retirement tests passed.

| Exact native witness | Result |
|---|---|
| Natural unassisted launch and landing | 199.82 m, 20.61 s airborne, 19.61 s loaded; zero rescue attempts |
| Straight stall recovery | 13.803 s after release, zero lift outage, range 180.22 m |
| Banked stall recovery | 42.30 degrees maximum bank, 4.551 s after release, zero lift outage, range 65.63 m |
| Ordinary swoop | 20.149 m/s before pull-up, minimum 19.118 m/s, 3.800 m/s climb, 1.083 m rise, dry landing |
| High-speed swoop | 40.071 m/s before pull-up, minimum 25.561 m/s, 2.234 m/s climb, 0.381 m rise, dry landing |

This separate editor-only witness qualifies the exact PR source, not a second packaged release. Build 271 remains the qualified integrated Windows package. The independent native tests include genuine physical flight, and the diagnostic test reservation retired without cooking or replacing a playable build.

## Independent Living Air field follow-up (December 24, 05:48 ET)

Exact local game source `642abf0e832b34046a4bc2e8efcca8d0c7519cb3` passed all four focused native editor-game witnesses across two separately isolated sessions (287 and 289). The follow-up changes only Development-only test pilot guidance and readback; normal flight forces, wind model and player controls are unchanged.

| Actual field witness | Measured result |
|---|---|
| Thermal circle | 271.24 degrees around one finite moving core; 13.727 s in rising core; real exit and dry landing |
| Thermal cues | Three matched naturally emitted particles; +0.2703 m vertical difference after 1 s; cold 0.962 m/s vs warm 1.311 m/s total vertical air, warm thermal contribution 0.348 m/s |
| Ordinary expedition | Walk 292.511 m from actual spawn to (21.05, 168.39) m, then flight and dry landing at (-36.622, 96.141, 35.057) m |
| Alternate expedition | Same actual launch; walk 292.547 m; fly alternate branch and dry landing at (37.405, 284.583, 19.881) m |

The input witness identified a real defect in the diagnostic pilot: a release and press of the same A/D key on one frame cancelled each other in Unreal's input aggregation. Only held opposite/neutral keys are released now. The ordinary W/S pulse and bank inputs produced actual sustained bank and a successful native circle; no direct velocity, lift injection or forced relocation during the flight. Two earlier partial circles (249.48 and 255.81 degrees) were correctly rejected.

Scope: actual native editor-game tests, not a new packaged build or owner acceptance. Thermal particles physically respond to matched heat, but their visual readability remains a separate art review. All three repeat tests use the exact orbit-passing source, and the native sessions exited cleanly. No licensed binary assets or private screenshots are included. Normal Windows 271 remains unchanged; PR #130 and this follow-up remain separate pending integration approval.
