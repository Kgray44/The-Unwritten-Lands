# Kestrel 03 — Living Air first native integration

Base: `2ba955f44db239e331d690890bb8caf12042821b` (main). Native test and package qualification pending at this checkpoint. The current verified 229 fallback is a different integrated revision.

- `Atmosphere/LivingField.h`: bounded SI query carrying world / terrain / weather revision and time; 48 m terrain differential, signed orographic flow, bounded finite seeded thermal sources, canopy shelter from accepted forest snapshot, existing coherent gust once, bounded wake, explicit unavailable pressure/humidity and density fallback. Terrain/air sampling is independent of draw distance. Climate heating uses actual sun elevation, rainfall, wetness and an authored cloud-cover proxy. No new weather clock. Canopy height is a coarse 18 m approximation, not measured individual tree height. Thermals use a stable prevailing-wind drift; full evolving boundary history and structure wakes remain open.
- `AIsland::SampleAtmosphere` integrates accepted terrain, coast climate, ecological canopy and the existing wind; existing `SampleEnvironment` remains backwards compatible. Kestrel consumes one 3D air sample for relative velocity, force, flare and appearance; no direct vertical propulsion. The air query logs decomposition, density and instantaneous ground-frame aerodynamic power. Lack of pressure means density remains 1.2 kg/m³, explicitly a fallback.
- `FlightReliability`: pauses preserve state; recoverable long frames admit at most 125 ms of control/aerodynamic time and scale the force so CharacterMovement applies one bounded impulse. CharacterMovement retains gravity and displacement, receives increased iterations only while deployed, and restores native settings afterward. Extreme invalid time discontinuities remain fail-safe. This is a conservative hitch recovery, not a complete native fixed-force substep integrator.
- Native wing clearance sweeps the pre/post deployment envelope along predicted translation with intermediate rotations. Landing delegate logs pre-contact world vertical and terrain-normal impact, tangential speed and slope, with moving surface component velocity where available. “Gentle” requires normal impact <=2.5 m/s, not merely flat vertical speed.

## Portable MSVC evidence (synthetic solver)

| Fixed rate | Horizontal-only at 10 s | Windward ridge at 10 s | Reverse wind contact | Still at 10 s | Thermal at 10 s | Thermal maximum | Heating off at 10 s |
|---|---:|---:|---:|---:|---:|---:|---:|
| 120 Hz | 19.680 m | 41.940 m | 8.414 s | 16.292 m | 39.414 m | 43.160 m | 16.292 m |
| 240 Hz | 19.680 m | 41.939 m | 8.413 s | 16.300 m | 39.434 m | 43.133 m | 16.300 m |

Both rates use the existing Sparrow force model, 35 m height, 12 m/s forward and -1.7 m/s initial vertical velocity, neutral bank/pitch, 1.2 kg/m³. 120 Hz ridge ground-frame air work 4,530.667 J, thermal 4,644.923 J over the first 10 s. These are synthetic flat contact fixtures, not native soaring.

New portable tests cover the shared weather query, finite thermal, reversal, calm, forest exposure, density fallback, normal-relative touchdown and finite hitch impulse. Native diagnostic `-GenesisKestrelProbe=Atmosphere` samples actual accepted Windward terrain and pairs reversed/calm horizontal inputs without changing the regional weather; **not** evidence of an actual soaring flight. Existing native glider/Artisan/Quartermaster probes remain mandatory. Native sustained ridge/thermal flight, ordinary expedition routes, physical hitch and dynamic obstacle experiments, variometer/audio, broader weather feedback, instrument integration, lab expansion, multiplayer, and owner acceptance remain open.

## Second checkpoint: instrumentation and laboratory

The optional, default-off Glider > Variometer preference is separate from existing steering and centering. The native readout retains raw climb, and reports smoothed climb, energy-compensated estimate and modeled local vertical air separately. A spike/hitch resets the derivative. `Variometer.cpp` passes the altitude-versus-airspeed exchange test. The existing field survey also reads the same atmosphere rather than creating a new sensor truth. The native settings probe explicitly toggles and reloads the preference; packaged qualification remains pending. Audio, actual instrument hardware and full World Rules integration remain follow-on work.

