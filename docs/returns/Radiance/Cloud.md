# RQ06 · Cloud travel when solo tuning changes

## WayfinderDeep diagnostic

For a completed `-WayfinderDeep -RadianceReview -RadianceCloudEdit` isolated offscreen run, use `python -B Tools/Radiance/CloudEdits.py <log>`. Require one linked material, the seven ordered RAD_CLOUD_EDIT records with oldFront and newFront, Wayfinder tuning and timeout success, then normal exit. For just the older c80435ed schema use `--legacy`. That mode cannot independently distinguish multiplier and rise commands producing identical travel and reports front_fields false. Never mix schemas or combine runs.

Check drift +.1, multiplier +.1, rise +1, section restore, base strength +.5, bearing +5° and original air restore. The initial four edits share a clock, as do the last three. The clock may advance between batches. The independent position is the sum of displacements between changes. Compare that with the reported post-edit position plus offset, then check the predicted RG after authored gain and local clock conversion. Report raw jumps and residuals in nominal seconds. An empty travel_sensitive list means that multiplier and rise edits did not exercise a travel discontinuity. Repeat those controls under an active front. The checker cannot establish a later material write, actual shader displacement, visual continuity, profile persistence or frame time.

## Held Wildwood comparison

The separate RQ06 route leaves the menu closed. Use the normal disposable editor BookRoute profile, 24 Hz simulation, 1280 × 720 and the arguments from `python -B Tests/Equipment/RadianceWalk.py RQ06 --frames`. Pass the second output line to the CSV command injector. Repeat in another clean profile with `-RadianceCloudBaseline` to use the old edit behavior. Both runs start from the same wind and use a fixed review exposure of −4.5 EV. Check the actual meter, highlight clipping and viewpoint before drawing conclusions.

Keep all 240 frames, 960–1199, and the complete log. Run `python -B Tests/Equipment/RadianceWalk.py RQ06 --verify <screenshots> --log <log>` for each. The verifier checks the live game-thread material parameter, including blue and alpha, against integrated XY travel at each tick. It uses the actual edit timestamp between samples. It requires the same view, a fixed meter every 24 frames and stable eye gain. This cannot verify the rendered shader by itself.

Inspect the sky edge, ridge and shadow before each edit, on its first affected frame and through the next hold. Drift changes at command 992, bearing at 1040, drift stops at 1088 and controls restore at 1152. Keep the weather continuous across each change. Compare the size of the sudden shift within each run. The paths diverge after the first edit, so whole-frame subtraction across runs is inappropriate. If the selected view lacks a visible edge or a shadow, retain that limitation. Neither this run nor the seven menu edits measures frame cost.

## Source comparison

On Core `6296668d`, WindFront.cpp multiplies accumulated travel by the current base vector and cloud drift. CoastClimate.cpp also derives travel from wind multiplier and rise duration on the ordinary front. WayfinderTuning.cpp lets a solo developer edit all four controls and restore the section. A late edit therefore changes where the pattern would have been throughout the session. The separately integrated weather profile already preserves travel when changing its own wind target.

Run `python -B Tools/Radiance/CloudTravel.py <Radiance146N.log>`. The archived Wildwood run supplies only the actual linked material vector, Layout_WindControls (1,1,.5,.333333). Times, live edits and clocks below are fixtures. One equivalent second means the length of one second of nominal material XY travel at wind (6,2), drift 1 and steady weather. No shadow distance, shader clock, game image or speed in metres is inferred.

|Single edit after 600 s|Existing jump in equivalent seconds|With phase carry|
|---|---:|---:|
|Drift 1 to 1.1|60.000|0|
|Strength +0.5 m/s|47.434|0|
|Bearing +5°|52.343|0|
|Drift 1 to zero|600.000|0|
|Wind multiplier 2.1 to 2.2, front started 300 s ago|17.790|0|
|Rise 7 to 8 s, same front|0.330|0|
|Rise 7 to 8 s, 3.5 s into the front|0.088|0|
|Rise 7 to 8 s, held profile travel 720|0|0|
|Drift 1 to 1.1, same held profile|72.000|0|

**Independent reference.** Sum only the displacement between edits, with the previous edited controls in force until the next edit. For the rising-front fixture integrate the smoothstep with two-point Gauss quadrature. Compare against adding the old XY product minus the new one to a transient offset at the same clock. Form each product from wind times drift times the current unmodified travel. Apply the authored length and local clock division to the corrected product once. Preserve B and A. Recompute both sides for rise and multiplier edits, even if base wind and drift are unchanged.

With three paused edits, 60 seconds stopped, resumption, steering and restore, maximum error from the displacement reference was zero at double precision in this fixture. With float parameters and clock the maximum error was 0.000037 equivalent seconds. During a ten-second zero-drift hold at 60 Hz the model wandered by up to 0.000089 s at 600 s and 0.002784 s after four hours. Check real material time and any wrap independently. The late-edit reference precludes freezing a previously nonzero material vector at zero drift because its local clock still advances.

**Integration.** Genesis Core owns the solo edit and restore sites, actor offset and material application. Keep existing paths for unedited worlds, network play, clock resets, inaccessible materials and invalid inputs. Discard offset on world replacement. No new weather, rain, particle, audio, save or replication state. The tool is offline and can be omitted. After a real correction, check an empty hold at a ridge, then change drift, bearing, multiplier and rise independently at rest and mid-front. Compare same-clock coordinates and first resumed clock against this oracle. Check shadow and cloud visually with exposure held. Test profile tuning, restore and relaunch. Measure CPU and material updates separately, especially during a stopped hold. No native, timing or display claim.

[Guerrilla's Nubis talk](https://www.guerrilla-games.com/read/nubis-authoring-real-time-volumetric-cloudscapes-with-the-decima-engine) frames animation and transitions as production cloud-authoring requirements. [INRIA's Lagrangian texture work](https://rex-radar.inria.fr/report/2011/artis/uid65.html) motivates checking actual displacement over time. The comparison here uses only the project's uniform material vector. [Epic's cloud documentation](https://dev.epicgames.com/documentation/en-us/unreal-engine/volumetric-cloud-component-in-unreal-engine) separates the cloud volume from its lighting and surface shadow controls. A continuous material coordinate alone cannot establish consistent valley illumination.
