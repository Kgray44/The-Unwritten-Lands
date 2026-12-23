# The Unwritten Lands · Living world design guide

**22 December 2026 · Owner decisions and design targets** · [Project overview](../PROJECTS.md) · [Roadmap](../09-ROADMAP.md) · [The First Week](First-Week.md)

Can two people leave a working home, travel through changing country and come back to the same place years later? Start with a camp, a canoe and a mill. Preserve the original objects, the work done while they were away and the photographs they chose to keep. Let a walk in the rain be enough for an evening.

## Find a project

The 18 linked guides define 102 proposed delivery phases. The phase counts describe scope. Existing playable routes retain their own evidence in the tracker. A design row starts at zero until a test exercises that particular extension.

| Project | Responsibility | Phases | First question to test |
| --- | --- | ---: | --- |
| [Continuum](../Continuum/README.md) | Persistence and world history | 7 | Restart with a loaded canoe, wired mill and the same camp. Compare identities and quantities. |
| [Atlas](../Atlas/README.md) | Continuous geography and streaming | 6 | Cross a watershed seam by foot, glider and boat. Check collision before arrival. |
| [Fellowship](../Fellowship/README.md) | Cooperative worlds | 6 | Reconnect mid-build and recover a shared camp without duplicating supplies. |
| [Solstice](../Solstice/README.md) | Astronomy, calendars and seasons | 6 | Sleep across dawn and compare sun, snow and mill work with continuous play. |
| [Succession](../Succession/README.md) | Ecosystems and natural trails | 6 | Revisit a cut clearing and compare it with a protected control plot. |
| [Undertow](../Undertow/README.md) | Swimming, diving and water rescue | 5 | Fall overboard, swim to the ladder and board a moving boat in both views. |
| [Hollow](../Hollow/README.md) | Caves and underground exploration | 6 | Descend on a line, follow water through a mountain and exit behind the falls. |
| [Silverfin](../Silverfin/README.md) | Aquatic life and fishing | 6 | Observe one pool, land and release a fish, then check the population. |
| [Vitality](../Vitality/README.md) | Exertion, comfort and optional survival | 5 | Climb in rain and recover by a fire without mandatory food or meters. |
| [Lifeline](../Lifeline/README.md) | Recovery and rescue | 5 | Recover a grounded, loaded boat twice and verify one boat and one manifest. |
| [Hearth](../Hearth/README.md) | Life at home | 5 | Return to a decorated cottage, cook together and share one album page privately. |
| [Harvest](../Harvest/README.md) | Gardens and agriculture | 5 | Irrigate two plots from one finite tank and compare uptake across a reload. |
| [Ember](../Ember/README.md) | Heat, combustion and thermal engineering | 6 | Warm two cabins with equal fuel and compare insulation, cooling and safe fire limits. |
| [Resonance](../Resonance/README.md) | Acoustics and mechanical sound | 6 | Hear the same waterfall around a cliff and through a closing door. |
| [Prologue](../Prologue/README.md) | First Arrival | 5 | Enter a new world, take a first photograph and return without repeated lessons. |
| [Open Doors](../Open-Doors/README.md) | Accessibility | 6 | Complete an outing with remapped controls, reduced motion and directional captions. |
| [Babel](../Babel/README.md) | Localization and measurements | 5 | Read one fitting in two locales and change units without altering its geometry. |
| [Evermore](../Evermore/README.md) | World endurance and qualification | 6 | Compare accelerated and continuous histories and reproduce the first divergence. |

## Decisions to carry into world creation

