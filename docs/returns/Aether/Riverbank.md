# First Light on an ordinary solo shore

[Playable terminal route and phase matrix](FirstLight.md) · [Draft #203](https://github.com/Kgray44/The-Unwritten-Lands/pull/203)

**Unreal source only. Native controls, builds, rendering, restart and all peer cases are NOT RUN.** The terminal uses the same Session. Its prepared kit is unavailable on this route.

[Power the mill, grow a plant, move freight and exchange an edition](ShoreWorks.md)

## Play the field model now

From the checkout root, use Python 3 and GCC 14 or another C++20 compiler. Choose a fresh private file outside the checkout.

```sh
python3 Tools/Aether.py --shore --play /tmp/shore.ae
```

Type one command per line. This uses Reach and Session with a fixed shore, short lead route, clear sight and two simulated seats. It supplies the lantern, brass station, wire and fitting kit. It refuses the prepared staff, free recharge and direct partner commands from the world command channel.

```text
awakening
inspect
sketch
recover
gather 101
pack
keep 101
release 101
choose 101
assemble
equip
light
aim
cast
invite
accept
revoke
steer
bind
stow
advance 20
save
quit
```

Run the same command and enter `resume`. Expect binding 19 at 200 J and core 41 at 300 J. Try `advance 40`, `unbind`, `lay pair`, three separate `crank` commands and `advance 1`. Save and quit. Resume once more. Use `trace trigger`, `trace hold`, `advance 200` and `trace live` to compare the transition and final clipped interval. Use `unplug line`, `couple`, `crank`, `uncouple` to bring the same core to 317 J. Use `natural` to suspend, then save. A missing or damaged file requires a separate path. No automatic overwrite.

Negative choices include assembling a protected branch, replying without an invitation and trying to install the lead over an existing binding. `disconnect` drops consent. An invitation is bound to the current world, socket, operation, session epoch and host-provided connection. A new connection for the same player cannot take over the orbit. Native host and guest transport are still missing.

## Proposed control card for Core

1. Use an isolated UE 5.9 Development profile with `/Game/UnwrittenLands/Worlds/Maps/L_Windward?game=/Script/UnwrittenLands.WayfinderMode`. Enter ordinary solo play. Build an ordinary Homestead lantern at a clear, gently sloping shore. Turn it off. Stand on dry ground within 4 m. K records an ordinary control.
2. F10 → Settings → World rules · Aether toggles Natural to Awakening. Leave the developer bank packed away. The first activation searches 16 bearings for sampled water 2.4–14.4 m from the lantern with two dry approach points. If refused, try a flatter bank closer to water. No new terrain or guaranteed waterfall, dusk, mill or Willowbend destination.
3. Close the menu. Walk toward the suspended pebble. Look at the brass fitting within 3.5 m. **Backslash** confirms and advances on success, **semicolon** cycles without spending, **apostrophe** cancels. Use distinct digital key names under [AetherControls] in GameUserSettings.ini with Next, Confirm and Cancel. Check the conflict message after leaving the menu. Controller focus and all device combinations still need exercise.
4. Confirm inspect, sketch and recover. Face the scarred cherry for gather 101. Face the brass again for assemble. The fitting kit and hand regulator are supplied. The crystal and both cherry specimens start in the site stock. Choose gather 102 for the smooth branch or shape, mount, wind, grip and assemble for manual fitting.
5. Open F10 → The Explorer’s Journal → Grimoire. Check the ink plate after sketching. Duplicate an edition, adjust the parameters, enter a note or use `/light Dusk` or `/wind East`, pin and recall. Field inventory → Riverbank · staff and crystal shows the same stock. Closing the page should consume the key. Re-equip after opening menus.
6. Confirm equip, light, aim and cast with clear space in front of the tip. Guide the light with the view. Face the original unlit lantern within 4.8 m for steer and bind. Steer snaps to the socket. Stow. K on dry ground saves the Waymark. Quit fully. Revisit that exact Waymark from the Journal twice. Compare GUID, inscription, charge, next decrement and ordinary flame after depletion. Revisit an unextended Waymark as the Natural control.
7. Unbind locally with space in the core. At the brass, couple the stowed core and hold Confirm on crank for at least one second. Cycle to uncouple. Try Gust and stow, then a funded Updraft and stow. Compare exposed and sheltered contact. Let the column end before saving. Toggle Natural to suspend a binding and retain stock. Keep the older bookmark for recovery.

## Authority and boundaries

* AIsland owns FRiverbank. UHomestead resolves the host-built lantern and guards funded use. The game clock drives Step. Input polls only on the local standalone controller and checks field access, tip clearance and focus. Menu opening and unpossession interrupt. EndPlay destroys transient components. No gameplay replication. A missing, conventional or light-budget-blocked socket goes dormant. Restore the original host to recover the reserve. A permanently deleted host still needs a recovery policy.
* Quartermaster PackGraph, installed members, history queries and origin tracing own the site lots. This is a world-scoped graph exposed through Wayfinder. The admitted material practice basket is temporary and separate. A general inventory merge and physical world-tree harvest are outstanding. The #170 world proposal for fallen oak cannot authorize cherry. Its generic loose-source boundary is exercised separately. Compass #135 remains an overlay test.
* Capture wraps BEND1 and AE3 with a socket GUID and CRC. Maximum payload 32,748 bytes. Waymark still limits the aggregate to 65,536 bytes and verifies a new slot. Decode validates before travel. Commit follows Homestead restore and teleport. No offline wall time. A finite action journal reserves space for shutdown and depletion. Long-running worlds need checkpoints and compaction.
* ExplorerSample injects the accepted disturbance at game-thread contact. Driftwood receives horizontal air via WaterQuery. KestrelPractice consumes sampled vertical velocity. Rendered reeds, real sail and wing runs remain open. The brass regulator uses Ingenuity storage and modeled manual work. It is separate from a placed mill network. The ordinary turbine is unchanged.
* This draft supersedes the two earlier optional Waymark and Kestrel patches. Do not apply those patches. Core should inspect both owner diffs before integration. Rollback omits the feature range, preserves old Waymarks and isolates any new test saves.

## Further field checks for Core

* In Field inventory compare both cherry members, protect one and select the other. Verify the exact source and history after disassembly and return. The card uses Quartermaster InspectFieldStack and SetFieldFavorite. The separate material practice basket stays intact. A selected branch must still reach the brass for assembly.
* At the unoccupied original lamp, stand at the brass and cycle to lay pair. Two supplied 5 m leads must clear the route. Hold Confirm on crank at the brass. The regulator uses the same storage cell as the detachable-core charger. Unplug before coupling a core. A moved lamp, blocked path or ordinary flame pauses the electrical load. Leads use straight clearance and resistance for the entire uncut pair. This short loom does not edit the workshop network.
* In Grimoire, switch between the drawing and Regulator probes. The lower trace is input, the upper trace output. Choose 8 or 32 active seconds, freeze and trigger at the switch from shaft charging to lamp work. The probes omit idle time and show measured solver power before the separate staff charger. Use `/recall 1` in the margin for the first copied edition. Recheck keyboard and controller focus at 130% scale.
* On the bank try Whisper, Gust, Tailwind, Still Air, Vortex, Cushion, Tempest and Updraft. Tempest needs a higher peak such as Arcane. Compare local reeds against an unchanged distant crown. Inspect ship and wing samples. The reeds use Verdant CrownGain locally. No global forest wind edit.
* On an active shore, Settings offers five enabled profiles plus the Natural toggle. Custom exposes power, radius-times-duration and weather. The optional Compass #135 bridge registers seven fields including assistance, linked travel and material alteration. These last three lack ordinary solo receivers and stay off that settings page. Remaining generation, creature and resource rules are outside this implementation. Core must register Bridge::Register before sealing, then Bridge::Admit on a fresh host with matching world state. Discard a partially admitted host on failure. Do not include draft headers on main.

## Harvest owner connection

The admitted Artisan header proposes a cut and validates settlement. There is no production Verdant caller for that settlement on this base. For an owner integration, call Session::receive with the authoritative CherryDelivery at settlement, before publishing either owner change. Recheck species, permission, local reach, tool contact, support, habitat and corridor. Reserve detached item 103 only if unique in the world graph. The v1 contract accepts one whole 1,400 mm, 720 g stem. Reject other sizes until an actual cut and offcut receipt exists. The callback must durably retire the source and publish stump, chips, detached stock and candidate journal together, or return false without changing either owner. No call to the terminal grants this delivery.

PASS with a measured fixture and simulated publisher. A 755 g dry stem yielded 700 g detached, 50 g stump and 5 g chips. The detached piece retained 20 g water. A separate executable recovered tree 9721, 28,571 ppm and the protected sibling after removal. Wrong world, stale stock, held load, changed proposal, denied habitat and failed publication left the original unchanged. The two loose native specimens remain authored shore stock.

## Hosted verification

Run `python3 Tools/Aether.py`, `python3 Tools/Aether.py --sanitize` and the [pinned header comparison](FirstLight.md#reproduction-and-observations). Reach.cpp uses a deterministic shoreline sampler. It refuses practice grants, blocked and duplicate actions and changed world inputs. A 300 J binding at 5 W retained 200 J at 20,999 ms and 195 J one millisecond later after restore. It reached zero at 60 s. A disconnected fixture retained 200 J through a 500 s idle interval and a separate active Gust save. A 32,749-byte record was rejected. One crank took the core from 300 to 317 J. A fresh executable found it in regulator 48 and returned it to the staff before disassembly with four recorded history events. Driftwood sail response measured 38.4658 N exposed and 3.14007 N sheltered. Half exposure yielded 1.99998 m/s vertical air before expiry.

The editor case Unwritten.Aether.WaymarkRoundTrip covers an absent extension, engine archive round-trip, fractional settlement and corruption. It still requires UHT and execution. Follow with real cold processes and two returns, a missing lamp, full light budget, failed landing, interrupted save, menu and glider interference, matched Natural routes and visible dusk review. No asset pack, live intake or performance evidence.


The 301 cm portable route used 102 J shaft work, 62.7097 J lamp work and 39.2903 J heat. The clipped solve balanced within 1e-8 J. The exposed and sheltered reed lean was 19.075° and 7.4°. These are model outputs. Native visuals are unverified. The pinned Compass host accepted a seven-field batch, rejected a 61 W proposal and rolled back on persistence failure. A later Aether edit succeeded after a different world tick.

Additional standalone checks use the existing owner programs from this base.

```bash
set -e
S=Source/UnwrittenLands
scratch=$(mktemp -d)
for test in Tests/{Artisan/MarkedTree,Integration/MaterialHistoryCatalog,Quartermaster/{FieldStack,InstalledMembers},Verdant/ForestWeather}.cpp
do
  g++ -std=c++20 -Wall -Wextra -Werror -I"$S" -I"$S/Engineering" "$test" -o "$scratch/check"
  "$scratch/check"
done
```
