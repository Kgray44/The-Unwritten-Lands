# BAR2 field readback

Use the retained Terra 632db353 BAR2 ground with its own chart, Terra's ProvinceSections.h, District revision 3 and the existing private DistrictPreview.h dependencies. Call `District::Bar::Inspect(chart,g,visitor)` once. The optional result binds the two receipts. Discard any tentative visitor records if it is empty. The standalone DistrictBar.cpp takes decimal seeds for a fresh offline study. Without arguments it runs only analytic fixtures. No change to the earlier Falls146A or Line146 surveys.

Each interior station produces three transverse sections using the shared downstream chord. Zone 0 extends 12 m from the main axis away from the side channel. Zone 1 runs between both axes. Zone 2 extends 12 m beyond the side axis. Terra hand +1 puts the side channel on the left looking downstream. Main chainage from split to rejoin defines head, middle and tail thirds. Neither nearest reach nor a site's potential vegetation determines the side. Terminal runoff ownership remains with Terra. The fixed outer lengths are a diagnostic window and can truncate exposed ground.

Intersect each face with the paired design level. Keep every disjoint strictly exposed interval and its own midpoint. A zero touch splits intervals. No first-to-last span across a rewet is counted as dry. Record bank margin, local reference stage, grade, soil, talus, moisture and existing continuous riparian, marsh and stand responses. Accept an ecological comparison only on positive-margin ground above both design references. These are station counts and interval means. They establish neither live dryness nor a walk, projected cover, flow, flood history or placement permission. Observation coverage 7 means all three zones had at least one comparable midpoint. Individual empty thirds and map losses remain visible.

The 4 m and 16 m diagnostics use the same island-centred addresses and lower-family tie break as the private preview. FineLoss and MapLoss count changed labels. ZoneLoss counts a different geometric zone or absent dry centre. Hidden means none of the 16 contributing centres sampled the original dry zone. FalseMatch means the map gives the correct label without a contribution of that family from that zone. Counts are per accepted midpoint, so multiple points can share a map pixel.

## Analytic control

Slide an axis-aligned bar inside one 16 m pixel at 0.25 m steps starting 0.125 m inside the edge. One metre of water separates the dry bar from each outer bank. Compare the four transverse sample centres at 2, 6, 10 and 14 m. With the same family on both banks and bar, independent scalar arithmetic gives these alias counts.

| Bar width | Positions | No centre on bar | Apparent match from banks only |
|---|---:|---:|---:|
| 1 m | 60 | 44 | 44 |
| 2 m | 56 | 24 | 24 |
| 3 m | 52 | 12 | 12 |
| 4 m | 48 | 0 | 0 |

Changing both banks to a different common family defeats the 1 m bar by plurality in all 60 positions. Two triangular dry peaks over [1,3] and [5,7] have 4 m total exposure. A first-to-last shortcut overstates it by 2 m. These are fixture calculations only. No BAR2 seed result, native execution or player-visible improvement is inferred.

## Evidence informing the implementation

- [Epic's UE5 water documentation](https://dev.epicgames.com/documentation/unreal-engine/water-body-actors-in-unreal-engine) separates the island terrain operation from river width, depth, directional velocity and audio. Read the final terrain and the directed pair. Do not rebuild an island from nearest-channel distance.
- [Ryan Brucks at Unreal Fest](https://www.youtube.com/watch?v=w3tTbVNkuwA) describes Fortnite Chapter 2 world building. This is historical workflow context. [Fortnite's water tooling](https://dev.epicgames.com/documentation/en-us/fortnite/water-tools-in-unreal-editor-for-fortnite) exposes separate river and island controls. [Epic's LEGO Fortnite release](https://www.epicgames.com/site/news/the-adventure-is-building-lego-fortnite-is-live?lang=en-US) confirms UE5 procedural generation and spatial streaming. These public accounts do not establish a specific shipped braided-river recruitment algorithm.
- [Gurnell and Bertoldi's Tagliamento study](https://iris.unitn.it/retrieve/e3835197-0a24-72ef-e053-3705fe0ad821/Gurnell-Bertoldi_2020.pdf) describes downstream shelter, pioneer vegetation and different species responses within island gaps. Keep the head and tail observations distinct. Do not impose mature forest simply because a sampled bar is dry.
- [Turner and colleagues on changing landscape scale](https://doi.org/10.1007/BF00131534) motivate reporting lost identity separately from matching coarse labels. The sample spacings and thresholds here come from our own preview.
