# Radiance III: KappaPT-inspired lighting and rendering for The Unwritten Lands

**Research record · December 2026 · Radiance / Verdant / Cherry (Hanami)**

This is a research and art-direction companion, not a claim that Hanami is
already visually accepted. The goal is a real-time world that exceeds the
visual ambition of Minecraft with a sophisticated shader: richly animated,
physically believable foliage, beautiful directional sunlight, readable
sheltered shadow, fine physical ground geometry, clear moving water, and
coherent atmosphere. It should remain immersive when walking, not just
look good in a stationary screenshot.

## 1. The actual look we are after

A convincing forest has several different illumination mechanisms. The small
sun disk creates directional warm light and visible shadow structure. The
broader blue sky illuminates surfaces through openings in the canopy. Bounce
transports the color of nearby materials; leaves and blossoms transmit some
backlighting while wood remains comparatively opaque. Real litter, roots,
rocks and rooted grass produce parallax and contact details as the player
moves. Water reflects the sky and distant trees at glancing angles, yet
reveals the bed at shallow, near-normal viewing angles. Mist reveals light
paths without making the entire landscape milky.

Increasing global saturation alters neutral stones as well as leaves.
Increasing ambient intensity can destroy the edge of a forest. Raising fog
density everywhere hides the landscape. Exposure cannot turn sparse or flat
ground into physical foliage. The correct approach is a combined art
composition, informed by real light transport and ecology, rather than
trying to compensate for one missing subsystem with another.

The target is warm direct sunlight, cool rich readable shade, vibrant authentic
pink and white blossom varieties, distinct forest soil and plants, genuine
sun shafts in clear surroundings, visible water depth and wind movement, and
crisp stable motion. Preserve the user's original Hardware GI preference,
sunlit edges and ordinary world. No glowing trees, fake ambient fill, uniform
green paint, or forced photographic exposure as normal gameplay.

## 2. What RRe36 actually did in KappaPT

Kappa and KappaPT are different but related projects. RRe36 describes Kappa
as nature-inspired and KappaPT as its path-traced lighting variant. Their
development reports are useful primary evidence, not a description of UE's
implementation.

