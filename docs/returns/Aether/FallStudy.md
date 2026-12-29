# Rings beneath the fall

**Playable on hosted Linux.** Follow the second ring back upstream, test the water with your staff, and work out which mark belongs in the book. The pattern you learn can guide water from the header to the roots of a shoot. Take the staff home to the lantern.

## First outing

From the private checkout with Python 3 and a C++20 compiler, choose a fresh journal.

```sh
D=$(mktemp -d)
python3 Tools/Aether.py --shore --play "$D/field.ae"
```

Enter one command per line. The quick route uses `assemble` directly after gathering. Here is the hands-on route.

```text
cascade
inspect
sketch
recover
gather 101
shape
mount
wind
grip
assemble
fit wheel
fill header
advance 1
equip
pulse quick
advance 1
pulse slow
advance 1
pulse even
book
```

Read the echoes in millijoules. The bars compare them to the strongest reading. Try `sketch slow`, `sketch even` or `sketch quick`. A wrong guess leaves a crossed-out mark. A correct one teaches **Dew Stitch I**. Read the page again at any time without spending charge. If you would like help, stow and save at this point before sketching. See the guest route below.

```text
advance 1
dew stitch
book
light
aim
cast
steer
bind
stow
advance 20
save
quit
```

Relaunch the same Python command with the same journal. Enter `resume`, `book`, `advance 40`, `unbind`, `natural`, then `save` and `quit` to keep ordinary play. If a pulse refuses, check that the staff is equipped, the probe is attached, the brake is released and one second has passed. A spent nutrient supply cannot be replaced by a stronger pulse. Keep the earlier save if you want to revisit the puzzle.

## A second pair of eyes

After measuring all three bands, enter `stow`, `save`, `quit`. Use two Linux terminals on the same hosted machine, with the same private directory assigned to D. Let the host start before the guest.

```sh
python3 Tools/Aether.py --shore --crew "$D/page.sock" --play "$D/field.ae"
```

```sh
python3 Tests/Aether/Passenger.py "$D/page.sock"
```

Host enters `offer study`. The visitor receives only the three readings in slow, even, quick order and a one-use ticket. They can enter a sketch command or `release`. The host can `dismiss` the invitation. After dismissal the visitor can use `wait` for another. Each guess needs a new invitation. The host saves and quits. Return to the ordinary terminal command, `resume`, `book`, `equip` and continue the outing. The Linux host grants one annotation on its page. It never grants casting, a crystal or the visitor's own learned edition. The socket is a local process exercise with no Unreal endpoint.

## What changed at each fall

Use `millbank` as the first command in another fresh journal to repeat the experiment at the lower site.

| Coast v7 seed 1166 | Lower bank | Upper cascade |
|---|---:|---:|
| Inlet → tail | 0 → 1 | 1 → 8 |
| Measured drop | 321 mm | 4,041 mm |
| Impounded | 13,501 mL | 1,073 mL |
| Slow, even, quick return | 106, 1,590, 561 mJ | 192, 36, 26 mJ |
| Winning interval | 256 ms | 640 ms |
| Header after one dose | 13,401 mL | 973 mL |

The terminal uses actual Coast terrain, creek geometry, discharge and RunOfRiver allocation. The first 5.1 m candidate failed the mount distance limit. The upper search checks a 12 m three-dimensional run, dry work surface and 3.5 m intake reach. The stock, fittings, lantern, header, nutrients and Artisan plot are supplied test fixtures. These two isolated journals are alternative starts. They confer no ordinary-world material rights. Only the connected span may feed the study. The older remote fill trial remains outside local discovery.

**Response model.** The upstream echo is fictional. Its interval is the equivalent free-fall time for the measured head plus a site-specific offset of up to 8 ms on an independent channel. A 2 J pulse at interval T returns 1,600 / (1 + ((T − interval) / 100 ms)²) mJ rounded to the nearest mJ. The water and terminated pickup dissipate the entire pulse. No resonance energy recharges the staff.

**Water and work.** Dew Stitch spends 4 J. A staged 100 mL transfer uses the existing header and garden feed and commits only if Artisan Grow accepts a 2 cm³ increment and the station water balance closes. One nutrient is consumed. The signed potential change uses the header midpoint, basin level and existing 20 cm bed above the tail. A descending dose adds its lost potential to dissipated energy. On the upper route, 10 J of staff input and 3.73832 J of released head produced 13.7383 J of heat. A second dose uses the last nutrient. The next refusal consumes nothing.

## Evidence

* **PASS** Interactive hosted terminal, hands-on upper route. Sketched even before slow. Cold process restored the rejected mark, learned page, 100 mL at roots, 12 cm³ shoot, 973 mL header, staff #900 with core #41 at 290 J and binding 30 with 200 J. Forty seconds later the lamp reached zero. Unbound and switched to Natural.
* **PASS** `python3 Tests/Aether/FallReturn.py` and `python3 Tests/Aether/FallReturn.py --sanitize`. Separate processes exercised a partially measured page, cold reads, revoked and stale grants, guest annotation, two lower doses, refused third dose, lamp and second site. Lower route ended with 13,301 mL in header, 200 mL at roots, 14 cm³ shoot, 286 J in staff after binding. `python3 Tests/Aether/MillReturn.py --sanitize` preserved the courier regression. A separate e50f3cfe writer saved a remote high fill. The new reader refused a local pulse and kept the original journal byte for byte.
* **PASS** Core FallStudy tests with explicit Stroke fixture and fresh reader. Refused obstruction, wrong owner, broken winding, disconnected sensor, insufficient rate or energy, jam, unsuitable habitat and duplicate spend. Normal and instrumented portable suites plus pinned header overlay and focused reruns. Independent GCC C++20 Quartermaster PackGraph and IndividualHistory, Artisan Cultivation and ForestToBench, Confluence ReachFields with 8,250 fitted rates.
* **FAIL** Unchanged Character/Tests/ExplorerDrapeTest.cpp line 388 under GCC C++17 -O2 with EXPLORER_TEST_MAIN. Settlement difference (1.95, −0.60, 0.32) missed the squared threshold 4.
* **NOT RUN** Editor, UHT, real input, live Waymark, visual review, peers, display scaling, performance, optional assets and packaging. Source uses the existing shore, lamp identity, Island channel, crop and Grimoire. The ink plate draws one ring group per observation and one leaf pair per accepted dose. Reduced motion suppresses the water animation. This design still needs rendered review.
* **Qualification** On a verified hosted-only machine build Editor and Development, check Shipping exclusions and run Unwritten.Aether.FallStudy. In solo Windward, use the opted-in built lamp shore and a wheel by a wet connected reach. Fill the header at the brass. Open the Grimoire with DC scope closed. Choose a pulse, dismiss, confirm equip then confirm at the brass. Compare measured labels and sketch. Test a blocked intake, brake, high contrast, reduced motion and 130% lettering. Save after a dose and cold restart twice. Confirm plant, core, lamp, hidden effects on departure and clean input on re-entry. Native peer invitation needs a separate authenticated owner. Delete only disposable test saves. Leave Foundry disabled.

[Phase matrix](FirstLight.md#evidence-by-phase-and-owner) · [Mill courier](MillReturn.md) · [Ordinary passenger deployment gates](LiftShop.md)
