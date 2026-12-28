# Project Continuum · Persistence and world history

**Design · 22 December 2026 · CT01–CT07** · [Living world](../Living-World/README.md) · [Tracker](../PROJECTS.md) · [Shared contracts](../43-EXPANSION-INTEGRATION.md)

Leave a waterwheel driving a sawmill with a pile of logs. Paddle away for two game hours. On return, the rack is full, the drive has disengaged and the remaining logs are still there. The upstream store reflects the water actually transferred. Close the game, restart it and find the same mill, gear ratios, wiring, canoe, cargo and work in progress.

**The player can trust a place after leaving it.** Start with that camp. The history of the world should grow from events that really occurred there.

## The Chronicle

Open the Field Journal at a year, season or place. A spare ink timeline might read “Spring, Year 1 · Arrival on the western shore”, “First camp beside Willow Creek”, “Summer · Cottage finished”, “Autumn · First useful turn of the mill”, “Winter · First lake freeze”, “Spring, Year 2 · North bridge lost in a storm”, “Summer · Robin's maiden voyage”, “Autumn, Year 3 · Observatory restored”. Only record a loss when damage is enabled and confirmed. Use local names and leave undiscovered geography blank.

Selecting an entry can show its known location, consenting participants, notes and photographs taken nearby in time. Suggest associations and let the player confirm, hide, correct a caption or pin an event. Keep personal journals and original photographs private. A shared history contains permitted references with a graceful blank when access expires. Avoid a log entry for every hammer blow. Group a building session under the completed structure, retain repairs as separate milestones and let players opt out of automatic storytelling.

Inspect the ironwood hammer made in the first summer. Its maker, original workshop, 37 distinct structures and two repairs tell a story without a statistical bonus. Count a structure once per tool even after retries. Keep the same instance through repair. A replacement gets a new identity. Consult existing material and inventory records for provenance. Keep ordinary stacks compact, retaining individual histories for meaningful items. The [Explorer’s Journey](../37-EXPLORERS-JOURNEY.md) owns journal discovery and reveal.

## A save that can grow

[Architect’s one-beam return](../Architect/Integration.md) binds placement, material custody and repair history to one receipt. Recover the whole old or new state when interrupted. Give [Atelier](../Atelier/Exchange.md) a distinct world identity and preserve existing Homestead anchors through migration.

Preserve readable legacy waymarks. Early checkpoint and construction size limits are migration test cases. Increasing a byte limit alone cannot make an interrupted multi-region transfer safe. Follow [world generation](../03-WORLD.md) and the [save schema](../07-ARCHITECTURE.md).

| Record | Durable information | Validation |
| --- | --- | --- |
| World manifest | World GUID, hidden seed, generator and authored revisions, profile digest, clock, rules, schema catalogue, committed generation | Refuse silent regeneration and explain missing content |
| Region | Stable key, edited terrain, depleted resources, water stores, ecology cohorts, last simulated time and random stream positions | Overlay edits on the correct baseline and reconcile shared edges |
| Entity | Persistent ID, kind, owner, location or parent, condition, state revision | One location per item, no containment cycles |
| Relationships | Supports, mounts, terminals, wire and rope endpoints, mechanical assemblies, moorings, vessel seats and inventories | Validate both ends before activating a network |
| Transactions | Unique command, affected revisions, transfer, resulting event and sequence | Retried work has one result |
| Player | Last valid context, outfit and permitted shared state | Resolve vessel or safe shore before granting control |

Create dirty-region snapshots incrementally. Stage immutable payloads, verify sizes, checksums and references, then publish a single new manifest with a previous known-good generation. Flush at meaningful changes, periodic safe points and exit. Show saving, completed and failed states accurately. Disk full or interruption keeps the last committed world usable. Recover staged work only after validation. Never overwrite a damaged original with an empty world. Loading allocates IDs first, resolves links second, then admits collision, flow and characters. Quarantine unavailable assets with their records intact.

Migrate a copy through explicit schema steps and compare counts and relationships. Unknown required versions open an explanation and recovery choices. Legacy dry-land saves retain their original recipe. Saving afloat requires admitted water, a persistent vessel and a validated fallback. Preserve edited land, machinery and accounting across regional boundaries in one commit.

## How time passes out of sight

| Level | Work | Transition |
| --- | --- | --- |
| Full | Gear contacts and current handling | Capture shaft state, load and active constraints |
| Reduced | Nearby unattended wheel | Integrate bounded substeps, preserving thresholds |
| Analytical | Distant mill | Advance to the earliest input exhaustion, rack limit, outage or forcing change |
| Event based | Orchard | Schedule growth milestones against accumulated conditions |
| Dormant | Sealed chest | Wake on an external change or permitted interaction |

Use the union of player relevance and physical dependencies. A camera turn cannot stop production. Split advancement at weather changes, connectivity edits, sleep and inventory limits. Debit only admitted flow and useful work. A stalled mill may still pass water through a bypass. Validate coarse results against continuous runs before enabling them. Carry unresolved time forward if a required model is missing. Restore phase and velocities consistently and prevent a second worker from processing the same interval.

## Leaving, returning and revisiting

- **Paused World is the default.** Freeze after the last departure and successful checkpoint. Later login starts there.
- **Living World is opt-in.** Preview bounded elapsed time, selected crop and manufacturing work and protective limits. Allow beneficial progress with available inputs. Prevent unattended destruction, starvation, lost boats and neglect damage. Clock rollback grants no work. Record the processed interval atomically so reconnects cannot repeat it.
- **Persistent World** uses an explicitly hosted authority and its configured rules. Never apply offline catch-up over server time already processed. Show presence and consequence rules before joining.

Create a named snapshot before a river diversion, settlement, voyage, finished castle or machinery trial. Show thumbnail, date, parent, compatibility and storage use. Offer a read-only visit, an independent fork with its own world identity, or an authorized restore with confirmation and automatic safety snapshot. Close or reconcile active sessions first. Preserve private media boundaries, prevent cross-branch item transfers and retain referenced data during cleanup. Explain deletion and storage pressure before pruning unpinned history.

## Delivery and evidence

| Phase | Deliverable | Demonstration required |
| --- | --- | --- |
| CT01 | Manifest and legacy return | Open an old waymark twice and verify the source remains unchanged. |
| CT02 | Regional changes | Edit across two tiles, interrupt publication, recover either complete generation. |
| CT03 | Working camp | Cold-start the same inventoried camp, canoe, grapple, mounts and energized graph. Compare every endpoint. |
| CT04 | Recovery and migration | Force disk exhaustion, corrupt a payload and remove an asset. Demonstrate rollback and preserved data. |
| CT05 | Distant work | Compare the two-hour mill trip with continuous operation, an empty store and a full rack. |
| CT06 | Shared history | Reconnect two players during a transfer and replay it. Check one event and private photo denial. |
| CT07 | Long life and snapshots | Branch before a flood, restore and compare independent histories through [Evermore](../Evermore/README.md). |

## A mill out of sight

Advance remote wind work over the accepted intervals and operating limits. Preserve gust phase, cumulative heating, storage and protective trips. Compare a continuous visit with departure, sleep and cold return. Never settle the same interval twice.

[Living Air · runtime and rules](../Weatherglass/Living-Air/Runtime.md)

## A lantern left burning

[Project Aether · design](../Aether/Integration.md) — Resume each permitted interval once, up to exhaustion or a topology change. Rejoin with the current binding and residual charge. Never replay a discharge, refill an unloaded seam or run the same elapsed interval on both the host and a returning region. Older ordinary saves begin with magic disabled.
