# Avoid shared game header invalidation for private diagnostics

Actual 4f34 broad native compile scheduled 140 actions after one new public
AIsland declaration in Horizon.h for the optional material-physics witness.
That method needs private resident tile state, but its result already uses
FStudioCoveragePoint and existing public StudioCoverageProbe has the same
caller/actor boundary. A new widely included declaration is unnecessary.

The implementation-only alternative reserves private Kind 5 in the existing
StudioCoverageProbe dispatch and requires precisely one already accepted
previous fern location, explicit unattended material-physics, transmission and
seat flags, actual Studio world. The exact existing native registered grass
candidate/slot/source/seat/root/WPO selection body is unchanged; ordinary
Kind0..4 behavior is unchanged. UI uses existing declaration. No new types,
headers, public renderer state or frame readback changes. Horizon.h is byte
identical to the previous public 331f32b1 source before the physics addition.

This is a future source design, not a speed claim for already-started 4f34.
Reverting a header after it has already compiled incurs the same one-time
invalidation; do not schedule a separate full compile just to remove it.
Integrate only with a future unavoidable shared-header change, or use the
implementation-private pattern by default for later diagnostics. Source and
synthetic offline checker tests pass; no native launch or compilation.
