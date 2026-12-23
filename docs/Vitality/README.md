# Project Vitality · Exertion, comfort and optional survival

**Design · 22 December 2026 · VI01–VI05** · [Living world](../Living-World/README.md) · [Tracker](../PROJECTS.md) · [Shared contracts](../43-EXPANSION-INTEGRATION.md)

Sprint up a mountain trail in the rain. The character leans forward, shortens their stride and breathes harder. At the summit they pause, hands briefly on knees, breath visible in the cold. A jacket and the sheltered descent change how they recover. The player can still stop for a photograph at any moment.

## The ordinary experience

| Condition | Starting behavior | Optional depth |
| --- | --- | --- |
| Stamina and exhaustion | Generous reserve, activity-dependent breathing and posture, quick recovery | Longer climbs and heavy carries require deliberate pacing |
| Temperature | Mild comfort response, shelter and clothing help | Configurable exposure consequences and recovery |
| Wetness | Visible and physical moisture, gradual drying | Retained mass, cooling and handling detail |
| Hunger and thirst | Positive benefits from food and drink, no upkeep | Explicit expedition needs only |
| Injury and falls | Forgiving consequence and rapid return | Tunable fall and impact severity |
| Breath and drowning | Early warning and assisted recovery | More demanding breath, optional danger |
| Death | Off | Explicit world choice with clear return rules |
| Permanent item loss | Off independently of death | Separate opt-in with preview |
| Disease | Off | Reserved for a separately supported rule |

Wanderer is the peaceful default. Adventurer and Expedition can suggest combinations. Custom settings let a player enjoy demanding climbing with effortless cooking and assisted swimming. A preset previews exactly what it changes. Never silently enable lasting harm, disease or item loss. Preserve a failure-free evening of photography, engineering or sitting by a fire.

## What effort means

Use elapsed activity, carried mass and distribution, speed, grade, footing, hand occupation and support. A person bracing a suspended beam has different effort from a person guiding it on rollers. A wet bank changes traction and balance. Derive exertion from actual useful movement or sustained work, including fighting current even when stationary. Use a bounded reserve, a recovery delay and separate onset and recovery thresholds so a character cannot flicker between exhaustion and sprinting.

Give feedback in layers. Start with cadence and breath, then posture, then an optional concise explanation and a suggested action such as “Rest in shelter” or “Shift the load”. Keep gauges optional. Allow reduced breathing audio, steadier first-person motion, high-contrast indicators and caption alternatives. Rest poses yield immediately to control. Never animate a character into a fall, drop their camera to convey fatigue or lock input during recovery.

## Rain through the front door

1. Read local rain, spray, shelter, gusts, water contact, ambient temperature and radiant warmth from shared services. Missing data means no new exposure penalty. A forest floor can be calmer than the canopy above.
2. Track bounded retained moisture on actual clothing layers and exposed equipment. Rain strikes outer layers first. Wading soaks the lower portion. Swimming has a different contact area. Clothing changes move moisture with each item. Inventory counts water weight once.
3. [Embodiment](../20-EMBODIMENT.md) and wardrobe express darkened fabric, altered drape and adhesion, damp hair, beads on exposed metal, dripping straps and a diminishing trail of footprints across a dry floor. Footprints are short-lived presentation unless a surface explicitly records traffic.
4. Dry through drainage, sunlight, airflow and [Ember](../Ember/README.md) heat. Damp fabric can cool the wearer even in a breeze. The hearth side dries sooner. Prevent instant changes at a doorway and retain dampness when an item is stowed.

Use a game comfort model with explicit calibration. Keep local camera and audio preferences separate from physical state. Persist exposure, worn layers, recovery and relevant timestamps. Do not simulate unattended personal neglect in a paused or protected world. Reconcile on join without stacking meal effects.

## Rest and rescue

Warm soup helps cold comfort, a substantial breakfast supports sustained work, water helps recovery and a hot drink invites a fireside rest. Show duration and which benefit replaces another. Shared meals are a social option through [Hearth](../Hearth/README.md). Eating ten breakfasts cannot create unlimited stamina.

[Undertow](../Undertow/README.md) reports airway and reachable air. Vitality requests help before ordinary breath depletion. [Lifeline](../Lifeline/README.md) resolves a blocked ascent, fall or incapacitation. A death-enabled world previews respawn, recoverable belongings and the independent permanent-loss setting before entry. Technical failures never trigger gameplay penalties.

## Delivery and evidence

| Phase | Deliverable | Demonstration required |
| --- | --- | --- |
| VI01 | Everyday comfort | Spend a day walking, photographing and engineering without food, drink or forced interruptions. |
| VI02 | Effort and footing | Compare a hill sprint, two-person lift and assisted hoist. Check recovery and instant input in both views. |
| VI03 | Wet walk | Run from lake through rain into a cottage, swap coats, reload and compare retained mass, tracks and drying. |
| VI04 | Meals and exposure | Repeat a cold ascent with soup, a jacket and neither. Verify useful but bounded effects. |
| VI05 | Consequence matrix | Exercise assisted breath, fall, death and item settings separately. Confirm protected returns, captions and no duplicate penalties. |
