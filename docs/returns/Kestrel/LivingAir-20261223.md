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
