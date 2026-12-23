# Crystal Motion · Wildwood capture and native baseline

## What changed

Core 40fa3dd06 separated screenshot requests from optical camera ownership in WayfinderLens. It retains genuine Field Camera and Free Gaze optical transitions. The camera and HUD still own their controls. Ordinary walking with the default preference now requests zero motion blur even on a capture frame. This correction preserves the ordinary non-capture view. It does not resolve all reported softness during play.

**Observed on the real editor route.** In ForestLight167 A through F, LiveB, XA, XE, XF and XLiveB, 143/143 Shot frames had final amount .12 and all 8,228 surrounding frames had 0. Each CSV request corresponded to the following rendered frame. The corrected ForestLight168Walk recorded 13/13 shots and 748 other frames at zero over 780–1540. Ten captured first person, three third person. These are deterministic offscreen game views. No packaged or panel qualification is implied.

The original PNGs are in each run’s BookRoute directory under Saved/Screenshots/WindowsEditor. At image 00004, compare the outer grass, left needles and right sapling. The golden light remains. 167LiveB and 168Walk have the same 13 capture ticks, Wildwood snapshot 7a44f0a524e30890, 1336×751 primary, 1600×900 output, TSR and 32 matching samples each of sun, fog, cloud, lens and metering policy. Automatic gain differs by up to .3362%. The cloth gust differs on 449 of 701 samples by up to .037. Treat it as a historical check across revisions.

| Median paired ratio of the 90th percentile SDR gradient after / before | Four walking views | Nine stopped views |
| --- | ---: | ---: |
| Outer 300 columns on each side | 1.1908 | .9998 |
| Bottom 210 rows of those sides | 1.3913 | 1.0005 |
| Centre region | .9987 | .9997 |
| Full inset | 1.1028 | .9999 |

This describes increased local contrast. It is not a percentage estimate of sharpness, a perceptual threshold or a speed measurement.

## Native sequence

Core's closed ForestLight168Native recorded 162 original images, all three intervals contiguous internally, with matching 1600×900 primary, secondary, output and backbuffer. The game reported 1/60 s simulation steps, dynamic mode 0, AA4, history request 200% and 16 samples, depth-of-field quality 0, intentional blur 0, fog history .90, sun 4564.6 K and scattering 1.54725. The isolated editor run explicitly bound the cape motion material. It is SDR and offscreen. There is no display or frame-generation receipt.

| Original images | Rendered frames | Action | Instrumented backbuffers/s |
| --- | --- | --- | ---: |
| 00000–00053 | 953–1006 | Rear walk with cape | 4.81 |
| 00054–00113 | 1280–1339 | First-person walk | 5.62 |
| 00114–00161 | 1608–1655 | Approach, brake, settle | 5.54 |

Open [CrystalReplay](../../../Tools/Radiance/CrystalReplay.html) locally beside the existing D drive evidence. It decodes a single selected segment, offers original size and frame stepping and reports skipped playback frames. Browser timing tests used a simulated clock. The camera continues to move after forward speed reaches zero on 1627. At the trailing side of the right dark trunk, median 10–90% code transition widths were 1.80, 1.70, 1.64 and 1.52 pixels across approach, brake, settling and late frames. The 20–80% widths were 1.18, 1.13, 1.14 and .88 px. The dark deficit two pixels behind that edge peaked by phase during braking at 2.22% of the local contrast. Bark, lighting, sample phase and lens movement affect these measures. They cannot prove a persistent ghost. The separate wind history report (`CrystalWind.md`, unavailable in this revision) covers mixed depth and the limits of three stationary screen probes.

## Reproduce or compare closed evidence

From a checkout with the Radiance returns and the evidence root on D, use these read-only checks.

```text
python -B Tools/Radiance/CaptureBlur.py --archive D:/UnwrittenLands/Evidence
python -B Tools/Radiance/CaptureDelta.py
python -B Tools/Radiance/CrystalWalk.py 60 ForestLight168Native
python -B Tools/Radiance/CrystalSites.py ForestLight168Native
python -B Tools/Radiance/CrystalDetail.py ForestLight168Native
```

For a paired comparison append `--compare RUN --axis tsr` or `fog`, `scale`, `aa` to CrystalDetail. Retain the original W, V, stop schedule, simulation clock, actual view poses, weather, world, exposure policy, cape and diagnostic settings. Reject any changed inputs. Compare same-step regions and inspect the original frames at normal speed. Measure performance on separate runs without readbacks or frame saves. Do not use instrumented wall rate for a frame-rate recommendation.

## What is still open

* At the installed 5.9 history request, if effective at twice output width, the per-history-pixel sample budget is 16 / 2² = 4. In TemporalSuperResolution.cpp around 3359–3363 that makes the velocity clamp amplitude zero at 4 and .5 at 2. TSRUpdateHistory.usf around 1267 still allows high-contrast stability to raise the cap. The actual blend also depends on rejection, alignment and reprojection. The setting is not a fixed history blend. See [Epic’s TSR reference](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-in-unreal-engine).
* Run the clamp 2 comparison alone, then .70 fog weight alone. Preserve the light and current fog density. Pair Auto, 75%, 85%, native AA off, FXAA, TAA and a higher primary separately. The user’s ordinary settings are unchanged. No quality default should be chosen from these isolated stills.
* The separate stationary camera experiment still needs Core integration of StillPose.h after the last ordinary frame. Use both -RadianceStill and -WoodlandSample with the existing 60 Hz editor gates. CrystalHold.events(False) or its True calm control replaces the suffix. Keep the wind edit separate because it also changes cloud travel. The reader checks 79 settling frames and 60 deliveries. The stock view lock also freezes render time.
* A separate proposed CaptureKinds.events() route replaces the 24 Hz suffix with quick O, Shot, bounded movie and high-resolution output in each perspective. UE 5.9 UnrealClient.cpp around 1657–1722 disables the motion blur show flag and forces LOD 0 on the high-resolution dummy viewport, then restores the gameplay settings. That path cannot stand in for a same-renderer supersampling trial. The reader verifies delivery and ordinary views only. Explicit blur, reduced motion, Workshop, actual optical states, machine, line, water, display, clean timing and owner acceptance remain separate trials.
