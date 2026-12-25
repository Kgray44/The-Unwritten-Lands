# Water pixel-footprint filtering — exact V5 private optical successor

**Scope:** source-only isolated candidate. No material defaults, physical owner, weather, sea floor, water geometry, actual flow, sail loads, brightness gain, decal, or release authority changed.

The actual 08ca three-buffer replay (`f6ce32ca5d7a87a59931c0c0f5e91d831e0148f813a1dbe6e921c906b7a2d350`) has three actual engine exits zero but holds the strict cadence gate (one endpoint interval .198935 s above .18 s). Independent actual offline measurements `3d3dbb1fc82ffd23d14279990bec812e4fde8ba0621e914a470abbb75d9f0ae9` show a real roughness pulse of +2.59, +1.43, +3.06 encoded levels with correlations .882/.771/.883, while normal R/G standard deviation changed only .03–.47 encoded levels and the visible Lit cue was not established. These are renderer observations, not a solved wind-wave or physical lead.

The governing main docs `108-UNDER-SAIL-DYNAMICS.md` and `Weatherglass/Living-Air/Consumers.md` require the same accepted local air sample, separate water-relative velocity/particle motion and physical loading, no second gust multiplier. This study changes only the optical representation of already accepted spectral slope variance.

Primary references: Epic UE5.9 [Bump Mapping Without Tangent Space](https://dev.epicgames.com/documentation/unreal-engine/bump-mapping-without-tangent-space-in-unreal-engine) explains screen-space pixel derivatives; Bruneton, Neyret & Holzschuch [Real-time Realistic Ocean Lighting](https://anato-data.inrialpes.fr/Publications/2010/BNH10/article.pdf), 2010, distinguishes geometry, resolved normals and unresolved BRDF slope variance; Olano & Baker [LEAN Mapping](https://userpages.cs.umbc.edu/olano/papers/lean/) demonstrates filtering unresolved normal distributions. This is a compact inland optical surrogate using UE's existing isotropic Single Layer Water roughness, **not** full anisotropic Ross/LEAN BRDF, ocean simulation or measured wave-height model.

## Why change the V5 filter?

V5 uses `1-smoothstep(.16,.48,max(footAlong/λ,footAcross/spacing))`. An affine unit-pixel footprint with directional half-phase argument `x = π dot(ddx(p),dir)/λ` and `y = π dot(ddy(p),dir)/λ` has exact box-averaged carrier multiplier `sinc(x) sinc(y)` where sinc(x)=sin(x)/x. At a one-axis .48 wavelength/pixel the exact magnitude is .662, but V5 currently suppresses that entire carrier. The max heuristic also treats one-axis and two-axis phase spans similarly. A fixed world-space wave's locally affine projected pixel area is anisotropic and can preserve more genuinely resolved slope at oblique views.

The candidate computes both actual screen derivatives once, uses the separable primary-lobe sinc for the carrier, and applies a conservative post-Nyquist taper from .5 to 1 cycles/pixel per axis. That taper is a practical alias guard, not an ideal low-pass guarantee; temporal alias/shimmer must be tested. The packet envelope and analytic derivative are kept locally constant over each pixel, with a separate conservative fade when the projected world-x/y footprint spans .5–1 lattice cells. This envelope gate is not an exact nonlinear envelope integral. No sign-reversing sidelobes, no boost above unity, no changes to wave phase or energy forcing.

For independent local random phases, resolved variance is `σ² H²` and unresolved `σ²(1−H²)`; their sum remains identical for any footprint. Existing roughness remains `pow(baseAlpha²+unresolvedVariance,.25)` and all output, WPO, volume, normal/opacity, sampler and parameter graph connections stay identical. With large footprints, unresolved detail still enters roughness; candidate does not add roughness or specular intensity.

## Source evidence

Exact actual native V5 package SHA `ad4a15ac9f6e31df55cb15837180727527d72e7655a20dfb529d0dd56dbe0a10` and authentic HLSL SHA `d1e417b2e39992f5b4557e8c684bbab5f4b6727b4c17f9fe984cbc49a471d614` were independently read from the existing private author stage. Source candidate HLSL SHA `422b311eba5d1b1f25b80e6e4d47572717167ccb3db00192d6e44505550db052`. Native helper duplicates exact V5 only into separate `M_WildwoodStudioInlandWaterPixelFootprint` and fresh reopens it with graph differences restricted to surface Custom HLSL. No native commandlet has executed on this candidate.

Five portable tests: affine pixel numerical quadrature vs analytic box mean; anisotropic and envelope cutoff; strict same total energy and physical owner/calm/fetch across actual spectral bins; exact prior actual binary/HLSL patch; native author-only graph source contract.

Illustrative 48-point deterministic CPU witness, wind (3,1)m/s, wet fetch8m, comparing **exact prior directional formula vs new formula at the same arbitrary derivatives** (not measured actual camera pixel footprints):

| ddx / ddy world metres | V5 mean resolved variance fraction | Candidate |
|---|---:|---:|
| (.01,0)/(0,.01) | .99998 | .98970 |
| (.03,0)/(0,.01) | .92212 | .94196 |
| (.06,0)/(0,.015) | .81859 | .83503 |
| (.12,0)/(0,.03) | .47561 | .64586 |
| (.30,0)/(0,.05) | .08232 | .23669 |

Total variance is identical in each pair. The improvement is a redistribution, not evidence of more physical wave energy. At very fine sampling the new exact area integration is slightly less resolved, as expected for any finite pixel. Native real footprint, WorldNormal/Roughness/Lit isolated buffer series and same wet mask/causal velocity are needed next. Require existing strict cadence and actual same camera, wave-normal spatial/temporal contrast, reflection disruption, no gain, no static decal, no shimmer at 720p and 1600p with unchanged renderer; inspect actual GPU cost. If contrast remains absent, do not promote or alter physical wind just to brighten a cue. No sail or real water-flow claim.
