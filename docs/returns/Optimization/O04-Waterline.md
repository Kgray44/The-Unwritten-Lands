# O04 · 071 animated waterline

Reference Core `906db1fffcd30a5244dcc9ff45670f9eca87287c`. [Waterline.py](../../../Tools/Performance/Ocean/Waterline.py) reads the separate, closed Windward Bow and Boots screenshot diagnostics. [O04 water checks](O04.md) and the [B06 Wake reader](../../../Tools/Performance/Qualification/Wake.py) remain unchanged. Wake binds three scripted current cases to a matching CSV and excludes screenshots. This reader rejects CSV captures, returns `timing=null` and never opens an image.

## Observed

**PASS** for the two closed 071 logs, each with one Windward PIE world, island digest `84252641` and a nearby recovery. Every recorded footfall here was ocean-side. The two camera paths and their simulation samples differ. Keep the counts separate.

| Run | Strikes | Adjusted | Weight logged 1.000 | Socket / support | Max shift cm | Emitted drops | Min adjacent strike gap s | Recovery → dry feet cm |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Bow, third person | 15 | 12 | 10 | 15 / 0 | 57.70 | 450 | 0.2039 | −159.2 → 36.90 |
| Wade, Boots first person | 17 | 15 | 13 | 16 / 1 | 56.74 | 541 | 0.2001 | −146.3 → 36.98 |

At 106.7 cm centre depth on Boots, the horizontal distance from the walker changed from 51.96 to 2.03 cm. The shift was 51.53 cm. One Bow and two Boots adjustments moved farther from centre. Validate distances as a triangle. Subtracting radii would lose lateral motion. The six Bow thresholds use capsule feet height, while immersion uses the wave at the walker. Boots logs its first-person transition and restoration. See [Wade.py lines 56–130](../../../Content/Python/Wade.py#L56-L130).

## Scope of verification

* Follow [Shore.cpp lines 124–242](../../../Source/UnwrittenLands/Shore.cpp#L124-L242). Within each engine frame, consume optional WATERLINE then FOOTFALL and RING. Require WAKE_CONTACT for a selected foot and match its side, full frame modulo 1,000 and increasing server time. The strict 0.17 s gate can print as 0.1700. A centre strike has no foot marker, so it cannot supply a time. Check the gate across intervening strikes and exclude such gaps from the adjacent minimum.
* Check [35–60 cm immersion](../../../Source/UnwrittenLands/CoastStep.h#L7-L35) across the logged rounding interval. Bound displacement by blend and the 95 cm socket disk. Compare final distance with ring offset and footfall depth with ring depth within 0.055 cm plus floating-point slack. The centre depth can differ from resampled depth. For socket contacts, check shift against toe delta within 0.00505 cm plus slack. A support point may differ from the evaluated toe. Do not substitute that equality for support contacts.
* A failed adjustment can keep the original contact. A missing skeleton, no eligible foot, invalid query, creek/sea change or surface at or below the feet prevents acceptance. The synthetic eligibility check exercises those conditions. WATERLINE only logs success. The five unadjusted strikes have no logged rejection reason. The reader requires a sea footfall and at least one full-weight receipt per route. It rejects missing or creek-typed footfall evidence. Failed query types, pose validity, landing and absent spray cannot be diagnosed from this archive. The [spray code](../../../Source/UnwrittenLands/Spindrift.cpp#L21-L61) can still use immersion after fallback and suppresses the bow on landing.
* Both reports count discrete events. They cannot detect loss of an entire otherwise valid group without an independent event count. **NOT RUN** for visible attachment, spray persistence, wake slot reuse, coverage, remote clients or performance. A future Core observer could bind a strike ID, original and candidate type, acceptance reason, ring slot and subsequent expiry to the same simulated clock and view. Keep recovery and gameplay independent.

## Reproduce

Use the campaign checkout with one private closed log per invocation. The reader caps input at 8 MiB and 128 strikes. `--steps` includes sanitized numeric observations for local inspection.

```powershell
python -B -m unittest Tools.Performance.Ocean.TestWaterline -v
python -B -m Tools.Performance.Ocean.Waterline $ClosedBowLog
python -B -m Tools.Performance.Ocean.Waterline $ClosedBootsLog --steps
```

**PASS** for ten synthetic tests including mixed and missing receipts, frame wrap, unclocked fallback, changed water types, rounding, outward shifts, closure and recovery. No runtime change. Omit this offline check to retire it.
