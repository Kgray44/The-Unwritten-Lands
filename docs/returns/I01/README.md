# Wayfinder · Front Door and field book

The independent branch started from 39db314 with journey and sampling API 5eb6d0a. Genesis integrated the first delivery b2c7e61 (PR #3) as dc969ee. The follow-up incorporates bb334cb, the 029 and 030 coast through 2dcded7, Core's 031 admission and meadow change dc2ae6d, the 032 creek, the 033 estuary and the 034 Observatory API through 33f2cfb. It retains Core's default HUD, keybinds, field guide, wading, daylight and shoreline changes. Changes relative to that base are under `Source/UnwrittenLands/UI` and this return. No map, asset, settings file, level, saved journey, controller, worker or package changes. No new dependencies beyond the existing Engine, Slate and SlateCore modules. Native Slate, a Blueprint-editable HUD, a transient per-camera modifier and an owning local-player subsystem.

| Slice | Implementation | What to check |
| --- | --- | --- |
| I01 | WayfinderHUD, Menu, Style. The live first view uses the island's open-water reference if it clears the terrain. A bounded search follows the beach out to water at least 60 cm deep. If that fails, the current camera stays active. A single view, no extra scene render. The field book releases sprint and pressed keys. | Solo arrival runs in real time. F10 and controller Menu reopen. In game Escape can also open. Arrow keys, Tab, D-pad or left stick move focus. Enter or A selects. Esc, B or right click goes back. Closed menus restore game input and undo only their own pause. Split-screen menu disabled. |
| I02 / I06 | WayfinderInstruments. Immersive, Explorer and Expedition. Bearing uses +X north toward +Y. Wind is a **toward** bearing. Gust bars compare 15 m upwind, here and 15 m downwind. Rain and wetness are normalized fractions. Ground and sea surface in metres from island datum. The creek reports horizontal speed in m/s and depth in cm. | Sampled no faster than once per 150 ms of local real time, using server simulation time for the measurements. No measurements fabricated outside valid terrain. Existing guide, clean view, inspection, gusts and clean camera capture remain available. |
| I03 | WayfinderOptions, Video, Preferences and Lens. Master, wind, surf, rain and steps/splash trims, ten quality groups, presets, display mode, resolutions, cap, sync, perspective, FOV, follow distance, blur, daylight, look, inversion, additional right-stick dead zone, Core keybinds, contrast, scale, grid and reduced menu motion. | Left and right adjust values. Apply and cancel operate by page. Video changes have a 15-second reversion timer. No automatic quality or resolution change. Quality reset restores entry values. Device audio and graphics are standalone-only. Wave trims follow actual local sound assets. The walking camera adjusts combined input after mapping, favoring mouse on mixed frames. |
| Developer | WayfinderDeveloper, Tuning and Performance. Development-only. Host weather commands, Five Faces, wading, local gusts, frame timing and showcase view. Solo tuning covers 23 adjustments on Windward across waves, spray, wind, cloud drift, lighting, transitions, ambient sound gain and a local palette preview. | Values take effect in the matching simulation state. Restore each group to its initial session values. The inspector lists declared editable fields read-only. Keep assets, recipes, geometry, collision, shared movement and creation-time lighting parameters in Unreal Details. No arbitrary object edits or seed export. |
| I04 / I05 | WayfinderMenu and Notes. Save, newest, previous or selected earlier waymark, new journey with confirmation and Core results. Four entries per journal page. UTC timestamps. Compatibility checked by Core on load. Notes are private, append-only, local across journeys. The album lists numeric ScreenShot PNG captures from the local game screenshot folder. | No alternate slot reader. The dated row does not prove compatibility. Cancel before dispatch. No progress bar for synchronous work. Unknown or corrupt preferences remain untouched. No deletion or migration of saves. |
| I07 | WayfinderPhotography and Lens. Set FOV, focus, iris and exposure. Frame the scene with arrow keys or D-pad. Space / X toggles the grid. Enter / A captures. Add the verified filename, view and local observations to a note. Reopen a photograph by selecting it in the Journal. | Rotation stays local to the transient POV. Clean capture goes through the existing controller. Leaving the lens restores optics. Depth of field depends on rendering quality. The album decodes one selected PNG synchronously. Limits are 32 MiB, 8-bit RGB or RGBA and 9,437,184 pixels. Unsupported images remain untouched. |
| I08 | Journey Together reports the actual session and player count when connected. Solo includes an availability explanation. Multiplayer never requests a pause. Host exit warns of disconnects. | No account, server list, LAN/internet admission or new session transport. Core owns host/join and disconnect behavior. |

## Activation and rollback

Core's Horizon mode in bb334cb selects AWayfinderHUD. Keep its activation, bindings and Slate dependencies. Use the isolated test override only on a matching build. Revert only the UI diff against 33f2cfb to return to the 034 UI without losing the creek readout. For a direct landing use `-WayfinderSkipFront`. To remove the whole adapter Core can select AWaymarkHUD and retain the UI source for the Core keybinds bridge. Do not remove files individually from a linked build.

Run one preview at a time. Use an ordinary solo landing, input, J gusts, H guide, both cameras, display cancel and clean photos in combined smoke. Repeat with a listen pair for per-player controls. Keep the authoritative host checks. Core owns this integration and packaging. No Wayfinder package was requested or launched.

Settings are in the local Saved/Wayfinder player directory. v5 reads v1–v4, including Core daylight, and writes only on Apply. In the integrated build the newer file is separate. Older builds keep their previous settings. Changes made after the first v5 save do not synchronize with older versions. Engine video settings use UGameUserSettings. Nothing is stored in UWaymark. Local notes and photographs stay in Saved. No templates, logs, personal paths or private captures are included here.

## Reproduction

Use the shared UnrealLease from guide 23 and a native Win64 Development Editor build. Run a separate UnrealEditor process with a **fresh isolated** profile per trial. Never target a player folder.

```text
UnrealEditor.exe <project> /Game/UnwrittenLands/Worlds/Maps/L_Windward?game=/Script/UnwrittenLands.WayfinderMode -game -RenderOffscreen -unattended -NoLiveCoding -NoSplash -SaveToUserDir -UserDir=<test-root>/WayfinderTest-<id> -WaymarkTest -WayfinderReview -abslog=<log> -windowed -ForceRes -ResX=1280 -ResY=720
python -B Source/UnwrittenLands/UI/Tests/WayfinderAudit.py <route> <log> <profile>
```

The actions route needs no extra switch. Use `-WayfinderPages` for pages, `-WayfinderOptics` for optics, `-FiveFaces` for faces, `-BindingReview` for bindings, `-WayfinderOptions -AudioRenderOffscreen` for options, `-WayfinderDeep` for deep, `-WayfinderExtras` for extras and `-WayfinderProfile` for profile. The offscreen process must inherit UNWRITTEN_REVIEW_ROOT via the current primary UnrealLease entry point. A GENESIS_REVIEW YIELD or a missing success marker defers the run. The opt-in lens route requires two distinct clean shutter files, then returns to the walker. Review screenshots directly. Engine exit alone does not pass a route. Keep ordinary play separate from the isolated acceptance profile described below.


## Developer coverage

| Where | Editable during play | Scope |
| --- | --- | --- |
| Weather controls | Daylight reversal, wind front or active profile wind controls, rain target and quick changes | Host |
| Five Faces and wading | Select an authored profile, confirm depth changes | Host, changes affect everyone |
| Waves & spray | Swell gain, choppiness, spray density, onset and daytime water reflections when supported by the material | Solo session |
| Wind front | Wind and swell multipliers, wind and swell rise times, cloud drift | Solo session |
| Light & transitions | Evening elevation, turn and duration, moon lux, profile and wind durations | Solo session |
| Air & sound | Base wind strength, toward bearing and world ambience | Solo session |
| Menu appearance | Slate, paper, brass and opening fade | Local preview in solo |
| Gust comparison and reference view | Toggle live gust comparison, advance a Showcase viewpoint when in Showcase | Local |

Values consumed when building an island or initializing a light, asset choices, collision, shared locomotion and save recipes remain in the owning editor tools. Inspect live properties enumerates the project's exposed player, island and HUD fields, with the active character response and dimensions. Nested objects and arrays are summarized. No seed, arbitrary object writes, raw paths or console command execution. Adjusting the base wind immediately changes the reference for weather profiles. Profile lighting may supersede individual settings. Opening fade is visible the next time the book opens. The temporary tools compile out of Shipping. Core owns the authored daytime water glint and grass clearance trials. The solo daylight preview changes only the running island. Grass placement is inspected in the book and authored in Unreal.

There is no current voiced subtitle track, head-bob or camera-shake system to adjust. Existing caption timing, binding system and controller recovery shortcuts are Core's. Keybinds cover keyboard and supported mouse inputs. Session hosting, joining, disconnect reporting and companion actions still require Core facilities. For these features request an owning-player session adapter with capability flags, session state changes, failure reasons, leave, host and join actions. No address directory or invite service is assumed.

## Performance Observatory integration

WayfinderPerformance.cpp consumes FSummary v1 through Core's ObservatoryAccess.h in 034. Keep that module and the matching EngineSession.h and FrameWindow.h in the target. The Performance page is available in a non-Shipping standalone game world. Only a local Start requests Session(true). A refused start reports a failure. The HUD requeries the module for each visible sample, never retaining its pointer. Core controls its lifetime. This UI retains only display preferences during the session. Revert the UI diff against 33f2cfb to remove the page. No shared module, default, binding or settings schema change.

Settings → Developer → Performance supports explicit start and stop, frame budget, an optional graph in play, a frame report and dismissing the stopped report. The budget line leaves the frame cap untouched. A new capture replaces its window and retains the prior clean mean for comparison. Session-local, no persistence, export, background recording on startup or remote commands. One session on the game thread for this game HUD. Stop detaches O00. The HUD stops its own active measurement on EndPlay. Missing and stale measurements are unavailable. Real zero values are preserved. The report covers at most 512 engine end-frame intervals. Hitches count strict exceedances. Graph spans the latest 60, vertical range zero to twice the chosen frame budget. Windows process working set and system available memory are observations from O00 and expire after 3 seconds while running. The visible page and chart read at most once every 0.15 seconds in steady state. Clean view, guide, capture and open menus hide the gameplay graph.

A photograph flags its window for separate treatment. The clock measures engine cadence. Display, generated, render, GPU and input latency measurements are not supplied. Full event and export integration awaits the campaign's admitted sink. For O10 B14, launch `-WayfinderMeter` for the controls. Use `-WayfinderProfile -WayfinderMeterCost` for three rotated blocks, disabling the 45 fps cap. Each block compares disabled, active hidden and active graph on the same stationary field camera. The separate `-WayfinderCreek` review tests a live crossing sampled from the world itself. The tests require the isolated review flags above. Audit names are meter, cost and creek.

## Review history

- FAIL, resolved in follow-up. Early checks hit a world readiness race, matching the wrong waymark row, a blank menu and a handled Slate text-layout ensure following delayed dispatch. A subsequent intermediate compile also needed the pawn pointer type corrected. CheckShot and journey dispatch now use core tickers outside the Slate timer pass. The shutter explicitly lays out the replacement content at its actual scale.
- PASS on 53daa41. Native Development Editor game, ActionsG at 1366×768, PagesG at 1024×640, DeepG and OpticsG at 1152×720. Verified the no-save state, cancel, new journey, earlier selection, latest, focus, contrast, clean view, tuning restore, 15-second display timeout and clean capture to note. Four routes, 39 PNGs including the clean photograph. Remaining G runs deferred when an active game held admission. The later combined pass supersedes that queue.
- Visual changes after review include the live coastal view, shorter gradient, clearer inactive states, date formatting, a wrapped field-note editor, resolution fallback, remappable hints, a more legible instrument font and restoration of developer changes by section.

- FAIL, resolved. The 18b238a compile flagged a wind bearing that passed a 64-bit integer to a 32-bit formatter. 7eac83e built and passed OpticsH, including two separate camera captures by keyboard and simulated mouse, the album, note entry and return to play. No Slate ensure. The first review showed that shore v3 had moved the original water camera over land. The valid fallback was the clearing. 8e99cb9 searches for the revised waterline once per world. ActionsI and OpticsI passed. The menu obscured the tip of the headland. The next four-line framing change adjusts only the opening yaw when the shoreline has moved.
- PASS on 8e99cb9. DeepI changed and restored choppiness, base wind, wind bearing and ambient gain, previewed a second interface palette, reached the host wading confirmation, exercised lens panning and grid toggling and changed the offscreen viewport from 1152×720 to 960×540. The timer returned to Settings after 15 seconds. Physical monitor mode switching remains untested.

- PASS on eae32c2. Win64 Development Editor, Unreal 5.9. ActionsJ (1536×864) walked through no saves, load and new-journey actions, journal, session, high contrast and Expedition. PagesJ (1024×640) covered 19 screens including audio and all eight settings categories. BindingsJ (1152×720) moved the guide to Q, swapped W and A with confirmation, verified movement, sprint release, keyboard focus and exposure persistence, and reset defaults. OptionsJ (1280×720) applied and re-read the local mix, stick and mouse settings, canceled FOV and display edits, exercised texture reset and restored audio. This used the offscreen audio renderer, without a listening test. FacesJ (1280×640) covered all five light and weather profiles, including reflected sunlight, a squall, a storm and a dark forest. On inspection the first field frame still showed the transient hint. Later reviews explicitly enable clean view for the field frames.
- FAIL on ExtraJ. Follow distance reached 211.2 cm on a 325 cm arm. The test immediately sent a navigation sequence in the same frame it reopened the menu and failed before the first-person view. The revised test opens on its own step and requires Slate keyboard focus before continuing. The inspector now adds speed, distance and angle units.
- PASS on eae32c2. OpticsJ (1152×720) captured two clean photographs, including simulated mouse activation after keyboard, opened the first in the album, appended and retrieved the photograph note and returned to play. No Slate ensure.
- PASS on eae32c2. ProfileJ, 2048×1280, D3D12 offscreen editor game, one stationary camera, live unpaused world, no imposed test cap, 45 settling and 180 retained frames per interval. This measures engine frame deltas. Three menu and three field windows alternate. Process working set sampled at each window end ranged from 3126.0 to 3135.7 MiB. No interval over 33.3 ms in the 1080 kept frames. Immediate CPU call times were 1.551 and 1.769 ms to reopen, 0.376 to 2.603 ms to close. Initial no-op excluded. They do not measure input-to-photon latency.

| State | Mean cadence per window, Hz | p50 ms | p95 ms | p99 ms |
| --- | --- | --- | --- | --- |
| Book | 73.41–78.62 | 12.599–13.555 | 14.018–15.678 | 14.802–16.206 |
| Field | 75.82–79.53 | 12.466–13.085 | 14.029–14.588 | 14.507–26.476 |

The ranges overlap. These short windows and total process samples cannot isolate the cost of Slate, the GPU or a memory leak. This is UI evidence for B14, without an independent performance qualification.

- PASS on eae32c2. PreferencesJ ran UnwrittenLands.Wayfinder.LocalPreferences via NullRHI. Result Success and Automation Test Queue Empty with one test performed. Covered v1–v4 migration, v5 round trip, invalid and future input rejection and preservation on failure.

## Combined 034 review

- FAIL then PASS. The first combined editor compile of 9e580ba found an outdated widget array name. a46a2aa fixed the reference and passed the Win64 Development Editor build. The test project matched 73 source and configuration files and 86 project assets, with the existing local Unreal template content. No source or binary change in the primary checkout.
- PASS for native function on a46a2aa, FAIL for two details on visual inspection. CreekK restored daytime reflections and sampled a creek speed of 141.51 cm/s and depth of 26.33 cm. Its compass had a stray character before the degree sign. MeterK changed the frame budget, started recording, drew an optional graph, hid it in clean view and the photograph, displayed a frozen report and dismissed it. The report missed the photograph warning when the ticker preceded the rendered frame. The next revision checks the position of the degree symbol and marks a changed capture ID across frames. A frozen report must now have its photograph flag.
- PASS on 73df90c, Win64 Development Editor. MeterL at 1280×720 verified explicit start, a changed reference budget without changing the test frame cap, live values, graph, clean view, clean photograph, stop, report, dismissal, F10, simulated B, keyboard focus and return to play. The 45 Hz test cap produced 22.2 ms per engine frame in the live sample and a 3.03 GiB working set. The frozen report warned about the photograph. The timing window with screenshots is excluded from comparisons.
- PASS on 73df90c. ExtraL at 1152×720 reviewed all five binding groups and paged through the inspector, then measured a 211.2 cm camera distance on a 325 cm boom at 65%. The menu accepted input after focus returned. The perspective action exited to a first-person view with the Explorer heading visible. The route produced 21 PNGs.

- PASS on 73df90c. CreekL at 1366×768 checked the degree symbol after the three bearing digits. The HUD displayed 017° N and mean wind toward 018° N. The creek read 1.42 m/s and 26 cm. Clean view hid all instruments. The shared lease reported no contention in the three final independent trials.

## Core integration and current evidence

Core's publication record, slot receipt and verification for Win64 Development 037 identify a7b1574. The packaged 037-Smoke log loaded HorizonMode, processed forward input and exited. That automated movement check skipped the initial menu.

Core selected the UI through **73df90c** into [037, a7b1574](https://github.com/Kgray44/The-Unwritten-Lands/commit/a7b1574) on its existing HorizonMode. There is no second UI merge to apply. Keep Core's separate `Interface.v5.txt` and the mode selector in WayfinderAudit.py. These are the only two UI file differences between the reviewed independent candidate and 037. The isolated Wayfinder preview uses its own profile and the 034 world. The integrated game uses the 037 profile fallback and the newer island. An independent snapshot of the results follows.

- PASS. Rechecked the original 037 logs and screenshot headers with Core's audit, using `--mode HorizonMode`. Visually inspected the 58 final images from Actions, Options, Bindings, Optics, Deep, Faces, Compass and Shutter. The earlier Creek and Meter captures predate the final corrections. The clean frames now omit the startup hint. The corrected Compass shot shows 1.42 m/s and 26 cm at a real crossing. The Shutter report flags its photograph. The separate photo has no graph. The Core integration preserves the earlier profile on disk and uses its settings to initialize the new one when needed.
- PASS for short offscreen timing coverage. Rechecked 037-Profile and 037-Cost. Both used 1536×864, no imposed test cap, stationary camera, unpaused simulation and 180 retained frames after each 45-frame settling period. Each row below summarizes three windows. The Profile and Cost series are separate runs.

| Run | Condition | Range of p95, ms | Median p95, ms |
| --- | --- | --- | --- |
| 037-Profile | Field book | 12.882–13.776 | 13.439 |
| 037-Profile | Field | 12.786–13.665 | 13.233 |
| 037-Cost | Capture disabled | 12.478–13.028 | 12.773 |
| 037-Cost | Active, graph hidden | 12.187–13.896 | 13.390 |
| 037-Cost | Active, graph visible | 12.900–13.146 | 13.059 |

No retained frame in either run exceeded 33.3 ms. Working set samples in 037-Cost ranged from 3166.0 to 3177.5 MiB. The ranges overlap and sample order matters. Do not infer a ranking or an isolated UI cost. Core's [delivery log](../../STATUS.md) owns publication and broader game evidence.

## 037 qualification follow-up

**[Packaged acceptance and read-only replay](037-acceptance.md)** covers the two-launch test, the exact build identity and the manual checks for effective input, saved settings and the journal. The launcher advanced beyond 037. The editor-only menu driver is absent from the package. This follow-up used existing evidence. It launched no game, editor, build or packaging job and left the player profile untouched.

The independent branch advanced from dbbf508 to 12acf63 for test tooling only. Core can take that commit under `Source/UnwrittenLands/UI/Tests` without a rebuild. Python 3.11+ and its standard library are sufficient. Revert the test commit to restore the old reader. No shared integration changes are needed.

- FAIL on the old audit, resolved in 12acf63. Four in-memory changes to the recorded trials still passed. The changed samples left the cursor visible at Actions step 21, replaced the Bindings conflict page at step 5, renamed the first Optics trace and mixed the Options profiler and launch profile paths. The new audit rejected all four. These were verification defects. The original logs and profiles remained intact.
- PASS. Nine synthetic test cases, all 12 original 037 HorizonMode runs and 11 independent WayfinderMode runs. The inspector deliberately repeats step 15 while paging. The input audit permits this bounded loop and checks the ordinary focus, cursor and pause transitions. The photo check matches the note to the first camera and both files to their screenshot traces. PNG chunk checks do not measure visual quality.
- PASS for retained 037 receipt and executable identity. NOT RUN for actual packaged UI or cross-process UI read-back. The comparison tool was exercised with synthetic sessions only. The package smoke under Core used movement input. The editor's v3 migration and same-process profile reload remain separate evidence.

## Coverage limits

- NOT RUN by Wayfinder for the new UI in a packaged game, a listen pair, LAN or internet. Tests used the standalone editor game, offscreen rendering, Slate keyboard events, simulated controller navigation and a simulated mouse shutter. Physical gamepad, hardware display switching, listening, input latency and owner visual acceptance remain open. No owner waiver is assumed.
- Local editor sessions reported an HTTP listener collision on loopback port 8000 in the optional MCP editor plugin. The routes reached their explicit PASS markers with normal exits. No port, security or editor preferences were changed.
- The independent trial used the shared Unreal lease, isolated profile roots, private local evidence and a separate 30 GiB reserve on each drive. The reserve is a monitored preflight. It cannot constrain external applications, cloud activity or already-running processes outside the guard. No package slot, player folder or authoring map was modified by this track.