Flight Lab v5 preserves v1–v4 imports, adds 16 controls for shared seeded or explicit column physics, cloud, sunlight, heating, canopy, wetness, gust, drift and lifetime. The original trajectory schema remains stable; a second time-aligned C++ air trace includes actual sampled XYZ, component contributions, exposure, ground speed and energy variometer. Browser replay and air CSV export read the original C++ records. This remains a flat contact laboratory, not native terrain flight. `TestLab.py` passes reproducible v5 roundtrip, all legacy schemas and shared-field reversal.

All 30 original plus new atmospheric/reliability portable MSVC cases passed at the first implementation checkpoint, before the additional variometer test. Measured 100,000 synthetic shared-field queries in 58.188 ms on the development laptop; this is a portable throughput figure, not measured UE5 frame time.

## Third checkpoint: matched native flight comparison

`Tools/LivingAirQualification.py BUILD EXACT_SHA` uses only an independently verified package and the canonical worker lease. A new `LivingSoar` native route screens actual dry terrain, ranks bounded candidates by sampled ridge opportunities, and runs four arms from the same surveyed footing using real F3, LMB, sprint, and jump. It pairs original/reversed wind each against a horizontal-only control. The private fixture freezes the weather phase and suppresses solar heating for an isolated ridge comparison, not an ordinary-world setting. It retains all arms, rejects shore recovery, and records altitude at six seconds, time/range, maximum sampled vertical air and the ten-loaded-second energy/height target. It reports sustained soaring separately from a comparative improvement and never equates surveyed ground relocation with ordinary spawn expedition. This route is source-implemented but not claimed native PASS until the actual package and all arms run.

## Fourth checkpoint: air cues, directional shelter and thermal provenance

Optional variometer audio now saves a separate 0–100% local strength (default zero). Pure cue tests establish a dead zone, higher/faster climb cues, lower sink cues and strictly capped gain. Native runtime generates brief tapered PCM tones, stops them on fold or disabled/invalid readings, and never changes system sound. Actual audible review is pending. One existing cosmetic loose-strap response now samples the same physical air at no more than 10 Hz and applies apparent air and existing relaxation once. Other legacy hair, cape, vegetation, machinery and water readers remain unchanged until shadow comparison and ownership-safe migration.

Directional terrain shelter adds one bounded upwind height observation; canopy and terrain exposure are separately available, composed once, and the resolved flow produces ridge sink. The portable field reports reference velocity, model revision, canopy snapshot, normalized gust and dominant thermal ID, actual drifting center, radius, age and contribution. MSVC recheck: ridge +2.570 m/s, reverse -1.839 m/s with directional exposure, finite seeded thermal +1.531 m/s; 100k synthetic queries 107.587 ms during concurrent compilation (not a matched performance baseline or game frame-time metric). Existing isolated thermal ID/drift test and variometer test both pass.

## Fifth checkpoint: paired native thermal trial

The private `LivingThermal` mode searches bounded candidate routes and environmental times using the actual accepted terrain and deterministic source field. It compares heating disabled versus controlled clear solar forcing on the same surveyed launch, then separately tries a banked core encounter and exit with private auto-centering. The script records core identity, contribution, time in the core and turn angle. A paired altitude improvement cannot claim successful circling; that requires the separate `LIVING_THERMAL_CIRCLE PASS` marker. This remains unexecuted native source and controlled weather, not ordinary natural occurrence. `Tools/LivingAirQualification.py BUILD EXACT_SHA thermal` runs against a verified package.

## Native diagnostic and browser evidence (23 December)

