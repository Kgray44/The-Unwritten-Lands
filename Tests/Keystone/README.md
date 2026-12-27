# Wet oak and the Willowbend beam

**27 December · Portable PASS on Windows x64, MSVC C++20.** The first visible result is a mass difference in the fixture. The same twig remains identifiable when its weight changes. Two visibly identical fractional readouts can represent different fits. No input, rendering, save or player defaults change.

## Reproduce

From the repository root in x64 VS 2022 developer PowerShell, set `$work` to an existing private scratch directory outside Git. Check both reserves first. The tested upper bounds for this source-only run were 128 MiB on C and 256 MiB on D with scratch on D. Keep outputs out of the checkout.

```powershell
foreach ($case in 'Contract','Willowbend') {
    cl.exe /nologo /EHsc /std:c++20 /permissive- /utf-8 /W4 /WX /O2 /ISource\UnwrittenLands "/Fo$work\$case.obj" "/Fe$work\$case.exe" "Tests\Keystone\$case.cpp" /link /INCREMENTAL:NO
    if ($LASTEXITCODE) { throw "$case compile failed" }
    & "$work\$case.exe"
    if ($LASTEXITCODE) { throw "$case failed" }
}
git diff --check 0137dd5dfc35f273d7cf38dbfc05e8cb9919f6fe HEAD
```

The two tests also use standard C++20 headers and relative project includes. On other platforms use `c++ -std=c++20 -I Source/UnwrittenLands Tests/Keystone/Contract.cpp -o "$work/Contract"` and repeat for Willowbend. Other compilers were not exercised.

**Optional combined check.** Run `python -B Tests/Keystone/Owners.py "$work\fresh-trial"` with an unused leaf. [Owners.py](Owners.py) lists the exact required local commits. It reads tracked source into a private directory, overlays this checkout's Keystone files and retains its outputs there. It cannot fetch missing objects. It uses neither the live queue nor player files. Gather and Repair require these other branches. The first two tests have no such dependency.

## What the numbers mean

[Definitions](../../Source/UnwrittenLands/Keystone/Definitions.h) keeps the names from [Registry](../../docs/Keystone/Registry.md). Material, form and owner record revisions are separate. The versioned owner tuple is a translation key. The world and item identify the specimen. Source, parent tree, event history and current revision travel separately. Do not serialize enum order. Unknown, missing, colliding or remapped keys must retain the original record outside the active selection. No fallback grade. Re-read against the original pins before any reviewed migration on a copy.

| Owner schema 1 | Code / revision | Meaning in this trial |
| --- | --- | --- |
| NaturalGather | 20 / 21 | Natural twig. Oak requires independent species evidence. |
| Practice | 70 / 1 | Existing basket twig form only. V1 history decodes without a source-object context. Never promote this stock. |
| Model | 81 / 1 | Proposed model tiller, separate from the basket and its recipe. |
| Willowbend | 69 / 3 and 70 / 3 | Log and sawn stock. The same stock definition covers the offcut. |
| Willowbend | 64 / 1 | Unclassified loose stone, with no inferred strength. |

[Shared samples](Samples.h) use integer µm, mg and water per million dry mass units. The reference measurements are synthetic, with exact integer mass inputs. Retain both shares and reject unrepresentable fractions. Quartermaster's whole-gram wet load reads 29 g for the wet twig. Its history leaves the exact mass flag unset. The separate gather receipt still carries 29,400 mg. Measured stock never acquires a strength, safe load or guaranteed species from a colour, mesh or translated name.

- **Oak.** Main's Verdant Stand has spruce, maple and birch. The owner's NaturalTwigPickup fixture supplies parent 100, event 200, ordinals 2 and 3, sources 1000/1002 and members 1001/1003. Its dry-reference example uses 40,000 mm³ at a synthetic 500 kg/m³. Each piece measures 200 mm long, 20 mm maximum diameter, with an illustrative 8 mm centreline sag from the chord. Each linear measurement has a ±0.050 mm bound. At 47% and 10%, 20 g of dry wood weighs 29.4 and 22 g respectively. Quartermaster's separate rack trial removes 7.4 g in 600 simulated seconds and rejects a second debit.
- **Model.** On the wet branch of the trial Artisan recipe 621 uses restored pickup 73. The proposed 160 × 12 × 12 mm part has 6 mm sag, 8 g wood and 3.76 g water. Shavings account for 12 g wood and 5.64 g water. These are fixture outputs checked against actual recipe ancestry, without a new shaping solver. Pickup 74 stays loose. The main-only test removes and refits the tiller using Quartermaster. The model joint tolerates ±0.5 mm length and sag, ±0.1 mm section.
- **Mill.** Artisan's bank operations 776/777 gather log 95 and stone 96 (850 g). Operation 778, recipe 620 v1, starts with 3,780 × 80 × 80 mm and 11,200 + 2,800 g at 25%. The 50 mm trim and 4 mm kerf remove 160 + 40 g. Beam 100 retains 9,600 + 2,400 g and 486 mm offcut 103 retains 1,440 + 360 g. The 3,240 mm length agrees with Homestead's 162 cm half span. Section, grade and losses come from the survey and trial pattern. A qualified structural limit is still absent.
- **Fit.** The proposed stock check allows ±1 mm length, ±0.5 mm section and up to 1 mm sag for the mill. Artisan separately requires the ordered length with at most 1 mm extra for scribing. A whole measurement interval must fit. Partial overlap means measure again. With ±0.050 mm, 80.450 passes, 80.550 needs measurement and 80.551 fails. The current whole-mm survey cannot consume a fractional measurement by truncation. Architect and Homestead still check the actual seats. Centered contact is 120 mm per end. A 41 mm shift yields 79 mm on one end against an 80 mm minimum.
- **Display.** 100 cycles × 3 units × 9 lengths. No changes to physical fields, references, fit or receipt bytes. An unchanged 20 mm readout shows approximately 25/32 in. A deliberate Compass edit previews 19.84375 mm. This lies off the µm grid and needs an explicit machining decision.
- **Return.** Echoes site 500 v6, assembly 501, handoff 779, operation 780. History 1000 → 1001 → 1003 → 1004 ends with piece 43 in bay 11. Opening 12 is empty. Stock retains 101 and 102. The rack retains 103. Fellowship's simulated fresh link can read the same result. A stale link or revoked access cannot. Architect's 50-process synthetic cold suite exercises both roles, interruption on either side of publication, damage and competing installs. Images were 15,515 → 16,049 bytes. No live host, peer, engine save or game build took part.

## Core handoff

Suggested tracker row for [Keystone](../../docs/PROJECTS.md) · KS01–03 partial portable proof and selected mass, assembly, migration and replay controls. Keep overall acceptance open. The [ordinary route](../../docs/Waypoints/01-The-First-Homestead.md) first needs an admitted natural oak source, authoritative measurements and an actual site. Use normal pickup and bench actions, transfer the prepared member and inspect both seats in Build. Require one accepted install, peer reconciliation and a cold return to the same untouched adjacent bay. No new settings or required player steps.

The registered practice checks cannot prove this chain. Core should qualify the exact source, material evidence, real site, native owner wiring and both peers in a separate specialist route. Omit the Keystone range and dependent probes to roll back. Existing saves and queue records need no migration.
