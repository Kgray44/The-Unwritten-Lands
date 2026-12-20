# RQ04 and RQ06 lighting inputs

## RQ09 moonlight follow-up

After `b49e2ac0`, the same guarded field review inspects atmospheric directional components registered on AIsland as well as placed lights. `Moonlight.cpp` creates a transient component at index 1. Iterating only ADirectionalLight actors missed it. The key can remain registered when its intensity drops to zero. Index 0 and 1 may both be active during changes. [Epic's atmosphere guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/sky-atmosphere-component-in-unreal-engine) explains the two light slots. The local source determines which one belongs to the island.

Run `python -B Tools/Radiance/Night.py <log> <first> <last>` for a single uncut game view. Each field sample now logs the submitted view meter, key ownership and any available cloud scalar values. Unknown authored parameters remain absent from the result. The tool reports active light inputs, not rendered shadow coverage. Keep alignment with `RAD_LIGHT` and the actual player frames. The user's saved presentation and existing daylight curve are untouched.

In the source defaults, the Moonlit Waters face approaches moon amount 1. The sun intensity tends to zero and the island key to .17 at elevation 11°. Check the submitted meter against the authored night bounds −2 to −1, adaptation speed down 2.2, local shadow contrast .67 and shadow gamma W 1.14. The default coverage input is −.37 and density .006. Log differences from overrides. The older 052-NightStart log recorded face 4 settled with air .38 and swell .69. It has no component, pre-exposure or meter evidence. A standard Wildwood evening changes the sun without independently activating this face. Verify a moonlit forest location with Core before counting RQ09.

Three portable tests cover the night, mixed and returning daylight states, a separately placed second light, missing material inputs, ambiguous index and gaps. No native trial yet. Withdrawing this follow-up leaves the existing light interval and scene-color code intact.

Private source against `021383e0` after the cape diagnostics. No renderer, weather, world, shader, camera or setting edits. `python -B Tools/Radiance/FogGap.py` uses the Spire replay in `1bda99ee`. Run `python -B -m unittest discover -s Tests/Radiance -p TestField.py` for the controls.

## Moving opening

A fixed cross section 12 m from the eye and 6 m below two modelled tips, measured along the light path. Orthogonal sample row, 90° horizontal FOV, 10 cm initial gap, no camera motion. The seven-second wind rise gives a 6.90–42.98 cm opening. Integrate the fraction of a uniform .5357° solar disk visible through both edges. Compare one jittered sample per cell against 96 subcell samples at each instant. Four starting phases, 48 warm-up frames. Steady exposure and normalized direct light isolate the effect of history. Hold the first opening separately to measure static noise. This is a one-dimensional model. No absolute brightness, depth integration, VSM, rendered rays, GPU timings or player result can be inferred.

146C logged an 8-pixel grid and 128 slices. UE5.9 defaults in VolumetricFog.cpp use .9 history and a base-2 X offset. VolumetricFog.usf blends valid history after adjusting pre-exposure and rejects invalid history. An uninterrupted step takes 22 frames to fall below 10% at .9 and 11 at .8. At 24 Hz that is 917 vs 458 ms. The 8-pixel grid subtends 15 cm at 1280 wide and 7.5 cm at 2560. With 128 slices the nominal full grids are 1,843,200 and 8,192,000 cells for 1280×720 and 2560×1600. Halving the pixel step multiplies both counts by four. These counts exclude allocation padding and dynamic resolution.

|Width and Hz|Moving p95 absolute error .9 → .8|Worst static cell SD .9 → .8|
|---|---:|---:|
|1280 at 24|.2447 → .1586|.0294 → .0592|
|1280 at 60|.1284 → .1043|.0291 → .0588|
|2560 at 24|.3471 → .2076|.0247 → .0493|
|2560 at 60|.1808 → .1082|.0245 → .0489|

Lower weight reduces lag but adds stationary noise. .65 is worse than .8 on both metrics at 1280 and 60 Hz. Keep defaults. First determine whether the fog volume and shadow inputs are active. Test .8 only in an isolated fixed-view comparison with a repeatable opening, a closed region and a stationary trunk. Separate this from cloud movement.

## Native observation for Core

Add `-RadianceField -RadianceReview` to the existing private standalone Development Editor offscreen Waymark review. Omit both for clean timing. One game-thread sample every 24 main-family frames, within the existing bounded review. Four actor-class scans, scalar and CVar reads only on those samples. Field metadata alone adds no readbacks. The cost is unmeasured. Omit the field flag to disable.

Match RAD_FIELD and its RAD_FOG, RAD_SUN and RAD_CLOUD rows by frame with RAD_VIEW. Check the relevant actor counts before comparing. Missing, ambiguous or late observations require inspection. A configured pass still needs a GPU event and matched images. Confirm both volumetric enable switches, positive range, sun shadow flags, cloud map extent, scale, strengths, temporal settings and final exposure. Hold weather and forest identity. Place the sun outside the frame, verify clear adjacent air, branch occlusion, a moving projected edge and the corresponding surface response. Repeat across the valley with the actual cloud opening. Observe under moonlight separately. Preserve V4 materials and V7 particle budget. No new emission or weather feed.

[Epic volumetric fog](https://dev.epicgames.com/documentation/en-us/unreal-engine/volumetric-fog-in-unreal-engine?lang=en-US) motivates the history and stationary controls. [Wronski's SIGGRAPH fog presentation](https://www.advances.realtimerendering.com/s2014/wronski/bwronski_volumetric_fog_siggraph2014.pdf) motivates measuring shadowed in-scattering through real gaps. [Spatiotemporal Blue Noise Masks](https://research.nvidia.com/publication/2022-07_spatiotemporal-blue-noise-masks) motivates measuring temporal noise independently of mean error across sampling phases. No sampling sequence replacement was made. [Epic cloud rendering](https://dev.epicgames.com/documentation/unreal-engine/volumetric-cloud-component-in-unreal-engine) distinguishes atmospheric and surface cloud shadows and their resolution cost.
