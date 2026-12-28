# Living Air · The wind from the ridge to the workshop

**Governing design · 23 December 2026 · [Weatherglass](../README.md) · LA01–LA10**  
[Project overview](../../PROJECTS.md) · [Shared environment](../../15-ENVIRONMENTAL-SIMULATION.md) · [Cross-project outings](../../SHARED-PLAYTESTS.md)

Walk through a stand of spruce. A gust moves the crowns, but the loose strap on your pack barely lifts. At a gap the strap flicks against your sleeve. Across the water a streak of ripples approaches the dock. The vane swings first. A few seconds later the mill gathers speed.

Climb above the trees. A bird makes three turns over the same patch of sunlit rock without beating its wings. Launch the Sparrow, find the rising air and stay with it. A friend sails around the headland below. Neither of you needs to open a weather panel to decide which way to go.

**One atmosphere serves both players.** At a given place, height, revision and time, every physical consumer can ask for the same motion of the air. Their own movement, response times and surroundings explain why they feel it differently.

## Decisions and boundaries

- **Weatherglass owns Living Air.** Regional weather supplies the evolving background. Living Air resolves it at a site. Keep the [WG01–10 sequence](../README.md#delivery-sequence), the existing world clock and the [reference climate](../Atmosphere.md). Preserve long calm intervals, ordinary light breezes, still rain and occasional clear, windy days.
- **Kestrel 03 remains a flight mission.** It owns air-relative aerodynamics, control, feedback and flight evidence. Its portable sampler is the starting implementation for the shared field. Migrate or adapt it through one owner. No parallel thermal generator on the pawn.
- **Solstice supplies time and illumination.** Ground, canopy, buildings, water and world edits supply versioned physical facts. Zephyr, Radiance and Resonance portray the result. The phrase “living air” in a rendering brief means visible atmosphere, with no authority over forces.
- **Observation is optional.** A walker can read a pennant. A pilot can listen to a variometer. An engineer can build a mast. A forecast describes uncertainty from available observations. None of these paths can set the weather.
- **The local model is bounded.** Use authored response curves and measured comparisons. This project does not require global computational fluid dynamics, a second water simulation or a new mandatory skill tree.

## Which guide governs a change?

| Question | Governing guide |
| --- | --- |
| What do I query, and what does zero mean? | [Sample, units and authority](Sample.md) |
| How do ridges, warm ground, trees and buildings change the flow? | [Local airflow model](Flow.md) |
| How should the pilot use it, and what keeps a landing honest? | [Soaring and handling](Soaring.md) |
| How do sails, turbines, sensors, cloth, smoke and birds share air? | [World responses](Consumers.md) |
| How do we stream, save, tune and roll it back? | [Runtime and World Rules](Runtime.md) |
| How can someone reproduce the experiments and prove an outing? | [Flight Lab and field qualification](Qualification.md) |

## Delivery order

LA numbers identify acceptance cases inside Weatherglass. They neither renumber the parent nor replace K01–07. Each case can report partial evidence independently.

| Increment | Parent work | What the player can establish |
| --- | --- | --- |
| First comparison | WG01–02, LA01–03 | A light breeze crosses one walkable ridge. On the same wing compare still air, the windward face and a reversed wind. |
| Learn to soar | WG02–03, K03, LA04–05 | Hold a ridge line, hunt a moving thermal, circle, exit and regain normal descent. |
| From crown to dock | WG02, WG04, WG06–08, LA06 | Trace one gust through the woods to instruments, a sail and a loaded machine. Show shelter changing after a real edit. |
| Come home | WG05, WG09–10, LA07–10 | Explain the work, survive a hitch, land on a slope, return on foot, reload and repeat with a companion. |

First handoff to Core should include a reversible shared query, a consumer using it in movement, the matched no-lift control and a route another person can follow. Ship useful independent progress while later consumers are still in development.

## Evidence at adoption

At [the reviewed revision](https://github.com/Kgray44/The-Unwritten-Lands/commit/2ba955f44db239e331d690890bb8caf12042821b), [LivingAir.h](../../../Source/UnwrittenLands/Kestrel/LivingAir.h) computes bounded ridge and thermal samples and a physical lookahead estimate. [Its isolated test](../../../Tests/Kestrel/LivingAir.cpp) checks direction, shelter, a finite core and unavailable input. [KestrelPractice.cpp](../../../Source/UnwrittenLands/Kestrel/KestrelPractice.cpp) still passes horizontal wind, zero vertical wind and a fixed 1.2 kg/m³. [Earlier native descents](../../returns/Integration/MaterialHistoryFlightQualification-20261222.md) establish ordinary gliding from surveyed ground.

**Next field test.** Connect environmental vertical air to native flight, reverse the same wind over real terrain and reproduce the route from spawn. A passing glider build, motion in a tree or a laboratory climb alone cannot close that work.

## An anchored updraft

[Project Aether · design](../../Aether/Elemental.md) — Resolve an accepted Aether source through the same time-varying air field as shelter and ridge lift. Include location, envelope, funding interval and decay. Compare wing, sail, branches and probe at matched samples. A culled spiral or stowed staff cannot turn a funded field into an altitude impulse.
