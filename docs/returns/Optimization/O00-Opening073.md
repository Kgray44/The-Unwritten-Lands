# O00, O06 and O07 · The first retained second

Optimization · `codex/optimization-host-pressure` through `7ca5dd1` · [register](README.md) · [work diagnostic](O00-Work.md). Production base through `aee56e7`. No pressure policy, cloth or timing defaults changed.

## What changed

The closed 073 settled Host put all retained slow intervals inside the first second. The 072 run spread them throughout capture. [StartWindow](../../../Tools/Performance/Observatory/StartWindow.py) at `a6c922b` uses the first complete CSV rows beginning at raw 5 and includes the interval that reaches 1,000 ms. The cut must precede the release row. A shorter sprint yields two unavailable groups. The remainder keeps all other retained rows through the original five-row trailing trim. No interpolation or outlier removal.

[Opening](../../../Tools/Performance/Atmosphere/Opening.py) selects once using recorded FrameTime. [Deferral](../../../Tools/Performance/Governor/Deferral.py) and [WorkReceipt](../../../Tools/Performance/Observatory/WorkReceipt.py) reuse those same indices. A long callback, coarse CPU accounting or a pressure latch cannot move the boundary. Pressure history continues across the cut. The full, trimmed, fixed fourteen-row and post-release reports remain available.

| Host | First retained rows | Duration ms | Hz / 1% low | Worst ms | Later Hz / 1% low | Over 33.3 ms, first / later |
|---|---|---:|---:|---:|---:|---:|
| 071 | [5,56) | 1010.214 | 50.48 / 38.94 | 25.68 | 55.31 / 38.88 | 0 / 0 |
| 072 | [5,39) | 1004.010 | 33.86 / 26.40 | 37.89 | 38.55 / 21.84 | 5 / 15 |
| 073 | [5,37) | 1023.214 | 31.27 / 20.67 | 48.37 | 42.15 / 31.23 | 10 / 0 |

In 072, all four direct critical GPU memory readings were in the first group. The advisory held critical on 26 other first-group rows and 379 later rows. All twenty slow rows had warning readings. In 073, the 32 initial rows comprised 26 warning and six unknown readings. Nine of the ten slow rows had warnings and one was unknown. The later 405 warnings and 50 unknown readings coincided with no intervals above 33.3 ms. This does not identify a cause. Neither route contains the additional WorkAudit clocks. The 1% low in each early group is just the slowest interval because each group has fewer than 100 rows.

**FAIL** for 60 Hz paired mean. These are distinct single runs with different source and machine conditions. No performance attribution, independent-endpoint or shipping result. Use untraced repeats followed by the separate timing experiment. Preserve full raw timing alongside any trimmed comparison.

## Boot-contact compatibility

[Embodiment #38](https://github.com/Kgray44/The-Unwritten-Lands/pull/38) changed wardrobe and drape again at `e72e036`. Four earlier checks rejected the updated files as expected. `16b428b` accepts the reviewed wardrobe blob and tests a visible zero-step display. A boot-only contact can refresh even when shirt fitting returns early. Counting actual display entries avoids deriving them from solver steps. The test cannot tell which visual contact caused a display. Keep Tunic and Display inside Cloth when totaling scopes.

`d609633` adds a sixth [solver replay](../../../Tools/Performance/Experience/Drape/Replay.cpp) with both boots fitted, a folded shin on each side, projection checks with the boots disabled, a forward sprint and travel-phase parity. The original five routes and midpoint reset are retained. The timed workload still uses the pack and tide route. It cannot measure the new sprint.

* **PASS** on MSVC C++17 `/O2 /W4 /WX /permissive- /EHsc` with both `/fp:precise` and `/fp:fast`. Six routes × 360 steps, the original and five alternatives on Character from local integration `db14ecd`, identical solver inputs to `e72e036`. 2,438 links, 39 pinned. The packed solver object measures 72,512 bytes versus 83,096, a 10,584-byte difference. No total memory or timing benefit inferred.
* **PASS** for 465 current and 79 historical checks on isolated source tree `d47fea1` with #36 `2c5bb4d`, #38 Character `e72e036`, the six #39 files `2f66645` and #40's three solver fixture files `86bc364`. This specific composition excludes any newer steering and input edits. Use `python -B -m Tools.Performance.Qualification.CampaignTests` with the matching sources. The timing proposal passed check-only application.
* **PASS** for the original ExplorerDrapeTest on Original and Combined in precise mode and Combined in fast mode. The native runs include 25,620 sleeve contacts and 122 opposite-side checks. Hem motion differed across compiler modes, so compare only within the same mode.
* **NOT RUN** for new UE build, shader or garment equivalence, actor-level boot contact through a camera transition, live clock alignment, matched performance, packaged play and independent clients. Keep the proposals off. Core and Embodiment should repeat the controlled Wren Host route, the boot survey separately, and Stride for water contact. Reverting the tools withdraws the readouts without world or save changes.
