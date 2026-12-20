# Four-toe feeding impressions

In the private Den149G 1280 × 720 close view the four heels and seven cuttings spanned 48.117 × 74.711 and 48.644 × 73.476 pixels. They remained difficult to read against blades and light soil. Those spans and the collision checks do not establish legibility. The original sign also used only three toe marks.

Use the [Missouri Department of Conservation track reference](https://mdc.mo.gov/discover-nature/field-guide/eastern-cottontail-cottontail-rabbit) for the four indistinct toe impressions. This is a stationary feeding patch, not a bounding trackway. The outside impression is shallower, the inner two extend farther forward. The relief suggests compressed soil by a dark low centre, sloping normals and a light broken edge. Keep natural occlusion, all current blades and the same signed patch. This does not cut terrain, flatten grass, replay steps, add colliders or move habitat.

Only on the existing private installed 454 walk with signs and `-WarrenReadTracks`, add `-WarrenRelief`. Compare to the unchanged close walk, same build, profile procedure, display and lens. The option affects 2712963596 only. Use on both processes. Keep the earlier camera and all restore qualifications. At the stationary downward look after entry, compare the two feeding photographs at native size. Check the pair of longer rear marks, shorter front pair, irregular edges, four toes including faint outer mark, and clipped stems. Reject bright outlines, apparent hovering, bleeding through foliage or remaining unreadability. No change to the release.

```
python -B Tests/Wildlife/TestRelief.py Offers.csv WildwoodMixedCm.bin --fixture Den149G.log
python -B Tests/Wildlife/TestRelief.py Offers.csv WildwoodMixedCm.bin --compare CONTROL.log RELIEF.log
```

The first run checks signed ground, sample anatomy and a synthetic receipt on each prior visit. The second requires both real visits on the registered variant, all sixteen submitted toe centres on screen and clear of blocking geometry, matching heel and stem spans within two pixels, unchanged resident, feeding pattern and ground. The timed camera checks are confined to the existing close sign photo.

**Offline PASS.** All twenty outline polygons separate. Model centres sit 1.5 mm above the soil and highest rim is 4.10 mm, edges return 1.3 mm into the plane. The light rim minus centre in quantized linear vertex luminance increased from .1024 to .2685. Same seven stem draws and 406 vertices, 596 triangles versus 608. Fourteen altered receipts rejected. **NOT RUN** in Unreal or the package. The projection and colour checks do not model the rendered material, weather, foliage or actual readability.
