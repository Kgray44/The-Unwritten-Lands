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