Local integrated source `03ad336cd956a73c39422696bbabc355f322f863` compiled both editor and Windows targets and staged Windows 230. Exact-package atmospheric native diagnostic passed: 252 actual terrain samples, site `(48,168,75.66)` m in the world, signed ridge -3.3411 m/s, reversed +3.3411 m/s and calm ridge 0. The independent native flight and remaining package gates are still running; this observation is **not** soaring acceptance or publication.

Flight Lab v5 solver `9e6f172bda60db0d1f38bd3f6dbbf53e9080116b` compiled and served on the development laptop loopback. Actual hidden browser test edited 50 controls, received a 1,552-sample C++ simulation trace, exported air CSV, rendered 25 charts, used seven collapsible sections, ran Windward ridge preset and one-click reversed-wind pair, and finished without JS errors. The web route has no external weather service; replay is an offline fixed-step laboratory. Browser tests are not game frame-time evidence.

### Build 230 native cruise regression (retired, not promoted)
The legacy headwind-only course crossed real lee sink: 59.76 m versus folded 15.41 m, 5.62 loaded seconds, but 2.60 stable seconds versus the unchanged 3.0-second requirement. Terrain diagnostic independently passed (252 samples, reversal -3.3411/+3.3411 m/s, calm zero). The next candidate surveys dry terrain, clearance and predicted sinking air before choosing a shared course for the folded and deployed trials. No wind override or relaxed requirement is used. Native result pending.

### Source-local heating continuity
Thermal peak now derives from the source cell's modeled canopy shade and broad terrain incidence toward the accepted solar direction, not the observer's current canopy. Regional time/cloud/wetness still attenuate heating only once. Portable MSVC regression confirms observer shade cannot change the same thermal contribution; source shade produces the expected proportional change; sun-facing versus opposing slope differs. Native proof remains pending (not part of already-building 231).

### Further exact-candidate work (separate from already-building 233)
- Source-local rain now attenuates the core at its origin, not at the moving observer; weather identity hashes every wind-front component. Controlled thermal fixture continues to declare itself diagnostic.
- Native atmospheric query cost and paired floor/above-canopy exposures are recorded; absent open or dense canopy remains explicitly unqualified.
- Actual-stall modes use real 250/500 ms game-thread sleep in a private offscreen profile and require measured Kestrel component dt, continued loaded wing, finite motion and the full original touchdown gate.
- A bounded portable dry-ground route finder passed deterministic water detour (42.28 m between points 30 m apart), unreachable-water and steep-cliff rejection. Native expedition and alternate-left test modes start the actual player at spawn and traverse input-driven routes, no teleport/rescue. A receipt requires same launch and at least 10 m distinct destination for two-landing qualification. Actual native verification pending.
- Build 233 compiled editor and game; 231/232 were retired on exact UE macro/symbol compiler diagnostics, both corrected. No failed candidate promoted.

### Matched neutral vs sustained-W input
Existing Flight Lab v5 exact C++ executable from 9e6f172, shared seeded field, 45 m start, 7.6 m/s forward, +1.7 vertical, 0.45 s opening. On synthetic planar lee terrain (wind -6 m/s, gradient +0.55), neutral lasted 13.017 s and 121.179 m; sustained W (-1 pitch) lasted 3.038 s and 19.058 m. In windward mirror: neutral 59.881 s / 396.322 m, W 3.178 s / 17.202 m. Calm: neutral 22.003 s / 272.033 m, W 3.375 s / 27.927 m. These are synthetic control comparisons, not native outcomes. Existing full-W native criteria retained. Added a separate matched native neutral mode and release-W guidance at liftoff; four-arm native soaring/expedition trials will release launch throttle at lift-off to investigate real neutral soaring. Build 233's full-W lee drop remains recorded, not erased.

