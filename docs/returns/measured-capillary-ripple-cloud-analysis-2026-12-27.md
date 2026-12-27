# Measured capillary-wave slope spectra — cloud analysis

**2026-12-27.** Independent public-data analysis; no new game build, material activation or lake calibration. Performed entirely off the owner's laptop while gaming.

## Sources and actual data

- Schultz, Gade, Buckley and Tenhaus, [Laboratory wind-waves experiments, PANGAEA.986901](https://doi.org/10.1594/PANGAEA.986901), CC BY 4.0.
- [Companion experiment condition table, PANGAEA.986905](https://doi.pangaea.de/10.1594/PANGAEA.986905?format=html).
- [Authors' accompanying article](https://doi.org/10.1029/2025GL118527).

The retrieved netCDF/HDF object is 4,918,317 bytes, SHA-256 `ed6c5285325df073016b03aa246f85bad709de0ddd7dec980d863f1a60ebc4af`. Direct library decoding found the actual PSD_sl array with experiment × frequency × phase axes of 20 × 1,501 × 20, frequency 0–150 Hz at 0.1 Hz intervals, and phase midpoints separated by π/10. Clean-water experiments 1–5 contain finite values throughout the selected arrays.

## Reproducible calculation

Convert reported spectral levels into linear relative density using

`P_rel(f,φ)=10^(PSD_sl(f,φ)/10)`.

For every phase bin integrate the **10–150 Hz** interval with the trapezoidal rule on the actual frequency axis; average across the available phase bins. Repeat for 10–20 Hz. Metadata identifies spectral levels as dB but does not explicitly identify the reference power or one-sided/two-sided normalization. The results below are therefore **relative integrated spectral power**, not certified absolute slope variance.

| Clean run | U10 (m/s) | u* in HDF (m/s) | Relative high-pass power, 10–150 Hz | 10–20 Hz |
|---|---:|---:|---:|---:|
| 1 | 5.02 | 0.166 | 0.069357854 | 0.0124073 |
| 2 | 5.70 | 0.204 | 0.089277257 | 0.0172570 |
| 3 | 6.07 | 0.238 | 0.118884330 | 0.0230064 |
| 4 | 7.28 | 0.289 | 0.141009724 | 0.0272262 |
| 5 | 7.95 | 0.339 | 0.225278013 | 0.0425229 |

The actual HDF reports friction velocity 0.238 m/s for run 3; the companion table gives 24.7 cm/s (0.247 m/s). Retain both readings and do not silently reconcile them.

Between endpoints, high-pass relative power increases approximately 3.248-fold, and the integrated 10–20 Hz component is approximately 18–19% of the measured high-pass total. The five phase lee/wind interval ratios were approximately 1.126, 0.984, 0.979, 1.023 and 1.068. All phase-maximum bins occurred at approximately +0.15708 rad. These are measured spectral relationships, not fitted coefficients for the game.

## Transfer limitations

The experimental depth, fetch and wind measurement height differ from the current experimental inland lake. This high-pass spectrum also mixes bound and free capillaries, offers no full directional wavenumber resolution, and omits slower bands: at the current signed depth of approximately 0.169 m, nominal free gravity-capillary dispersion places the 1.8 cm band near 12.82 Hz and the 3.3 cm band near 7.74 Hz. A 10 Hz high-pass measurement cannot legitimately seed all seven bands.

The measured trend provides a source-backed target for a separate high-frequency optical roughness study. It does **not** authorize deriving amplitudes for the existing lake, render calibration, gust timing, or adding water forces to sailing. Preserve the single actual shared wind/water owner, obtain suitable signed wet support and actual spectrum calibration, and require distinct matched native optical and frame-pacing evidence before promoting the dormant derivative.

No licensed binary game content or raw third-party dataset has been added to this repository.

## Optical cost review

The dormant finite-depth optical derivative already applies an analytically conservative unresolved-band summary. In its maximum two-region overlap, the shader can evaluate up to 112 directional modes and 254 additional texture-load operations per pixel. For isotropic world-space pixel spans of approximately 0.01295, 0.02375, 0.05613, 0.11153, 0.20867, 0.33099 and 0.48930 m, the conservative bound leaves 96, 80, 64, 48, 32, 16 and 0 individual mode evaluations respectively; anisotropic grazing footprints retain modes that are still resolvable. At 0.112 m, this is about 57% fewer mode evaluations than the maximum. These are mathematical operation counts, not actual GPU performance.

A camera-distance cutoff, quantized phase, directional subsampling or world-cache interpolation would not preserve the exact local phase and envelope derivative. The remaining exact candidates (skip trigonometric evaluation at zero resolved weight and skip unresolved variance at full resolution, while retaining source-integrity checks) require actual shader compilation and GPU measurements to establish benefit. Preserve the original dormant derivative until that evidence exists. No new GPU timing or optical acceptance is claimed.
