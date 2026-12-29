# Staff, freight and flight

Play in a terminal from the [draft branch](https://github.com/Kgray44/The-Unwritten-Lands/pull/203). Use Python 3 and a C++20 compiler. The commands below ran on hosted Linux. The shore supplies the site, starter parts, two loose branches, folded track and parcel. The landing and flight passes use measured inputs from test fixtures. No Unreal application, actual controller or remote peer ran.

## Try the wing and the cabin

Run `python3 Tools/Aether.py --shore --play /tmp/field.ae` with a fresh journal. Enter each line separately.

```text
awakening
inspect
sketch
recover
gather 101
assemble
charge wing
glide rain
release wing
prime soles
short drop
drop test
shed rain
advance 15
fit wheel
equip
feed
advance 14
bank soil
fit track
stow
open breaker
rig cabin
load cart
trim cart
close breaker
raise cabin
advance 4
open breaker
works
save
quit
```

Run the same command in a fresh process. Enter the following lines.

```text
resume
works
lower cabin
advance 4
unload cart
restore track
natural
quit
```

The short drop should refuse because 4 cm leaves insufficient travel. For a dry flight substitute `glide` for `glide rain`. A second pass without recharging retains the mass with no impulse. Use `clear trail` to discharge a primed pad or end the rain field early. `stop cart` catches the cabin at a detent. Restore clearance before lowering. The cabin returns with the breaker open. A moving load must stop before saving.

## Try the captive hull

Run `python3 Tools/Aether.py --play /tmp/berth.ae` with another fresh journal. This separate practice fixture supplies the staff, test hull and freight.

```text
awakening
prepared
equip
load
load
trim
hoist
set sail
port helm
fairwind 0
advance 10
starboard helm
advance 10
dock
stow
save
quit
```

Try `hoist` before trimming to see the right station overload. With no flow the rudder cannot turn the moored hull. Try `furl` to remove the sail force. After restarting and entering `resume`, unload twice. A third unload refuses.

## What the runs established

| Path | Observation | Boundary |
| --- | --- | --- |
| Quartermaster into Kestrel | Staff #900 with shaft #101 and six fittings adds 1.01 kg to the 92 kg test rig. Per 15 J winding, dry output 10 J and full rain output 5 J at 24, 60 and 120 Hz within 1e-7 J. At 60 Hz the wake took 0.724653 and 0.367137 N s respectively. | Work includes the reaction stream. Loss is the remainder. The test rig starts loaded at 20 m. No vertical impulse. The native Sparrow derives its own base mass. |
| Landing pad | A 15 J trigger at 100 kg, 6 m/s down and 0.40 m clearance accepts 30 N s. Braking removes 175.5 J of kinetic energy. The rejected callback preserves the pad. | Projected dissipation only. No harvested energy or damage override. Native code requires worn boots and a walkable dry contact. The island tick can miss a fast approach. |
| Mantle | The existing ExplorerDrape cloth solver measured shoulder moisture 0.674914 in rain and 0.206006 under cover at six seconds. Immersion still exceeded 0.99. A new process restored nine seconds left from the 15 J, 15 s field. | Diverted rain remains outside the cloth model. No additional collectable water. The wardrobe exposes worn slots, without durable individual garment IDs. |
| Freight | Reuses bogie #54, installation #55 and parcel #307. Four half-metre steps took 44 J from the bench. Stored work 29.43 J plus 14.57 J loss. After restart the passive governor absorbed 29.43 J and unloaded #307 once. | Captive cargo only. Sweeps and weather vetoes are wired in the island source. The portable check exercises bounded drag, occlusion, trim, depleted buffer and save refusal during motion. |
| Tether | Quartermaster cargo balance yields 150 kg with two crates. The right reaction drops from 858.375 N to 735.75 N with trim. At ten seconds the port helm produced −0.0462191 rad yaw and 0.167653 m surge. Opposite helm mirrored yaw. Input was 0.485256 J from paid fair wind. | Four-metre berth with a 10 cm stroke and spring reaction. A tenth-scale native model is in the practice source. No free flight, navigation system, moving passenger deck or two-user control. |

The 15 J garment and wing actions use the same staff core. Removing an unused winding dissipates its reserve. The wing commits a release only after a loaded step. The accepted launch persists, while instantaneous thrust and pilot ownership do not. The repetitive bench command advances the test flight only. It does not move the island clock.

## Native controls proposed for Core

On a disposable Windward save use the [ordinary bank entry](Riverbank.md). Face the brass fitting. Semicolon cycles, backslash confirms and apostrophe cancels. Stow the staff before charging a wing. Use the existing Kestrel equipment route and F4 or left mouse to deploy. Verify menu interruptions, fold, transfer of possession, landing and remount. The Kestrel component uses the loaded rig for trim and movement proposals, then passes the accepted horizontal assist to CharacterMovement. Check the camera and low-altitude clearance before attempting a descent.

With boots or cloak worn, select `prime soles` or `shed rain`. Check static support, procedural Headland, open water, blocked input, unwearing and re-entry. Compare moisture on the cloak with the tunic and boots. To try freight, fit the wheel, feed, bank soil and install the track first. Rig the empty cabin at home with the breaker open. Allow 2.3 m of sheltered vertical space. Compare a blocked lift and a clear one, save at the upper latch and cold-return to unload. Use the separate developer bank's Captive hoist leaf for the scale hull.

The new editor case `Unwritten.Aether.FieldEquipment` covers the in-memory Waymark envelope and portable equipment transactions. This case, UHT, game and editor builds, native inputs, Waymark cold restart, rendered review, UE peers, performance, optional assets and packaging are **NOT RUN**. No live request was created.

## Standing cherry

The source catalog in [Yoshino B/C](https://github.com/Kgray44/The-Unwritten-Lands/commit/b6065e9bdd09438e1eaa8bbc315e918b269f39ac), [scenic cherry](https://github.com/Kgray44/The-Unwritten-Lands/commit/de9214f99364b1218f3cef61bfb894943fcb0dc1) and [open field](https://github.com/Kgray44/The-Unwritten-Lands/commit/006e2560e94e4fe49b719024a2d227794da58ed8) shares the base Stand.h blob `0c0c272c13d466d30e25cfd7ee50592611ef1dee`. Hanami scenery roles and measured proxies do not identify harvestable sweet cherry. The resolver recognizes red spruce, sugar maple and paper birch from the admitted form table. Unknown codes stay unknown. The generated study again found no eligible sweet cherry among 1,705 accepted parents. The manuscript explains why loose stock is available.

A positive caller requires a registered nondecorative standing form, a world-owned section survey for that exact canopy member and an exclusive writer for retirement and the Waymark field together. The owner must call FirstLight::SettleCherry under that lease. No synthetic registration, tree or retirement callback was added. The terminal delivery fixture remains separately labelled in [the matrix](FirstLight.md#evidence-by-phase-and-owner).

## Reproduce

Run `python3 Tools/Aether.py`, then `python3 Tools/Aether.py --sanitize`. The optional pinned header overlay uses `python3 Tests/Aether/Candidate.py` with the [documented pins](FirstLight.md). Keep the portable source unchanged while each command builds. During development two builds linked different Session layouts after a header edit and aborted in Manuscript and Channel. Discard those mixed builds. Use only the fresh builds on stable source reported on the PR. The Kestrel obstruction test now checks the owner's valid folded response and zero thrust.