| First-party research | Lesson for our world |
|---|---|
| [August 2021](https://rre36.com/blog/development-update-august-2021) and [September 2021](https://rre36.com/blog/development-update-september-2021): RRe36 introduced irradiance caching for stable multi-bounce lighting and light contribution to fog. | Direct, indirect, reflected and volumetric signals are distinct. Cache correctness and stable accumulation are essential, especially when exposure changes. |
| [September 2023 development update](https://rre36.com/blog/development-update-september-2023): the developer reported excessive skylight entering an irradiance cache and producing unwanted ambient light. | Light leakage is a correctness problem, not something to hide under color grading or ambient boosts. Our Lumen representation differs and must be verified rather than assumed equivalent. |
| [September 2023 KappaPT rework](https://rre36.com/projects/kappapt/supporter-updates-2023-09-kappapt-rework): reworked voxel storage/path tracer, irradiance cache, and distinct world-space reflection shading passes with improved denoising. More advanced sampling such as ReSTIR were discussed as future possibilities, not necessarily shipped then. | Treat reflection as a separate signal. Real off-screen lighting, geometry and history stability matter; do not label Lumen's cache a copy of the KappaPT tracer. |
| [October 2023](https://rre36.com/blog/development-update-october-2023) and [Kappa Shader 5.3](https://rre36.com/projects/kappa-shader/kappa-shader-v5-3-lots-of-little-improvements): ACES-related gamut compression softens unpleasant high-saturation highlights. | Scene-linear transport, display gamut and exposure must be evaluated separately. Adding saturation is not gamut mapping. |
| [February 2026 update](https://rre36.com/supporter-area/supporter-updates-2026-02): KappaPT 18.11 improvements include accumulation, corrected fog density, sharper TAA, better grazing/distant water reflection stability; sharper TAA may increase aliasing. The same article lists normal-based temporal reflection rejection specifically for **NostalgiaVX**, not as a confirmed shipped KappaPT 18.11 feature. | Test both stationary and moving views. Reflection history should account for disocclusion and normals, while sharpness must not create shimmering. |

We use these published technical lessons and art ambitions, not proprietary
code or shader reconstruction. UE5.9 has a different architecture, richer
world geometry, material system, weather, ecology and player simulation.

## 3. Compare professional real-time workflows

### Unity HDRP: physical light units and photographic exposure

[Unity HDRP 17 physical light units](https://docs.unity3d.com/Packages/com.unity.render-pipelines.high-definition@17.0/manual/Physical-Light-Units.html)
defines units for real-world light measurements: lux is incident
illumination, nits are surface luminance, and EV100 describes a camera's
exposure. Its natural-light reference table places bright sunlight around
110,000–120,000 lux, and overcast midday around 1,000–2,000 lux. Those are
illustrative conditions, not a measured value at our 24-degree sun angle.

UE likewise uses [direct-normal illuminance in lux for directional lights](https://dev.epicgames.com/documentation/unreal-engine/using-physical-lighting-units-in-unreal-engine)
and [EV100 exposure / pre-exposure](https://dev.epicgames.com/documentation/unreal-engine/auto-exposure-in-unreal-engine).
A coherent procedure calibrates the sun and sky first, then camera response,
then evaluates scene-linear light separately from the display transform.
A scale error can produce a satisfactory single screenshot while breaking
the rest of a day/night or weather cycle.

### Remedy Northlight: ray tracing, authored geometry and animation

[How Northlight makes Alan Wake 2 shine](https://www.remedygames.com/article/how-northlight-makes-alan-wake-2-shine)
describes scalable vegetation scattering, GPU-driven work, simulated
skin-driven foliage, improved direct ray tracing and denoising, and path-traced
indirect lighting on capable hardware. This is especially instructive for
animated foliage: a branch moving in raster rendering but remaining static in
the ray-tracing representation cannot convincingly update its light or
reflection. Their approach reinforces our need for genuine assets, wind,
rendering representations and frame budgets. It is not a promise that our
laptop can run precisely the same renderer or scene complexity.

### Book of the Dead / Electric Dreams: professional forest floors

[Unity's Book of the Dead environment breakdown](https://unity.com/blog/industry/book-of-the-dead-quixel-wind-scene-building-and-content-optimization-tricks)
provides a professional vegetation and environment composition example:
actual small scatter geometry is combined with layered ground surfaces,
rather than replacing a floor with a single new wallpaper. Epic's
[Electric Dreams Environment](https://dev.epicgames.com/documentation/unreal-engine/electric-dreams-environment-in-unreal-engine)
demonstrates richer authored sets/assemblies and procedural world building.
Epic [Landscape materials](https://dev.epicgames.com/documentation/unreal-engine/landscape-materials-in-unreal-engine)
and [Nanite virtualized geometry](https://dev.epicgames.com/documentation/unreal-engine/nanite-virtualized-geometry-in-unreal-engine)
address complementary parts: height blending preserves material source
microstructure while real geometry creates silhouettes, parallax and
occlusion. A normal map alone is not a physically raised surface or root.

## 4. Original UE5.9 implementation

### 4.1 Direct daylight and sky

For an unobstructed horizontal patch the direct contribution approximately is:

```
E_horizontal = E_direct_normal * max(0, sin(solar_elevation))
```

The normal illumination at ground is attenuated by the atmosphere. It is
separate from sky and bounced illumination.

The experimental calibration replaces an 8-lux legacy artistic key with a
120,000-lux nominal solar source. The ratio is 15,000:1, about 13.87 stops.
A diagnostic fixed-EV comparator accounts for the scale; real auto exposure
remains free to respond to actual scene luminance. The sun remains 24 degrees
above the horizon and approximately 0.536 degrees in disk angle. The
ArtOverhaul candidate uses a nominal 5772 K solar source instead of
double-warming an atmosphere-filtered source. This is the IAU's nominal solar
effective temperature ([Resolution B3](https://www.iau.org/static/resolutions/IAU2015_English.pdf)),
not a guarantee of every observed RGB sunset color.

UE's actual SkyAtmosphere functions evaluate atmospheric transmittance for
the actual solar direction. The sky capture and indirect light multipliers
remain at unity alongside atmosphere multiple scattering. The engine output
is a model result, not a field lux measurement. Preserve actual weather and
the user's local exposure policy.

### 4.2 Hardware Lumen: ray tracing, surface cache and occlusion

[Epic Lumen technical details](https://dev.epicgames.com/documentation/unreal-engine/lumen-technical-details-in-unreal-engine?application_version=5.9)
and [Lumen GI and reflections](https://dev.epicgames.com/documentation/unreal-engine/lumen-global-illumination-and-reflections-in-unreal-engine)
describe the actual engine:

- Hardware Lumen traces supported geometry, but screen traces and cached
  lighting remain part of its real-time solution. It is neither UE's offline
  Path Tracer nor KappaPT's voxel path tracer.
- The original preferred Studio lighting mode **0** samples cached surface
  lighting at ray hits. More expensive hit-lighting settings are not assumed
  superior for all scenes, especially where the user's preference and past
  actual native tests reject different modes.
- Raster Nanite and the hardware ray scene can represent different geometry.
  Epic's [Hardware ray tracing overview](https://dev.epicgames.com/documentation/unreal-engine/hardware-ray-tracing-in-unreal-engine)
  explains fallback representations versus other Nanite tracing modes.
  Do not assume every rendered leaf is also represented identically to a
  hardware ray. Actual proxy/visibility/geometry proof matters.
- Hardware GI, directional-ray-traced shadows, VSM, reflection tracing and
  ray-traced fog injection are separate controls. A single true RT flag
  does not prove the specific GPU path.
- Increasing Lumen Scene Detail can represent smaller instances. Scene view
  distance and trace length affect sky occlusion and leaks. The
  [Lumen performance guide](https://dev.epicgames.com/documentation/unreal-engine/lumen-performance-guide-for-unreal-engine)
  explains the higher scene update, tracing and probe costs. Observe the
  actual configuration and geometry before increasing detail indiscriminately.

Lumen's diffuse color boost above unity and explicit skylight leaking are
nonphysical art controls. For deep forest shadow, preserve directional
occlusion and real bounce, and use bounded eye adaptation according to
actual scene darkness rather than adding ambient light everywhere.

### 4.3 A specific, opt-in grounded contact improvement

UE5.9
[console variable reference](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-console-variables-reference)
documents `r.Lumen.ScreenProbeGather.ShortRangeAO.HardwareRayTracing`.
The feature switches full-resolution directional bent-normal occlusion
from screen-space tracing to hardware tracing. Short-range AO supplies
high-frequency occlusion that lower-resolution screen probes cannot
resolve; the candidate changes the actual tracing representation only.
It does not change AO strength, foliage occlusion strength, GI mode,
reflection intensity, exposure or colors.

The independent source-only candidate requires a reviewed ArtOverhaul
fixture, actual existing ShortRangeAO on, actual hardware GI mode0 and the
incoming contact-tracing setting 0. It requests 1, reads actual state at
each stage and restores the prior value. It is not active in the current
cached art candidate or ordinary play. Hardware pass, improved visual
grounding, foliage readability and frame cost remain native gates. If it
over-darkens a grove or introduces shimmer, hold it; do not increase a global
ambient boost to compensate.

### 4.4 Real thin foliage transmission, not glossy tinted leaves

Epic's Lumen GI overview describes the Two Sided Foliage model: lighting
from the back face is gathered and scattered through the material, attenuated
by its subsurface color. This is the appropriate starting model for thin
petals and leaves. Wood and rock should remain substantially opaque.
A real transparent material input does not guarantee its appearance is
convincing under every light.

Actual authored/native material audits:

- Yoshino's migrated foliage master uses `MP_MATERIAL_ATTRIBUTES`.
  Direct top-level subsurface output being null is not a missing path: the
  internal leaves function passes a connected subsurface color, normal,
  roughness and specular into material attributes. Translucency derives from
  original texture information and vendor controls.
- Prior native GBuffer pixels actually identify shading model 6
  (Two Sided Foliage). That proves the model on those pixels, not the
  magnitude or color of their transmission.
- The genuine Indy blossom master is masked and two-sided, with
  `MSM_TWO_SIDED_FOLIAGE`. Authentic donor Deep Pink and White material
  variants have authored distinct color/translucency parameter sets and
  original CA/NT texture connections. Their existence and source graph are
  verified; their playable-world integration and optical qualification
  remain separate. Do not fake a new cultivar with arbitrary tinting.
- The8 grass A/B/C, clover, short grass, petals and flower materials have
  Two Sided Foliage shading and actual connected subsurface material
  attributes. The woody branch base is Default Lit, appropriately without
  leaf transmission.
- Prior Cloviren/PN root/wind graph audits are evidence of certain actual
  source root and displacement paths, not proof of effective optical
  transmission. No identified graph deficiency authorizes blanket edits.

The optional material witness adds GBufferD to the existing grouped art
Forest Wide material view: no new camera, weather, material or world
load. The installed UE5.9 deferred shader defines the nonmobile model-6
packing: CustomData RGB stores square-root encoded subsurface color and A
holds opacity. An offline reviewer squares normalized RGB only in valid
model-6 pixels after actual exact format and same-frame metadata. That
distinguishes an actual material input from a shading-model label. It does
not establish spectral leaf transmission, optical thickness, botanical
identity or outgoing radiance. The current native captures do not yet
contain this extra plane.

Use this evidence before authoring any correction. For a demonstrably
defective material, a scoped derivative must preserve the original material,
source base color/normal/roughness and original vendor wind, as well as
true foliage/wood identity. Never adjust all roughness values because one
particular flower looks muted.

### 4.5 Exposure, caches, tone mapping and HDR

A calibrated world previously emitted a UE warning about cached Lumen and
real-time sky lighting clipping near EV13.2. Suppressing the warning would
not repair the radiance. The tested cache correction leases an offset of
8 for the engine's separate cached-lighting pre-exposure range near EV -4
through +16 and restores the original setting. A later actual run recorded
48,603 renderer samples without an unsafe-cache sample reported. That's
observed range stability, not a guarantee across every future daylight
and weather setting.

Pre-exposure is internal render-target scaling, not a visual brightness
preset. Preserve real histogram auto-exposure in gameplay and limited
adaptation only in the darkest sheltered forest according to the user's
preference. A fixed EV may be useful diagnostically but cannot stand in
for normal player vision.

An SDR screenshot is not scene-linear light or proof of HDR output.
Actual HDR requires checking the output/display capability, peak
luminance and paper-white configuration, tonal patches and actual HDR
presentation. Bright saturated highlights should have a coherent path
through gamut compression and display rolloff, not a saturation boost.
Separate this output problem from physical light transport.
See [Epic auto exposure](https://dev.epicgames.com/documentation/unreal-engine/auto-exposure-in-unreal-engine)
and [Post Process effects](https://dev.epicgames.com/documentation/unreal-engine/post-process-effects-in-unreal-engine).

### 4.6 Clear air and coherent volumetric shafts

A useful analytic scattering model is Henyey–Greenstein:

```
p(cos(theta), g) = (1-g^2) / (4*pi*(1+g^2-2*g*cos(theta))^(3/2))
```

The phase asymmetry g changes directional scattering, not density by
definition. The actual UE renderer remains authoritative. Preserve the
physical light source, atmosphere, medium extinction and weather owner.

The **unqualified** comprehensive art source composes g=0.65, directional
volumetric response 1.5 and atmospheric Mie scattering/absorption factor
0.70, while leaving local fog density 0.0096 and extinction scale 1.
These are explicitly authored visual response parameters, not measured
atmospheric chemistry. Directional RT sun and fog-light injection are
separately requested/read back. Actual GPU path and coherent shaft
appearance still need proof. Unlike blanket fog, this attempts to favor
local direction while leaving adjacent air clear and preserving actual
sky and Lumen indirect transport.

Primary references:
[Sky Atmosphere](https://dev.epicgames.com/documentation/unreal-engine/sky-atmosphere-component-in-unreal-engine)
and [Volumetric Fog](https://dev.epicgames.com/documentation/unreal-engine/volumetric-fog-in-unreal-engine).

### 4.7 Water: physical volume, interface reflection and motion

UE [Single Layer Water](https://dev.epicgames.com/documentation/unreal-engine/single-layer-water-shading-model-in-unreal-engine)
provides separate water-volume integration. A narrow analytic model for
unscattered survival along a path L is

```
T(lambda,L) = exp(-(a(lambda)+b(lambda))*L)
```

Absorption a and scattering b have units inverse distance. Total perceived
water color also includes in-scattering and reflection. An air-water Fresnel
interface with index approximately 1.333 reflects around 2% at normal
incidence, and progressively more toward grazing angles. This explains
why shallow bottom stones can be visible while far glancing water mirrors
trees. A turquoise surface tint cannot reproduce those effects.

Current shoreline/water topology and actual bed depth are separate from
the optical material. One isolated clear-film study and a native sightline
planner retain the real bed normal, depth and refraction geometry; earlier
strict camera-parity hold means the full clarity comparison was not accepted.
Art water uses the verified pixel-footprint material and optional low
freshwater CDOM absorption model with original scattering preserved. It
does not claim actual lake chemistry or visible incoming gusts. Its local
grid/action-atlas arm is explicitly off in that composition. Independent
mapped wave-action research retains real wind owner, transport, wet mask and
energy accounting; GPU atlas/input evidence is not enough to prove an
optically recognizable moving front ahead of the sailor.

Lumen supports Single Layer Water reflections. It does not guarantee
temporal stability of rapidly changing normals. Evaluate near-normal
shallow views, deeper/grazing water, a stationary camera and actual walking
motion. Keep global reflection contrast, specular scaling and roughness
physically appropriate. The KappaPT updates specifically motivate improved
grazing/distant reflection accumulation; UE temporal history thresholds
trade ghosting against noise. Never tune them blindly based on one still.

## 5. What our actual evidence says

These are internal native evidence summaries, not private screenshots,
licensed asset data or user telemetry. Encoded SDR luminance/chroma is
not scene-linear energy; native renderer settings and optical perception
are evaluated separately.

| Actual observation | Meaning and limits |
|---|---|
| Earlier native normal route recorded hardware RT active, Lumen GI active, VSM active, mode0 and volumetric fog; RT directional sun was off. | Hardware GI does not imply direct or fog shadow tracing. Future art configuration requires each actual path independently. |
| Actual d0e4 mapped photometric independent review: 25 Forest fixed views median-of-view median normalized SDR Y delta -0.00487; 25 Forest auto views +0.07010, median chroma delta +0.00392, dark fraction delta -0.02076; Field auto +0.00366. Independent geometry-causal acceptance false. | Auto-eye forest became brighter in observed frames while open-field median change was tiny. No validated substrate or broad aesthetic win. |
| Actual 43ae fixed/auto screening: 40 exact camera pairs, 25 settled eye rows. Sunlit slope encoded luma median 185.79 fixed vs 97.92 auto; shaded foreground 132.83 vs 41.78 (0–255 scale). Underlying source/non-time lighting matched, strict climate timestamps differed. | Fixed comparator gave a pale view here. The actual auto response adds contrast, but can become too dark. Hold broad causal claim where time differs. |
| Actual .20→.45 scattering phase: matched HWGI/VSM, fixed EV. Forest Wide normalized encoded luma median .32649→.32491; selected deep shade .13188→.12829. Forest shaft raw scene median .00304→.00329. | Small/local differences; not a transformational change by itself. |
| Actual ray-fog injection paired Forest Wide encoded luma 98.04→95.59, median chroma 56 unchanged; exact camera. GPU pass-path evidence separate. | Modest optical shift; cannot repair sparse ground density. |
| Aerosol comparison: 16 exact matched views including 10 Lit, 6 depth; 24 held for camera drift. | Only the bounded subset is comparable. No full pair claim. |
| Actual native Bank distant hill role around 99% rock in selected far ROI. Independent real physical deprojection: 41 rays, 37 strong steep slopes, zero moderate qualifying slopes. | Much of that visible ochre was genuine exposed steep landform, not just a lighting defect. Soil retention and appropriate real habitat must change before adding green. |
| Actual prior model-6 foliage pixels (1,291) median GBuffer roughness .933; ground (69,726 pixels) median roughness .663. | No evidence that universal gloss or roughness correction is appropriate. |
| Actual isolated new Art Forest Floor material author/fresh passed, original 50 source packages unchanged, 24 original PBR textures, 47 graph wires, one new derivative. Actual proof digest begins `dd74e988`. | Material graph and original source closure are real. Actual world-render result is distinct and not established by authoring. |
| Current comprehensive ArtOverhaul source combines actual dark broadleaf PBR height blending, bounded dry mesh relief, new rooted vegetation/petal candidates, photometric sunlight/cache, water absorption and atmospheric response. | Source and asset/physics proofs are at different maturity stages. Not an owner-approved aesthetic or gameplay result. |

Independent new optional studies, not activated in the current art source:
`b23f87f8` hardware contact representation (two static tests pass);
`9a7e8920` actual same-view foliage material readback source and decoder
(two static/packing tests pass). Neither has native renderer or user
acceptance. Old evidence and ordinary Wildwood remain independently intact.

## 6. How to qualify it efficiently

Use **one grouped art native instance** for geography, actual physically
supported terrain, forest/field/bank/water views, material and depth
readback, lighting owners and walking performance when possible. Retain
independent opt-ins for narrow causal comparisons where needed. Avoid
launching a whole world for every small setting. Visual improvement will not
be established unless the actual world looks substantially better.

| Owner / signal | Required evidence and art acceptance |
|---|---|
| Terrain and ecology | Actual deterministic dry/wet geometry, slope, support/collision, source-specific roots and vegetation distribution. Real boot-level parallax and varied leaf/soil/moss/root/stone treatment; no fake painted green cliff. |
| Sun/sky/indirect | Actual solar direction and photometric source, cache range, HWGI, VSM and directional RT independently. Warm sun edges, cool readable shadow, no burnt tree tops. |
| Thin foliage | Actual original model/rear-material input and backlit/frontlit view. Distinct real blossom varieties, softly transmitted light, opaque woody branches, no self-emission-looking tint. |
| Contact | Ground contrast at actual root/litter contact compared with adjacent open soil, frozen matched ground/canopy ROIs. No broad darkening, no loss of blossom readability; actual same pose, camera, material and eye. |
| Water | Actual physical depth/wet mesh, separate roughness/normal/volume/reflection signals and live atmosphere. See shallow bed, strong grazing reflection, stable moving surface; no false gust cue. |
| Atmosphere | Actual medium/extinction/phase and light owner, GPU path where possible. Local shafts with adjacent clear air, no global haze wash. |
| Eye/output | Fixed diagnostic versus settled real auto, actual native scene-linear cache and output metadata. Color/clipping and readable contrast; HDR validated as actual display output separately. |
| Temporal/performance | Real frame wall/game/render timing, physical residency, camera turns, walking and stationary sequences. No severe recurring stalls or history trails on foliage, water, cloth or petals. |

Next priorities after the real art images:

1. Inspect the actual world. If the floor remains pale and flat, separate
   material from physical geometry and exposure; use existing primary
   material-role/depth evidence to choose the next substantial correction.
2. Compare native blossom colors and backlight. If an actual material input
   is zero or incorrect, qualify a precise derivative of that original
   source graph. Otherwise preserve the original and focus on representation
   and transport rather than invented tint.
3. Use optional hardware bent-normal contact only if new real ground contact
   remains weak. Examine near roots, litter, grass and the canopy before
   approving it. Reject scene-wide darkening, clipped highlights, extra
   shimmer or materially worse frame cadence.
4. Compare actual shallow/grazing water without changing its physical owner.
   Do not promote visible incoming wind until a real timed owner-to-optical
   moving-front sequence verifies it.
5. If distant slopes remain barren, use actual physical terrain and habitat
   mapping to restore rootable dry hills and real forest/grass coverage;
   never label genuine steep exposed bedrock as grass.
6. Keep the current user-playable and ordinary world isolated while
   evaluating the new candidate. Promote only after the integrated visuals,
   interaction, performance and owner review are genuinely satisfactory.

The final criterion is human as well as technical: a sunlit, blossom-rich
clearing leading into a quiet shaded grove by a lake should feel alive.
It is not finished simply because a shader compiles, a GPU setting is true,
a new material exists or the scene contains more polygons.

## Actual integrated startup evidence (December 26)

The real combined art-profile startup exposed an initialization-order problem: world creation checked the live ray-tracing setting before the existing graphics settings owner had applied the saved, reviewed profile. The fix is to initialize that existing owner at the legitimate disposable art entry before checking the real renderer. It does not replace the graphics owner or force hardware support where none exists.

A subsequent actual native startup reported:

| Real native readback | Value |
|---|---:|
| Ray tracing master before initialization | 0 |
| Ray tracing master after initialization | 1 |
| Hardware Lumen / ray tracing / shadow support | 1 / 1 / 1 |
| Existing renderer owner capable and running | 1 / 1 |
| Hardware GI lighting mode | 0 |
| Authored directional source | 120,000 lux |
| Nominal solar source temperature | 5772 K |
| Volumetric phase asymmetry | 0.65 |
| Ray-traced sun and real fog-light injection | 1 / 1 |
| Authored physical cache exposure | EV 8 |

These are actual settings and admission readbacks. They are not a GPU image-space lux measurement or proof of the final rendered look, frame pacing, or visual acceptance. The native world proceeded to asset loading after this lease; the matched rendered examination remains a separate requirement.

## Actual first rendered material readback

The first native scene images have stronger direct light and cherry-crown colors, but still show pale soil in full sunlight, excessively sparse green slopes and very dark shaded character/grass. The same-frame native raw material readbacks demonstrate that the authentic forest-floor role actually exists: selected left/right forest floor median leaf weights were 73% and 75.3%, and the upper sunlit floor 76.8%. Actual unlit BaseColor was roughly RGB 155/135/100 in the selected patch, while visible sunlit RGB was approximately 245/228/191. This points to a combination of physical lighting/exposure, actual source color and role mixing rather than merely a missing dark-floor switch. Shaded bank near-floor values were approximately BaseColor 158/139/102 and Lit 84/93/91. Selected distant bank regions were almost entirely rock-weighted, providing independent evidence that beige hills also reflect actual wrong ecological/material classification.

The actual same-frame GBufferD channel was captured: 301,677 valid model-6 foliage pixels had decoded linear subsurface input median RGB approximately (0.2105, 0.1302, 0.1895); about 19.25% were zero across mixed material identities. In blossom regions the median was approximately (0.264, 0.193, 0.306), and near grass (0.073, 0.055, 0.012) with zero all-zero fraction. This shows real authored foliage transmission inputs are present, not their outgoing transmitted radiance nor a specific botanical family identity. We should preserve those authentic material inputs and correct the actual dynamic light and terrain balance, with matched shadow and sun evidence, rather than recolor the whole world.

### Actual sky comparison and calibrated eye adaptation

A comparison between two actual native candidate frames at the same bank landmark found the clear-blue sky region's displayed median RGB changing from approximately 190/207/217 to 157/186/209, with chroma spread increasing from 26 to 52. Other candidate differences mean no single-variable attribution, but the current atmosphere is visibly deeper and bluer rather than white. Preserve that atmospheric direction instead of trying to compensate for bare rock hills or pale floor material by adding more saturation.

An optional source-only local eye-adaptation alternative separates the true physical sunlight calibration from the original legacy metering units. It preserves the raw camera readback, requires fresh pose-matched real measurements and actual registered crown coverage, protects bright openings, and retains the existing bounded exposure response. It does not alter global illumination, fixed exposure, direct solar radiance or the old owner defaults. A valid bright or nonqualifying scene may correctly receive no local gain. Matched native auto/fixed tests remain necessary.

### Verified native source color-transfer defect

The pale leaf-dominant substrate was ultimately traced to a genuine source encoding mismatch. After waiting for actual texture compilation and excluding temporary gray/white placeholder resources, the standalone GPU sampling test independently matched two native sessions. Mip-zero RMSE versus the correct expected linear color was 0.22234 for the original texture and 0.01353 for the correctly declared tagged-source alternative; mip-four RMSE was 0.21378 versus 0.01752. The original instead closely matched the incorrectly interpreted encoded values. Both native sessions selected the same corrected source. Separate forest-floor and petal-undercoat material variants were authored and reopened, preserving the other material inputs and original content.

This is a measured source decoding fix rather than a baked artistic color adjustment. It must still be bound to the actual combined world and evaluated at equivalent illumination and camera settings. The earlier failed attempts that sampled texture placeholders remain negative evidence; no result has been retroactively relabeled.

### Matched native world material comparison

After binding the corrected authentic leaf scan, an independent screen comparison isolated 259,743 actual matched ground pixels with matching depth within two centimeters, stable six material-role weights, and the same camera orientation and field of view. Median encoded BaseColor changed from 157/137/100 to 135/105/79; actual exposure-normalized scene luminance median fell from approximately 141.2 to 91.0 in these selected pixels. The dominant leaf role remained about 76.8%, with essentially no rock contribution. This is a meaningful authentic substrate correction rather than a blanket exposure reduction. In the full combined image, other artistic changes also occurred, so the matched raw material measurement is the stronger evidence for the decoding correction.
