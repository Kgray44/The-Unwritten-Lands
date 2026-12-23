# Kestrel continuation qualification

Portable tested head: e9c73ad06154d029df48c0387c38c2b370267fd9. GCC 14 C++20 strict warnings and UBSan.

New: validated movement snapshot and stale environment rejection; opt-in native bridge source (UHT/UBT NOT RUN); real polar trace and coefficient/opening controls for the lab; broader height/wind/hitch/late opening matrix. /1000 m case reaches 600 s cap before contact and remains explicitly unlanded. Initial crosswind test fixed ground velocity and thus changed initial air direction; matched relative velocity distinguishes drift. No actual game-world flight proof. All nine portable suites passed. Local lab first candidate remains live; this upgrade was independently CLI-tested, not deployed over a live user session yet.

```text
PASS Kestrel aerodynamic force, relative flow, stall, folding, finite boundaries
PASS Kestrel assembly and polars: best L/D 7.22 / 9.37 / 8.62, min sink 1.68 / 1.08 / 1.44 m/s
height 5: contact 1, 1.127 s, 9.55 m, energy error 0.0567 J
height 20: contact 1, 8.171 s, 96.54 m, energy error 1.4664 J
height 50: contact 1, 28.558 s, 346.76 m, energy error 1.6499 J
height 100: contact 1, 60.637 s, 739.84 m, energy error 1.6499 J
height 250: contact 1, 157.054 s, 1921.33 m, energy error 1.6499 J
height 500: contact 1, 317.748 s, 3890.47 m, energy error 1.6499 J
height 1000: contact 0, 600.000 s, 7349.16 m, energy error 1.6499 J
PASS Kestrel height, late opening, hitch, wind and 24 sequential glider fixtures: 175.004 ms (not frame time)
PASS Kestrel authority, opening, duplicate suppression, obstruction and control rate
PASS Kestrel living air: wind direction, finite thermal, shelter, physical lookahead
PASS Kestrel movement boundary, stale-frame rejection, presentation, safe folded recovery
PASS Kestrel scenario: flat 1.019→1.022 s, ridge 60.637 s / 739.8 m, banks 56.5 / -56.5 m, max energy residual 1.6499 J
PASS Kestrel versioned opening snapshot and stale environmental identity
PASS Kestrel tow: shared transmission, insufficient speed, corrected gearing and exact release readback
```
