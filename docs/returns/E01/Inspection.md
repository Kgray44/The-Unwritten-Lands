# Character rain at inspection distance

Core review requested for the shared `USpindrift::Rainfall` in Rainfall.cpp on 33f2cfb. The camera in Cedar-film shows large white discs near the shoulders and above the head, particularly in 00324. The shared body impacts are a likely contributor. The character itself adds no splash emitter. With the inspection lens a 1.64 cm half-width at 84 cm projects to 47.8 pixels across at 1014 px width. A 144 cm/s drop has a projected long axis of 109.7 px before alpha shaping. These are full projected quads, not a measurement of the visible opaque area.

Proposed isolated adjustment for Core. Keep the existing random draws, hit times, visibility test, flight and frame of reference. Add a trailing `bool bBody=false` to FSplash and write the Strike lambda's Body argument as the last value of its initializer. Calculate WidthScale once just below HalfFov. Inside the splash loop use Along = (P−Eye)·Forward, Body = B.bBody, Size = double(B.Size) and Speed = V.Size(). Apply the following for splashes passing the current distance cutoff. Use double precision and include algorithm and cmath if using the standalone snippet.

```cpp
// Compute once from the inspection or follow camera.
const double WidthScale=std::tan(HalfFov*3.141592653589793/180.)*.0032;
// In the splash loop, for positive Along > 46 cm only.
const double Budget=Along*WidthScale;
const double HalfWidth=Body ? std::min(Size,Budget) : Size;
const double RawSpan=1.+Speed*.009;
const double HalfLength=Body ? std::min(HalfWidth*RawSpan,2.*Budget) : Size*RawSpan;
const double OpacityScale=Body ? .56+.44*HalfWidth/Size : 1.;
```

Use `const FVector Axis=(Forward ^ V).GetSafeNormal();`, `Side=Axis*HalfWidth` and `Span=(Axis ^ Forward)*HalfLength`. Multiply only Quad's alpha by OpacityScale. Leave illumination, age and the ground branch unchanged.

PASS numerical fixture with MSVC, 960 combinations. Half-angles 22.5, 30, 45, 55 degrees, distances 46.1, 60, 84, 99, 126, 325, 520, 900 cm, original half-widths .71, 1.14, 1.64 cm, speeds 0, 78, 144, 320, 490 cm/s, body and ground. Body projections stay within .32% and .64% of screen width, positive and no larger than the originals. At 84 cm the example becomes 3.25 by 6.49 pixels at .590 times the original opacity. Ground dimensions and opacity stay unchanged. NOT RUN in the renderer. Recheck with the same Cedar-film and RainAudit routes at normal and inspection FOV, compare storm frames 120–224 and check shoulders at normal follow distance. Roll back the splash member and dimension adjustment together. No character-side fork of the shared effect.
