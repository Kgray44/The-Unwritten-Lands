# RQ01 display scaling and visibility

## Graphics selection review

Core's `b33d3219` and `b1b06786` need separate player-control checks. In the same isolated standalone editor review, add `-RadianceScale` to `-RadianceReview` and use the existing private saved directory guard. Every submitted main family records requested scale, console priority, desktop mode, caps, pixel multiplier and TSR thin-geometry inputs on the game thread. No forced screen percentage for testing player choices. The review does not set any console variable or write the settings. Omit the switch for clean timing or rollback. Public headers only. Use the current `Raster.py` and `Motion.py` dependencies.

`python -B Tools/Radiance/ScaleReview.py <log> <first> <last>` groups consecutive observed states. It requires the matching view and buffer, separates cuts and transitions, and retains divergent frames. Values of −9999 and priorities of −1 mean unavailable. Priority is the high byte of the CVar flags. Values above 2 outrank scalability here. A higher priority override can yield the desired dimensions while making the player control ineffective. A requested automatic scale may coincidentally be full size at 720p. Verify the requests and measured dimensions separately. The thin-geometry flag describes the desktop TSR request only. Confirm pass execution with the renderer separately.

Use 2560×1600 for the first private comparison. Check discarded edits, then Apply for Auto, 75%, 85%, Native and Auto again. Expect 1507×942, 1920×1200, 2176×1360, 2560×1600 and 1507×942 with the unmodified desktop curve. Repeat after reopening Graphics, a quick preset, a scene transition and restart with that same private profile. Separately check a stronger override and a video confirmation rollback. A record without a settings action, actual render or subsequent load cannot establish persistence. These checks are pending in Unreal.

`python -B Tools/Radiance/Raster.py <146R.log> <146S.log>` checks the 958–1245 interval against per-view dimensions and output buffers. Use the two completed private Wildwood cape trials with the original action schedule. It rejects mismatched controls, multiple views and incomplete tracks. This analysis is independent of the paired PIE Observatory, which requires its own host and peer journal. It changes no runtime settings.

## How the desktop chooses its input size

In installed UE 5.9, `Scalability.cpp` at 535 leaves the project default alone for resolution quality zero. `GameViewportClient.cpp` at 2004 uses the static heuristic when applicable. `LegacyScreenPercentageDriver.cpp` at 216 selects manual input for a positive screen-percentage override. Otherwise the desktop default uses display resolution. `BaseEngine.ini` defines 16:9 display → rendering heights of 720 → 720, 2160 → 1080 and 4320 → 1440. The heuristic interpolates between **pixel counts**, then takes the square root of their ratio. The replay uses a single unconstrained desktop view, unit pixel multiplier and secondary scale, no editor override, caps or dynamic scaling. Actual measured rectangles take precedence over a prediction.

At 2560×1600 the stock prediction is 1,417,600 input pixels before rounding, 58.83% on each axis. Rounded primary 1507×942 matches 146R in all 288 frames, 34.66% of the output area. 146S recorded the explicit 100 override and measured 2560×1600 for primary, secondary, output, target and backbuffer throughout. Both logged TSR history percentage 200. This setting is independent of the input percentage. See [Epic's screen percentage guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/screen-percentage-with-temporal-upscale-in-unreal-engine) and [TSR feed and convergence](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-in-unreal-engine).

The ordinary 145 log identifies `a35f24b7` and desktop 2048×1280. At inspection the saved borderless profile reported 2048×1280, resolution quality 0, dynamic resolution off, AA quality 3 and HDR off. The stock prediction at that size is 1379×862. No per-view record was available from that session. The owner's actual primary size remains unverified. Preserve the profile. A separate default and 100% comparison at that output is the closest control.

## Same units and missing observations

Project each velocity residual into output pixels using each axis's measured ratio. Use a common .5 output-pixel deformation threshold and separate dropped coverage. These are measurements of projected motion at the primary pixel centre expressed in output units. No pixels after reconstruction are read by this tool.

|Condition|Valid moving vectors|Median / p95 output px|Interrupted points|Centre-depth agreement on stop|
|---|---:|---:|---:|---:|
|146R scaled|384|.139 / .893|9|21 / 330|
|146S full|383|.089 / .549|30|15 / 330|

Local gust differences reached .016. Jitter patterns change with primary size. This comparison cannot establish an equal material path at every pixel. At 1039, 1049 and 1076, R had a reset of all three tracks with consecutive centre-depth agreement and no reported physical reset. The distances between the observed vector and the jump in recorded projection were 7.11–26.70 output pixels. These interrupted points have **no valid pair** and are excluded from the error distribution. S has ten interrupted frames with no reliable two-frame depth match at any of the three points. Investigate visibility timestamps and other optical reset causes before changing policy.

At stop, 310 of 330 S samples had foreground geometry over 20 cm nearer than the target. The reversal turns the character toward the camera, also visible in 146N frame 1200. Keep this occlusion case and add a forward sprint to full stop in rear view before drawing conclusions about settled fabric.

For Core's new RQ01Stop control, run `Raster.py <one-trial.log>` after validating the route. It accepts a single input size without a second arm. Phase totals keep the same frame boundaries in both routes. Frames 1091–1135 are the transition. Report the observed signed speed range along the initial camera yaw, depth coverage, valid moving samples, interruptions and output-space residuals in each phase. The stop window includes deceleration in RQ01. Use the motion record to identify rest. Never compare RQ01Stop with RQ01 as a resolution-only change.

## Separate timing condition

146P and 146Q used the same 1,360-row private CSV route, system resolution 2560×1600. Select one-based rows 958–1245 of each. Check Y, Shift, W, S press/release edges at 993/994, 1049/1136, 1050/1090 and 1091/1135. Median and nearest-rank tails in milliseconds follow. The clean CSV files have no direct scene raster or isolated cape GPU timer.

|Run|Frame p50 / p95 / p99|Over 16.67 ms|GPU median|TSR median|Shadow depths median|
|---|---:|---:|---:|---:|---:|
|146P control|18.988 / 22.486 / 32.170|270 / 288|18.161|2.916|3.557|
|146Q cape|18.897 / 22.802 / 30.622|273 / 288|17.992|2.877|3.550|

One pair gives no evidence of sustained 60 Hz, an isolated speed gain or the cost of full resolution. A full-resolution default would raise the primary pixel count about 2.89× at this output. Measure a clean full-input run and actual player view before proposing any settings change. Withdraw the offline tool without touching the game.
