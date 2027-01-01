# Aesthetica | Reading a rocky shore

These optional helpers leave world generation, accepted occupancy, rendering and saves with their current owners. No native assets, game controls, new material or engine changes are included.

## Place a section

Trace the connected water boundary after filling. At each cross section take the start of valid dry support and its uninterrupted width, with a separate shallow-water distance. Neither a distant second bank nor a shoal across a deep slot extends the first support. Keep sand and access proposals frozen.

Use BankSections.h to rank existing candidates. FrontCost favours real exposures with shallow access. ReturnRow suggests one deeper offset only where the measured footprint leaves room. Repeat full original hull, all-rim, grade and collision checks there. GapCost scores already independent fan and slab silhouettes. Only an explicit, proven joint can authorize two skins to interlock. ToeTrial distributes limited attempts across stations and model types. No ranking function grants a seat or changes the stage.

Apply the retention weights to existing dry, flowering and ecological proposals only. Test the entire footprint. Give a rooting plate dry soil even when the crown reaches over water. DriftRadius takes normalized coordinates in the local bloom pocket and a stable phase in radians. Keep the original source and capacity ledgers.

## Measure a reach

Run `python -B Tools/Verdant/Aesthetica/BankSections.py reach.json`. For a survey without placed art add `--survey`. Neither command writes a file. Run the portable tests with `python -B Tests/Verdant/Aesthetica/BankSections.py`. A separate standard C++17 test exercises the header.

A minimal diagnostic input looks like this.

```json
{
  "plan": [
    {"id":"a","begin":0,"end":0.25,"width":2,"role":"shelf"},
    {"id":"b","begin":0.25,"end":0.5,"width":2.5,"role":"gravel"},
    {"id":"c","begin":0.5,"end":0.75,"width":3,"role":"protected"}
  ],
  "observed": {
    "a":[[0.15,0.9,"slab7","stone"]],
    "b":[[0.4,1.4,"fan8","gravel"]],
    "c":[]
  }
}
```

Order the pre-fit stations by arc length, splitting at 0.25 m or shorter. Width begins at the actual water edge. Include unavailable setbacks as blanks. Supply the topmost exposed original across each transect after seating, deduplicating repeated samples and resolving occlusion. Spans carry start and end offsets, a seat or independently established joint-component key and material family. Keep a zero-fit row empty. Unroll closed reaches at a fixed break independent of placement. Do not connect unrelated stations across the break. Report each region separately.

The survey format uses a list named regions. Each region carries region, length, station_count and stations. Each supplied station carries id, begin, end, dry_start, supported_width, art_width and wet_shallow_width. A gap in the supplied stations breaks continuity. The screen requires at least 1 m of dry width, a start within 0.5 m and at least 0.35 m of shallow width together. The surveyed area includes only supplied widths.

## Interpretation

The area estimate integrates transect widths by arc length. It is a proxy and can diverge from actual projected area on sharp bends. Check the final world-space triangle union and independent player views. Deduplicate by world coordinate before interpreting overlapping bends. The dense front counts uninterrupted stations with at least half their first metre occupied, regardless of the owner. Owner runs require positive overlap on successive stations within the first metre. Without a verified joint graph the reported run describes individual seats only.

On a deliberately dense outcrop aim for an 80% near-edge hit rate, 70–90% first-metre coverage and 55–75% across its intended footprint. Inspect gaps over 0.6 m and runs under 15 m. Within dense gravel pockets examine 60–80% coarse cover. These are local composition studies, never a lake-wide quota or a replacement for existing qualification. A gap or an excessive fraction warrants a look at actual player height. Verify seam visibility, real wet and dry portions, protected routes, materials, cost and return separately. Omit the helpers for the control.
