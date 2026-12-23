# 107 · At the helm

[Under Sail](106-DRIFTWOOD-II.md) · Player interaction, assistance and co-op · [First Voyage](113-UNDER-SAIL-FIRST-VOYAGE.md)

## The first thirty seconds

Start the timer when an unfamiliar player can move at the prepared dock. In the teaching breeze, aim for purposeful progress away from the berth within 30 seconds. Do not run a visible countdown. Record time to first input, clearance and sustained sailing separately.

- Approach the cockpit. One short contextual prompt offers **Board**. The boat settles and the character reaches for the tiller.
- Offer **Cast off & sail** and **Stay moored**. The first command checks the departure lane, handles the painter and uses the appropriate push, oar stroke or sail sequence. Keep the bow clear of piles and other boats. Show what prevented departure if the lane is blocked.
- Steer toward the island. The first useful lesson is hearing the flapping stop when the sail fills. Give verbal guidance only when requested or when progress stalls.
- Let go to look around. Center the helm smoothly by default. Optional course hold operates the rudder and relinquishes on steering input. A calm boat still drifts.

A prepared launch compresses repetitive actions into a short overlapping animation. Respect contact, available force and available crew. Skip repeat prompts. Leave steering available during the sequence and cancel before any irreversible transfer.

## Proposed bindings

Resolve through the game's action map in the seated context. Check conflicts against existing tools, canoe controls, photography, chat and accessibility settings. These are proposals, not shipping key labels.

| Intent | Keyboard and mouse | Gamepad | Result |
|---|---|---|---|
| Steer | A / D | Left stick X | Requested bow direction, with optional direct tiller reversal |
| Power or trim | W / S | Right / left trigger | In Explore request more / less drive. In manual control haul / ease selected sheet |
| Spill power | Space | Face button south | Ease to a safe limit immediately. Release leaves the line eased until a deliberate trim or resume |
| Use | E | Face button west | Board, cast off, take helm, attach line or step ashore according to focus |
| Look | Mouse | Right stick | Independent gaze. Looking astern does not reverse steering |
| Select operation | Hold or toggle Q | Left bumper | Short illustrated selection for sails, board, balance, oars, anchor and crew |
| Shift weight | Shift + A / D or separate bindings | Right bumper + left stick X | Move across the boat. With a modifier, preserve current helm demand without duplicating the input |

Offer single-action alternatives to every chord and hold. Permit analog axes and remapping without a numeric keypad. Do not change an existing binding silently. When leaving a context, clear held edges and require release before reusing an input on foot. A closed wheel never leaves a sheet hauling.

## Assistance is per task

| Task | Explore | Sailor | Skipper |
|---|---|---|---|
| Helm | Direction plus gentle centering | Direct steering, optional centering | Direct rudder or reversed tiller |
| Mainsail | Trim to requested drive and heel limit | Player | Player |
| Jib | Automatic transfer and trim | Automatic unless claimed | Independent port and starboard sheets |
| Balance | Assisted seat shift and early easing | Manual hike, optional prompt | Manual placement and straps |
| Board and reef | Anticipate depth and load | Manual board, suggested reef | Manual controls |
| Maneuvers | Optional assisted turn and tacking route | Optional crew choreography | Player timing and line handling |
| Rig controls | Stock setup | Optional vang and outhaul | Halyards, traveler, vang, outhaul, cunningham and later sail changes |

Start new players in Explore. Remember per-player overrides. Switching modes preserves sheet lengths, rudder angle and body positions. Ramp in the next command from the current state. A human taking a line cancels its helper. A manual emergency ease overrides every helper, including course hold if it would repower the boat.

Assistants use observable local wind, trim, rudder flow, heel rate, clearance and load. Give them finite movement rates and crew reach. Filter gust noise, use separate enter/exit thresholds and minimum dwell to avoid frantic re-trimming. Prioritize clearance and recovery, then heel control, then useful progress. Do not generate thrust, clamp the upright angle or secretly rotate the hull. In calm water offer oars.

## Teach through consequences

| Situation | What the player notices | Available response |
|---|---|---|
| Pointing too high | Jib luff trembles, windward yarn lifts, drive fades | Bear away, or trim if under-sheeted. Optional ink arc shows a reachable heading |
| Over-trimmed jib | Leeward yarn becomes unsettled, helm may load | Ease the working sheet or adjust course |
| In irons | Both sails flap and rudder loses authority | Offer **Get moving**. Use a backed jib and appropriate rudder as flow develops, or a real oar stroke |
| Overpowered | Rail drops, arm strains, sheet hum rises | Shift weight, ease, feather where appropriate, reef if persistent |
| Shoaling | Bottom comes into view, sounding decreases | Lift board and rudder as needed, slow early or approach under oars |
| No breeze | Cloth hangs and ripples fade | Row, drift or wait. Explain once if the player keeps requesting power |

Use [US Sailing's telltale guidance](https://www.ussailing.org/news/jib-and-mainsail-trim-how-telltales-work/) for attached upwind flow. An exhausted sensor, a blanketed jib or a deep run should not issue the same universal coaching hint.

## Three maneuvers to get right

**Tack.** Preserve momentum, turn through head to wind, let pressure fall, release the old working jib sheet, move people clear, then trim the new working side as the bow bears away. Let the main cross under its actual load. The helmsperson can abort. A slow tack can fail. If a deliberate backed jib helps finish the turn, its effect comes from the aerodynamic model.

**Gybe.** Bring the main in under control before crossing stern to wind, clear heads, manage the crossing and ease onto the new reach. Slack, friction and boom inertia determine timing. Protect the teaching route from injury and uncontrolled crossings. Avoid forced camera cuts. Manual players can feel poor timing through the sudden load and course disturbance.

**Arrive.** Show the likely coasting distance as an optional faint wake mark. Let the player choose a landing, shed power, check depth, lower sails, use oars and make fast. A shortcut can handle those operations only from a plausible approach. No instant brake or teleport to the berth. A missed approach remains recoverable.

## Crew without chores

The helmsman can offer the jib, mainsheet, navigation or helm to a nearby rider. Show the exact responsibility before acceptance. A passenger can decline, take photographs, sit quietly or call the next gust. Provide optional cooperative cues such as **Ready to tack?**, **Ready** and **Hold**. Never require voice chat or a passenger's button press to complete a solo-capable maneuver.

A crew member stepping across the boat changes its balance. Do not move another player's avatar without their permission. Assisted balance can move an opted-in rider or depower. Support seated-only play. Preserve local camera comfort, dominant hand, visual contrast, haptic strength and audio alternatives independently.

The first thing on screen should be the boat. Keep a small optional bearing, wind pennant and trim mark in the game's ink language. Use shapes and motion alongside color. Keep advanced values inside a field instrument or a developer overlay. [Sailaway's guide](https://sailaway.world/pdf/UserGuide.pdf) and [MarineVerse](https://www.marineverse.com/vr-sailing-simulator) provide useful precedents for scalable assistance.
