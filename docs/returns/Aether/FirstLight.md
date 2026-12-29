# First Light at the practice bank

**29 December 2026 · Hosted implementation in progress · [Draft #203](https://github.com/Kgray44/The-Unwritten-Lands/pull/203)**

Play the terminal outing from the root of `feature/aether-first-light-hosted` with Python 3 and GCC 14 or another C++20 compiler. Use a private, writable journal path outside the checkout. Compilation is temporary. Nothing contacts Foundry.

```sh
python3 Tools/Aether.py --play /tmp/bend.ae
```

Type one line at a time. The short route supplies a fitted staff and a 600 J crystal.

```text
awakening
prepared
equip
light
aim
cast
steer
bind
advance 20
save
quit
```

Run the same command again and enter `resume`. The core has 300 J. Lantern #7 holds 200 J, binding #8. Try `advance 39`, then `advance 1`. The final 5 J goes dark. Try `unbind`, `mill`, `natural` and `quit`. Only explicit saves update the journal. Choose a fresh path to reset. Resume a valid existing journal before writing it. An invalid journal is left in place. Inspect any interrupted .part file separately.

## A longer evening

Use a fresh journal. Enter the following instead of the short route. The setting and objects here are practice fixtures. The terminal describes the bank in text. There is no generated waterfall or continuous walk.

```text
natural
cast
awakening
bank
inspect
sketch
recover
gather 100
gather 101
assemble
equip
light
loosen
aim
scope
tighten
aim
cast
invite
decline
steer
bind
advance 20
save
quit
```

The first cast, protected member and loose winding should be refused. The operator exercised this transcript interactively. A new process restored cherry #101, core #41, binding #18 and 200 J. The winding preview showed 45° and a falling edge at sample 18 of 32. Compare `freeze scope`, `zoom` and `live scope`. This fictional test signal is calculated from the chosen load and fault. It is not measured hardware telemetry. Try the smooth #102 and stage `shape`, `mount`, `wind`, `grip` before `assemble`. Cancel leaves the branch in stock. Quartermaster changes the actual practice member history and installed set. Brass, grip, winding and focus are supplied. The loose crystal has a single charge balance through removal and refit.

After resume, run `advance 40`, `unbind`, `mill`, `teach`, `edit East 12 4 -1`, `book`, `autumn`, `advance 2`, `sample`. The original edition remains clockwise. Another option is `cancel`, `updraft`, `stow`, `advance 10`, `sample`. Type `help` for receiver experiments. Companion commands switch roles in one process. `survey` reads practice state. `natural` suspends this trial and refuses a transition under the beam or on the ice. It cannot test an old Unreal save.

## Reproduction and observations

```sh
python3 Tools/Aether.py
python3 Tools/Aether.py --sanitize
git apply --check docs/returns/Aether/Kestrel.patch
```

The first two commands compile the production FirstLight.cpp and its real dependencies in a temporary folder with C++20 and warnings as errors. Sanitizers are GCC address and undefined behavior checks. The harness launches independent writer and reader executables. Journal replay is limited to 8192 accepted local commands with an integrity check. The practice clock uses integer seconds. There is no charge for wall time while the program is closed. No live world or inventory owner is replaced.

| Check | Hosted observation |
| --- | --- |
| Conversion | 500000 J at 70% gives 350000 J useful and 150000 J loss, 356.779 m, 83.652 °C or 3500 s |
| Rate | 120 W input gives 84 W useful. One-second errors at 24, 60 and 144 Hz were 0, +4.26e-14 and −5.68e-14 J. The 1e-9 J bound permits accumulated double rounding. Lamp comparisons use exact integers. |
| Lamp | Zero transfer loss. One 300 J transfer at 5 W. Separate readers reached 5 J at 59 s and 0 at 60 s without draining the handheld core. |
| Mill | 600 J from one field cell equals 150 J test lamp, 280 J core, 70 J heat and 100 J buffer. A ten-second test load is separate from the bound fixture. |
| Air | 6 m front at two seconds. Peak 3.99996 m/s versus 0 at 40 m offset. Matched three-second Kestrel movement proposals with gravity integrated once ended at 24.3172 and 16.4518 m, starting at 20 m and with the control displaced 60 m. A rounding mismatch near zero thermal start initially invalidated a sample. Clamp only within 1 ns of the epoch. |
| Beam | 613.125 and 367.875 N, 1962 J. Two 500 N grips fail. Moving the right grip to 3 m balances them. The 4 m statics regression and 3420 mm Homestead seat fixture are distinct. Installation consumes one practice rack member. |
| Adversarial | Invalid numbers, stale revisions, altered and incomplete journals, occupation, actor mismatch, duplicate/reordered requests, loss of grip, missing ground support, protection, finite reserves and cancellation exercised in Tests/Aether. No real peers. |

Existing Tests/Kestrel/LivingAir.cpp, Tests/Quartermaster/InstalledMembers.cpp and Tests/Quartermaster/InstallationReceipt.cpp passed separately with GCC 14.2, -std=c++20 -Wall -Wextra -Werror. An optional header overlay check is reproducible with the objects for #170 and #136 available locally.

```sh
git fetch --depth=1 --filter=blob:none origin refs/pull/170/head refs/pull/136/head
python3 Tests/Aether/Candidate.py
```

This overlays only HomeSpan.h and HomePhysics.h from ffa801440e8b51c4b3859bfd74559eff9f2c97c4 and LivingAir.h from 57776633ad5cc33dc35403f958f382d1973c7d37 in a disposable folder. It does not merge or qualify either PR. No runtime dependency on those drafts. Reviewed separate boundaries include Compass #135 ec6cef97313af44891b39534b9e9eb473d1a2f03, ordinary assembly #181 7fa3f5735a3ac9ce16beb6494944f708ca655105, air #130 e8c3752f8c02878177f1ddff4c358ae1c5171b7b and #134 405a426f84e1fa298b0c77cefdf3616f504f6e02.

## Native route proposed for Core

**NOT RUN.** UHT, Unreal compilation, editor, actual controls, screenshots, rendering, peer processes, packaging and acceptance remain open. Use the UE 5.9 Development target and an isolated profile. Start Windward with the Wayfinder mode override.

```text
/Game/UnwrittenLands/Worlds/Maps/L_Windward?game=/Script/UnwrittenLands.WayfinderMode
```

1. Enter solo play. On dry, level ground with clearance and equipment stowed, make an ordinary Waymark with K. F10 → Settings → Developer → First Light at the bank places the existing practice bank 255 cm ahead. Use F10 to return. This is a temporary site.
2. Face the small brass cage on the tray. Backslash confirms the suggested step, semicolon advances without confirming, apostrophe cancels the channel. Defaults are proposed. Local GameUserSettings.ini section [AetherPractice] accepts Next, Confirm and Cancel key names. Avoid remapped conflicts. No dedicated controller layout has been qualified.
3. Confirm inspect, sketch, recover, gather 101, assemble, equip, light, aim, cast, steer and bind. Look toward the cage with clear path from grip through tip. Steer currently snaps to the socket. Opening the menu or switching equipment stows the staff. Inspect Grimoire under Developer. Use Save First Light with no active channel. Note residual charge at save.
4. Quit the process. Load the same ordinary Waymark and select Resume First Light from 2–4 m away. Recheck the identity, pose, charge and the next decrement. Repeat twice. A changed world ID, unsupported pose, obstruction or invalid record must prevent restoration. The menu's delivery bank toggle removes the temporary bank. Return to ordinary play without launching the practice. No extension was added to Waymark.
5. Verify the source path from UnwrittenLands module through AHorizonMode, AHorizonController, AWayfinderHUD and SWayfinderMenu to AQuartermasterPracticeBank. Its TickLight reads local logical input, traces grip and tip, calls Session::submit and draws with transient bank components. Closing or losing the pawn removes the actor. Two UGameplayStatics practice slots alternate by generation with CRC, world key, pose and journal verification. The Editor automation name Unwritten.Aether.PracticeModel covers only the model.

The [separate Kestrel patch](Kestrel.patch) applies to the admitted base plus this branch. Core and Kestrel should review the optional wind consumption at their next boundary. The patch has only been checked for applicability. Replace its per-frame fixture lookup with an owner registration before wider use. It assumes open exposure and must be reconciled with #136. Do not apply it on top of a second air implementation. Omit it to roll back the consumer. Remove this feature range to roll back the trial. Keep any isolated saves separate.

## Evidence by phase and owner

All rows are partial. PASS applies only to named portable checks. All native and human acceptance cases remain NOT RUN.

| Phase | Owner | Current implementation and proof | First missing connection |
| --- | --- | --- | --- |
| AE01 | World Rules | Six practice profiles, peak limits, blocked transition tests | Compass recipe, all settings, real matched old-save controls |
| AE02 | Aether Resonance | Conversion, finite lamp, mill and two-probe preview | Regional fields, instrument calibration and measured circuits |
| AE03 | Wandwright, Arcana | Practice discovery, scarred member, manual staging and recovery | World gathering, real component lots, timber and nine core families |
| AE04 | Grimoire, Enchantment, Veil | Interactive portable journey, native bank source and two generations | Real waterfall and mill, manuscript art, smooth steering, UE restart |
| AE05 | Spellcraft | Bounded Autumn edits and copied edition, Light wattage | General grammar, named Light copies, exchange and native editing |
| AE06 | Elemental | Eight wind actions and Kestrel proposals | Owner wind injection, actual sail, foliage, wing and ridge walk |
| AE07 | Elemental, Alchemy | Small material, heat, ice, plant, soil, vibration and ink fixtures | Physical owner receipts, full heat matrix, supported crossing and growth |
| AE08 | Rituals | Simulated grip loss, real HomeSpan bearing and Quartermaster receipt | Two peers, swept rigid body and Continuum publication |
| AE09 | Artifice, Enchantment | Mill balance and pendant role, chain and charge replay | Placeable network, actual gift and privacy pipeline |
| AE10 | Arcana, Rituals | Staged repair and timed optical state, replay | Real bearing, gear train, site history and joint stabilization |
| AE11 | Artifice, Elemental | Link clearance, ward and static mooring loads | Passenger authority, mobile engineering, hull and other machines |
| AE12 | Veil and all owners | Bounded logs, restart, sanitizer checks, source cleanup paths | Endurance, focus, co-op, display, performance and packaging |

## Veil and follow-up

No pack was installed, inspected or downloaded. Vendor trial NOT RUN. No Niagara dependency. The developer build includes a local [AetherVeil] mapping in GameUserSettings.ini. Keys ChargeStart, WindingPulse, TipReady, Release, GuidedMote, SocketSettle, Depleted, WindImpulse and Shutdown select an already resident local surface material for the small tip accent. IceGrowth and RitualTrace are reserved. Missing or wrong types retain the original finish. The current fallback uses engine cube and cylinder shapes, a segmented shaft and brass winding, two transient point lights and 18 reused petal shapes. The petal visualization is illustrative. No visual or acoustic verdict.

For a permitted local artist trial, keep assets outside public Git. Confirm entitlement, engine compatibility, runtime module and cooking policy. Review one warm focus accent at the 5 cm tip, a subsecond impulse at the bank and an optional ritual mark on an approved surface. Verify color in linear space, scale in cm, strength, lifetime in seconds, bounds and socket against the actual local asset. Confirm fade, pool reuse, no orphan loops, reduced motion, failed-load fallback and no gameplay changes. Compare one, dozens and storm against the same camera without effects. Capture hands, journal, water, restart and moving Autumn in SDR/HDR at 16:9 and 16:10 including 2560×1600 and 130% UI. All captures outstanding.

Foundry source recognizes Material, Quartermaster and Artisan. No verified hosted destination, live mode, trusted Aether route, lease or peer was established. No live request or polling. The disabled manual handoff in the draft body contains the exact head. First eligible-host action is Core review of the named automation and dedicated isolated target, then UHT and Development builds before any native claim.