| Choice | Starting behavior | Other supported direction |
| --- | --- | --- |
| Time away | Pause after the final player leaves | Protected selective advancement or an explicitly running host |
| World scale | Coherent finite geography first, prove 4 × 4 km | Larger finite profiles, then expandable Frontier with stable visited borders |
| History | Record meaningful events, object origins and repairs with private media boundaries | Named snapshots, visits, restore and independent forks |
| Calendar | 90 real minutes per full day, seven-day short season | Fourteen-day slower season, custom pacing, time and season locks |
| Nature | Forests age, disturbances recover, routes wear and water changes | Adjustable growth timescale, managed areas and permanent blossom display |
| Consequences | Forgiving falls, helped resurfacing, no mandatory needs, death, disease or permanent loss | Explicit independent challenges and optional permanent consequences |
| Household safety | Contained decorative flames, protected absence, recoverable crop neglect, no unsolicited structural loss | Controlled fire and deliberate storm, fire or structural damage rules |
| Shared life | Solo complete, two-person private worlds first, optional cooperative activities | Friends, invitations, separate roles, gifts across visits and later dedicated hosting |
| Exploration | Substantial underwater travel and cave networks spanning suitable ranges | Observation, optional harvesting, advanced tackle and manual surveying |
| Daily life | Functional furniture, cooking, quiet activities and shared reading | Greater depth per activity, instrumentation and automation |
| Controls | Accessible before arrival, personal language and mixed units, optional prompts | Per-device aids and independent category overrides |

The seven-day short preset and Decorative starting fire select the gentler end of the agreed ranges. Treat numeric ranges, proposed phase labels and capacities as tuning targets until measured. Experimental physics changes remain explicit world settings. Provide a single reset to realistic physics with a preview. Preserve baseline comparisons with the original constants and record changed constants in test evidence.

## How the projects meet

- **World truth.** Core owns the descriptor, accepted terrain and water changes, clock, persistent storage, host authority and release. Atlas specifies regional continuity, Continuum persistence and Fellowship shared commands. [Guide 43](../43-EXPANSION-INTEGRATION.md) controls their common interfaces. The same stable item travels from shore to pack, to boat, to workshop and back. No second inventory or parallel save system.
- **Time and matter.** Solstice supplies astronomical conditions to the shared timeline. [Weatherglass](https://github.com/Kgray44/The-Unwritten-Lands/pull/110) supplies weather and proposed instruments. Confluence admits water transfers. [Keystone](https://github.com/Kgray44/The-Unwritten-Lands/pull/113) supplies shared material and measurement definitions. [Earthworks](https://github.com/Kgray44/The-Unwritten-Lands/pull/109) supplies terrain changes. Test the same rain event through shelter, collection, soil and stream without double credit.
- **Places.** [Hanami](https://github.com/Kgray44/The-Unwritten-Lands/pull/108) is a seasonal visit. [Causeway](https://github.com/Kgray44/The-Unwritten-Lands/pull/111) links homes and crossings. [Meridian](https://github.com/Kgray44/The-Unwritten-Lands/pull/114) can survey the sky and route. Hollow is the underground project, distinct from the Lantern Hollow forest and Rosewater Hollow. A silhouette can guide travel without filling an unseen map.
- **People.** [Touchstone and Traverse](https://github.com/Kgray44/The-Unwritten-Lands/pull/107) cover interaction and movement with Embodiment. [Headway](https://github.com/Kgray44/The-Unwritten-Lands/pull/112) connects meaningful capabilities to the Field Journal. The right to view one photograph never grants a gallery. Musical performance belongs to its separate design. Resonance receives sound at the same boundary as any other emitter.
- **Interfaces.** Wayfinder owns native presentation. Keep one searchable settings registry. Separate interface detail from activity depth, personal access and shared consequences. Show the current value, scope, explanation, interactions, effective time, preview and reset. Personal overrides cannot change another player's weather, material or balance. A shared world rule must survive reload and be explained before a guest joins.
- **Evidence.** Evermore compares conditions and failures. Use the [delivery contract](../34-TANGIBLE-PLAYABLE-PROGRESS.md) and [productive execution rules](../44-PRODUCTIVE-EXECUTION.md). An external pull request describes a related proposal until integrated. A guide or fixture does not dispatch a team, change access or certify a playable build.

## A useful development order

First prove one cold return through Continuum, one safe streaming boundary through Atlas and one shared transfer through Fellowship. Introduce the calendar and an uninterrupted reference run early. Build accessibility and localization into the first controls. Exercise the same camp from Prologue through Hearth. Expand from banks to swimming and fishing, then connect a cave under the ridge. Add seasonal ecology, gardens, heat and detailed acoustics wherever the relevant sample is valid. Keep each playable advance independently testable.

[The First Week](First-Week.md) ties the projects together. A team can take one day as a reproducible exercise. Record unsupported paths as NOT RUN. No need to delay a working improvement until every day is possible.
