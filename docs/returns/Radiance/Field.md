# Wildwood motion and light

Private RQ04/05 controls on Core `582c870f`. No native, asset, world, camera or player change. Run with Python, NumPy and Pillow. Omit these tools to withdraw. They add no runtime work. Results below are local and carry no timing or release credit.

## Spruce motion

`python -B Tools/Radiance/SpruceMotion.py` checks the spruce HLSL signature and samples 64 flexible vertices from Arbor's authored Spire LOD0. Sunleaf preserves Bough's motion. In 146C the game reported the Sunleaf path, 13 wind materials, crown flex 1 and 8,922 parents. The replay is a controlled instance, independent of the archived tree transforms, visibility and actual material permutations. Camera horizontal FOV 90°, 1280 wide, 12 m from one upright unit instance, random value .37. No jitter, occlusion, culling or LOD change. The paired error is the distance to the previously displayed projection. All values in pixels.

|7 s input|24 Hz p95 / maximum|60 Hz p95 / maximum|
|---|---:|---:|
|Steady 6,2 m/s|0 / 0|0 / 0|
|Default non-climate wind rise to 2.1×|.0134 / .0200|.0054 / .0079|
|Synthetic gust envelope .1 to 1 over 5.5 s|.0186 / .0260|.0075 / .0105|
|Synthetic server offset step +50 ms|0 / .4010|0 / .4369|

Each row compares the previous clock with **current** wind, envelope and offset against the previous display. Keeping the prior parameters too removed the model error to numerical precision over 10,752 and 26,880 pairs per case. This is a consistency check of the same function. It cannot establish UE velocity or the occurrence of a time correction in gameplay. Projected errors scale with width at fixed horizontal FOV. The source model uses double precision and pre-import vertex colors. A real material can quantize them.

Installed UE5.9 `FHLSLMaterialTranslator::GameTime` selects the previous clock for the previous evaluation. `AIsland::ApplyWeather` sets Wildwood's Wind, Wetness and Epoch on each MID. Wetness drives shading. Epoch is server minus local time. Cloth's sampled gust includes a spatial front, so substituting it for Wind.z would count the front twice. Keep the separate LivingLandscape update cadence out of this control.

[Epic's Previous Frame Switch](https://dev.epicgames.com/documentation/en-us/unreal-engine/utility-material-expressions-in-unreal-engine) distinguishes the clock from externally driven parameters. [Fortnite's tree rendering account](https://www.unrealengine.com/tech-blog/bringing-nanite-to-fortnite-battle-royale-in-chapter-4?lang=en-US) demonstrates the cost of per-vertex wind computation. Keep the existing shader. A second weather model or a second wind evaluation per current vertex is unwarranted here. If a native failure tracks a parameter change, test switching only Wind and Epoch inputs in the previous evaluation of one duplicate spruce master. Use the last visible values per MID, coalesce submissions, invalidate on cut, missed display, rebind, reveal or LOD transition and check shadow cost. Never add the camera or rigid displacement a second time.

## Earlier light holds

`python -B Tools/Radiance/ForestLight.py <archive-root>` verifies V4's 118-WildwoodWalkSunNoon and Cloud optics, canopy, surface, litter binding and lighting records and prints RGB fingerprints for frames 15–16 and 19–20. These are older 1,608-parent runs, snapshot `f369b846551a948a`. Noon and Cloud have different illumination. Compare the two images in each hold privately before comparing distributions between profiles. They are separated by 14 engine frames, so these are exposure and motion search areas only. No claim of consecutive-frame stability.

The six full rectangles from V4 `d7db5063` contain 69,877 sites per profile. No channel reached 250 in either sample of any patch. At noon the lit patch and shadow median weighted RGB codes were 157.95 and 35.36. Under cloud they were 156.23 and 91.83. The within-hold 95th percentile absolute difference in the lit patch was 1.07 codes in both profiles, against 50.82 and 17.92 in shadow and 68.84 and 52.75 in spruce. These weighted 8-bit codes are not linear scene luminance. No cause, highlight recovery, native resolution or display transfer is established. Do not darken the whole scene based on these frames.

Core's next pass should retain one current signed forest, optics, weather and fixed camera through consecutive stationary and changing inputs, log actual Wind/Epoch and exposure, and compare depth-visible tip projections with velocity and [reprojection visualization](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-upscalers-in-unreal-engine?lang=en-US). Separate shadow edges, openings, sky and stable trunks. Then walk from shade to sun and back. Repeat with the actual output size and measure clean GPU, VSM and memory cost separately. `python -B -m unittest discover -s Tests/Radiance -p "TestField.py"` covers held pair rejection, clipped channels, history coalescing, calm, far fade, scaling and both frame rates.