### Build 234 native results and flare correction
Actual shared-air terrain survey passed, 252 samples, ridge +3.3411 m/s, reverse -2.4825 m/s, calm 0. Actual 140 Windward query samples including environmental read: total 0.4645 ms, mean 0.003318 ms, max 0.045600 ms (not frame FPS; no accepted canopy data in Windward). Cruise paired native test passed 131.9897 m / 11.65 s vs folded 17.1334 m / 3.90 s, 11.20 loaded and 10.95 stable seconds (original thresholds 5 and 3 retained). 16 actual captured frames, replay delivered separately. The following flare failed: held S at 4.62 m over a 24.11° uphill landing, true contact vertical -4.066 m/s, normal impact 8.678 m/s. A fixed late-flare window gave less than half a second. Adaptive closure-based flare cue and bounded single pulse preserve ordinary shallow closure; test now surveys a dry landing band with limited uphill rise and additionally requires actual gentle normal contact, without removing the old vertical threshold. Portable regression passes shallow landing -2.021 to -0.769 m/s and earlier bounded fast-closure flare. Build 234 retired instead of falsely publishing.

## Qualification matrix at 11:14 ET (235 in progress)

| Criterion | Strongest evidence | Remaining actual qualification |
|---|---|---|
| LA01 Calm | Native terrain reversal/calm query; portable calm/zero-vertical descent. | Matched native calm-air flight. |
| LA02 Windward | Native signed ridge query, portable 120/240 Hz altitude difference, native 234 sustained cruise. | Same-route native horizontal-only vs windward altitude/endurance difference. |
| LA03 Reversal | Native actual terrain +3.3411 / -2.4825 m/s, zero calm (234). | Four-arm matched native flight reversal. |
| LA04 Sustained | Native 234 11.20 s loaded, 10.95 s stable, 131.99 m on the full field. | Nonnegative net height across ten loaded seconds at retained speed. |
| LA05 Thermal | Reproducible finite deterministic seeded and isolated thermal, source-local heating and drift. | Native direct encounter, 270° circling, exit and natural occurrence. |
| LA06 Shelter | Portable canopy/lee comparisons. Windward native explicitly no accepted canopy. | Actual open and dense Wildwood columns via normal travel. |
| LA07 Energy | Portable force residual and new wind/relative power ledger: at sample +2.325 m/s updraft, +2824.10 W environmental input and -3327.25 W relative work; net -503.14 W. | Native bounded impulse work audit, multi-rate and no deployment exploit. |
| LA08 Landing | Native normal impact logged (including rough negative controls); portable adaptive closure and flat flare -2.021 to -0.769 m/s. | 235 exact native gentle normal impact and full legacy gate. |
| LA09 Stability | 30/60/120/165 Hz and 249/250/251/500 ms accepted-budget unit tests. | Real 250/500 ms game-thread stalls, measured separate duration bands, loaded state and restored controls; native frame schedules. |
| LA10 Expedition | Portable bounded dry-foot route and exact real-input/landing receipt parser. | Native actual walk, no rescue, same launch and two intentional landings 10 m apart. |

Additional source work: optional 0–100% vario audio and a bounded flight airspeed contribution to the existing wind voice have portable tests; no audible native claim. The 20 Hz listener consumes the accepted glider readout and never queries or multiplies the physical gust again. Ingenuity instrument adapter distinguishes air-relative speed, toward/from bearings, undefined calm vane, lag, clipping, source identity, absent P/RH and power loss; no physical device or network claim. Flight Lab browser verified one-click neutral/held-W on its existing actual solver, both runs matched settings except pitch (default 52.66 s/661.20 m vs 5.05 s/53.74 m).

### Build 235 (retired; extended flight, landing route invalid)
Cruise repeated 132.01 m / 11.65s and 10.90s stable. A low-uphill flare candidate instead encountered sustained rising air, traveled over 445 m with 29.13 stable loaded seconds, then folded over the coast and was shore-recovered. Retain as actual long-flight and failed landing-route evidence, not intentional soaring or dry landing. The 90–150 m landing survey was insufficient. New dedicated flare survey expands nearby columns, screens 220 m dry runout, limits sustained/peak rising air, prioritizes gentle terrain in 90–200 m landing band, and explicitly rejects any shore recovery during both matched cruise and flare trials. Original cruise thresholds and strict true normal touchdown requirement remain unchanged.
