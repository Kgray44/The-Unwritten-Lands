# 113 · First Voyage — Around the wooded island

[Project brief](106-DRIFTWOOD-II.md) · [Handling](107-UNDER-SAIL-HELM.md) · [Field tests](112-UNDER-SAIL-QUALIFICATION.md)

## The invitation

> The wind has found the far side of the island. Follow the ripples. There's a landing beyond the trees.

This is an optional note on the dock chart. The player can fold it away, paddle instead or take the boat somewhere else. There is no quest timer. The return trip matters as much as the reveal.

## A small test course that grows into a destination

Stage the first crossing on verified sheltered water in an existing world. Place ordinary world geometry and use the supported launch interaction. If the showcase lake is unavailable, identify the location as a handling trial. Keep the island, waterfall and lake acceptance items open. A private test tank can diagnose dynamics but cannot count as the trip.

| Place | Purpose | First layout hypothesis |
|---|---|---|
| Home berth | Start under control, return from either tack | Clear departure for several boat lengths with a reachable dry exit and an oar route |
| Open reach | Give a new sailor room to succeed | Aim for a beam or slightly broad reach to a visible gap, roughly 150–250 m before the first decision |
| Wooded island | Choose shelter or pressure | Short lee passage, longer exposed route, clearly readable shallow edge and turn room on both |
| Far landing | Discover a place worth stopping | The falls become audible around the point. Put the berth outside the turbulent outflow and give it a dry walking route |
| Return | Learn an upwind decision | Offset the home approach to reward one useful tack. Include escape room for a stalled turn and a calm-water rowing option |

Size the route from measured boat speed and turning distance. At 2 m/s a 200 m reach takes 100 s. Adjust geography if players spend long stretches making no choices. Do not speed up the vessel to hide an oversized test course. For gust trials, a patch moving 5 m/s across 30 m of stationary water gives about six seconds of warning. Use relative closing speed for a moving boat.

## What must be possible

1. Walk from shore to a ready sloop. Board, look around and cast off without a tutorial modal. Start with solo support and a conservative teaching breeze inside the measured envelope.
2. Sail across the wind. Let the player watch the jib fill, hear the bow wave and deliberately ease and recover power. Look astern without losing steering. Switch views.
3. Make the first controlled tack in open water. Deliberately fail another one. Let the normal recovery action get the boat moving. Test a gybe with crew clearance before adding a confined turn.
4. Take each side of the island from the same starting state. Show the actual difference in wind at the sails. Let a passenger take a photograph while a helper handles the jib.
5. Approach the far landing. Reduce power, raise the board, coast under bare poles, use the oars and secure the painter. Walk to the overlook. The boat stays where the player left it subject to the physical mooring.
6. Return to the boat and sail home. Save, reload and inspect the same rig and stored items when persistence is admitted. Repeat with a second player when co-op is admitted.

Steps 4–6 include later acceptance targets. Deliver the first reliable solo departure, tack and landing as soon as they are playable. Do not label a basic crossing as the completed scenic or co-op voyage.

## Start here when implementation resumes

**Core handoff.** Confirm the live base, existing Driftwood work and integration owner. Read [42](42-DRIFTWOOD.md), [106](106-DRIFTWOOD-II.md) and [111](111-UNDER-SAIL-INTEGRATION.md). Preserve the playable canoe and ordinary exploration. Authorize only the needed source, test and asset leaves. Identify protected water, a prepared berth and an accessible recovery point. Reuse existing world, weather, input and physics owners. Admit one observable improvement at a time under [34](34-TANGIBLE-PLAYABLE-PROGRESS.md) and [44](44-PRODUCTIVE-EXECUTION.md).

**First Driftwood assignment.** Reproduce US01 and check the real canoe controls in the target build. Record the map, exact route from spawn, input bindings, wind, launch and recovery. Check that lowering the lug restores normal paddling. Explain the current heel guard and the raised-rig coupling before changing either. Preserve the canoe baseline. Build the separate sloop definition and one recoverable flotation and crew-shift trial. Verify US02–04, then connect main, jib, board and helm through the shared forces. Deliver the first solo crossing with Explore, manual ease and both camera views. Continue with the next independently useful result if authorized.

**Return to the player.** Supply the exact build, location and steps to board. Include one continuous departure-to-landing recording, the fastest way to recover from irons, a matched manual-trim comparison, observed limitations and a way back to the canoe. Say which parts can be tried today and which remain in fixtures. No promised release number or named destination until verified.
