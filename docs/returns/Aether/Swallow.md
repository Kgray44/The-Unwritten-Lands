# Swallow · a constellation flies home

Run from the private checkout on Linux with Python 3 and a C++20 compiler. These are portable terminal controls. Keep the same shell for the return trip.

```sh
D=$(mktemp -d)
cat Tests/Aether/SwallowWalk.txt - | python3 Tools/Aether.py --shore --play "$D/bend.ae"
```

[The opening walk](../../../Tests/Aether/SwallowWalk.txt) performs the actual actions and leaves you holding a staff at the water. To play the whole thing yourself, omit the pipe and type that file one line at a time. Begin at the millbank, inspect the brass, recover the core and choose the scarred branch. Assemble, fit the wheel, fill the header, listen for the strongest echo and learn Dew Stitch. Bind Light before setting out. Go north, east, east and mark a petal. Do that three times. The last harebell is 195 cm below the brass. Look for water to the north.

**Draw a wing.** The four stars form a diamond. Choose three measured squares in increasing order with one point on the diamond. Try a left wing with `wing 125` or a long right wing with `wing 239`. You can redraw the diamond first with `star 1` through `star 9` or enter a complete shape such as `stars1 s13579`. The latter pairs with `wing 245`. Use `map` to inspect the joint and the cost. Leave the diamond unchanged for these measurements.

```text
wing 125
light pool
map
send twins
advance 2
map
stow
save
quit
```

W moves uphill on the map. V marks a solo flight. The clock advances with steps or `advance`. Reading the book is free. On this path a full diamond gives you a choice.

| Command | Speed limit | Duration | Light in flight | Delivered | Extra burn at 5 W |
| --- | ---: | ---: | ---: | ---: | ---: |
| send swallow | 1 m/s | 12 s | 12 J | 68 J | 13.6 s |
| send twins | 2 m/s | 8 s | 24 J | 56 J | 11.2 s |

Solo needs no second wing. Each leg rounds up to the next whole second. The optical packet carries only what remains of the 80 J after any time spent lighting the pool at 4 W. Start before the pool fades. Wait for enough space in the lamp before lighting the pool. The 300 J limit applies at launch. The packet uses the existing paid charge throughout. No water is withdrawn for the image.

**Return.** Run `python3 Tools/Aether.py --shore --play "$D/bend.ae"`. Enter `resume`, `map`, `advance 6`, `book`, `save`, `quit`. The survey cursor starts at the brass. The twins reach the original binding 24. Its 135 J at restart pays 30 J during those six seconds, then receives 56 J for 161 J. Another second takes it to 156 J. For a solo flight saved after two seconds, use `advance 10`.

**Change your mind.** Before stowing, use `fold pool` at the sounding bank. The original core must have room. After two seconds of twins you recover 74 J once. To walk back, repeat west, west, south three times. At the brass use `unbind` to recover residual lamp charge when the core has room. Use `natural` after landing or recall. Keep this test journal separate from ordinary saves.

## A second hand on the page

The optional drawing exchange runs between local Linux processes. Only a cell pattern and a one-use invitation cross the socket. The owner sees the offer before committing. A kept sketch is a copy. It grants no ongoing access, tracking, launch or spending rights.

1. Start a fresh opening walk. At the diamond, enter `stow`, `save`, `quit` before lighting it. Do not open the same journal for writing twice.
2. In that shell, run `echo "$D"` and then `python3 Tools/Aether.py --shore --play "$D/bend.ae" --crew "$D/wing.sock"`. Wait for ready.
3. In a second terminal in the checkout, run `python3 Tests/Aether/WingGuest.py /actual/private/directory/wing.sock` with the printed directory. The host types `offer wing`. The guest sees the star grid and can enter `wing 239` or `release`.
4. The host types `review wing`. The guest can withdraw with `release` or disconnect before acceptance. The host can `dismiss` or `keep wing`, then `save`, `quit`. Close the guest with `quit`.
5. Reopen the ordinary terminal command above. Use `resume`, `book`, repeat north, east, east three times without adding marks, then `equip`, `light pool`, `send twins`. The extra walk costs 45 J of lamp light. The arrival balance is 116 J.

**Return another night.** The accepted drawing survives even after the lamp runs out. Resume at the brass. Walk the nine steps, equip and light the same pool. With 24 J left the twins would arrive empty, so launch is refused and all 24 J can still be recalled. On a fresh 80 J diamond let the water shine for one second, then send twins. They rekindle the dark lamp with 52 J. The lamp has 2 J after ten seconds and is dark by the next second. No new guest grant is required to use the saved copy.

## Evidence and limits

```sh
python3 Tools/Aether.py
python3 Tools/Aether.py --sanitize
python3 Tests/Aether/Candidate.py
python3 Tests/Aether/SwallowReturn.py
python3 Tests/Aether/SwallowReturn.py --sanitize
```

* PASS on the full portable, ASan/UBSan and pinned candidate suites. The final preview and map changes were also checked with a full ordinary and candidate rebuild, focused sanitized writer and reader and both builds of SwallowReturn.
* PASS in interactive terminals. I recalled the twins, saw core 41 rise from 202 to 276 J, refused a repeated fold and sent the solo light instead. Flight 48 resumed at four seconds with 76 J in the air. Binding 24 rose from 115 to 143 J over the final eight seconds. Core 41 held 196 J. A separate host and guest kept wing 239 and reopened it from disk.
* PASS with fresh processes. Generated Coast v7 seed 1166 supports both the lower 321 mm fall and upper cascade. The lower test accepted wing 125, spent 24 J in flight and delivered 56 J. The upper used the slow echo and delivered 68 J. Both runs retained the old lamp identity. Decline, withdrawal, dismissal, duplicate, unauthorized action, wrong sequence, disconnect and stale session were exercised. The first test omitted the 20 s lamp burn and actually had 216 J. Restoring that step produced 116 J.
* PASS on the separate flat fixture. Five seconds at 3 W leave 65 J. Split at 2499 ms, restore, stop one millisecond before arrival, cross it and compare to a single long interval. Missing support, blocked route, wrong core, dry wing cell, stale reader, full core, full lamp, duplicate launch, disallowed rule change and repeated recovery preserve custody. Full-core refusal now checks room before canceling.
* PASS on prior Poolglass, Kingfisher, Afterrain, fall study and mill return scripts. PackGraph, IndividualHistory, Cultivation and ReachFields passed independently. Unchanged ExplorerDrapeTest line 388 still FAILS with settlement difference 1.95, −0.60, 0.32 cm.
* Practice supplies bank stock, fittings, loose core and lamp. The player crafts the staff. The current generated canopy survey found zero registered sweet cherries. No standing harvest grant, ordinary long-stock rights or autonomous timber publication is claimed.

**Native NOT RUN.** Core can first run `Unwritten.Aether.Swallow` on an eligible isolated editor build. This exercises a flat model fixture. Separately walk an opted-in Windward shore with a placed lamp and supported workshop. Draw three clear dry marks ending by a wet sounding. In the Grimoire enter `/stars1 s2468` and `/wing 125` on compatible cells. Dismiss, equip and confirm each edit at the bank. Light the pool and select the return. Check tip visibility, swept clearance, an occupied or missing lamp, reduced motion, 130% text, pause, possession change, cold Waymark and teardown. Confirm that the existing nine points follow the shape and a single amber light reaches the lamp. The native source uses a local wing entry. The private Unix guest exchange has no Unreal peer transport. No engine build, rendering, captures, native controls, performance, vendor trial, package, peer or owner acceptance is implied. Foundry remains disabled in draft #203.
