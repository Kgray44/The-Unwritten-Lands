# Leaving the fallen spruce

Isolated animation and contact checks PASS. Unreal crossing and approach
trials PASS in private profiles. No resident added.
Use only the proposed 101 parent 876185976927 and the V6 3303
SpruceLog 451 event 9537249463941399647. No change to the StormLog,
the separate Hearth 105 hollow, the 454 shelters or a saved population.

The original 43-joint squirrel now has a continuous transition from
WindfallBrace to SpruceSpring, SpruceDrop, DryCatch, ForestReady and
the existing Bound. It looks toward the upper bank, releases the
forepaws first and pushes from both hind pads. The animal turns about
47 degrees in flight. The forepaws land first. Both hind paws collect
underneath, then the forepaws step separately before the next bound.
The four normalized clips play over 224, 400, 128 and 310 ms. The
external trajectory carries the animal. There is no root motion.

[Hunt et al. on flexible launch supports](https://pubmed.ncbi.nlm.nih.gov/34353955/)
motivate rejecting unproven supports. The model here assumes rigid wood.
[Landing experiments](https://pubmed.ncbi.nlm.nih.gov/40013580/) motivate
a distinct forelimb braking interval. The timings and forces are
unvalidated for this animal. [Ubisoft's navigation talk](https://www.gdcvault.com/play/1022985)
suggests checking transitions in context. Compare against the decoded
previous and next body rather than matching only the root.
[Unreal animation sync markers](https://dev.epicgames.com/documentation/unreal-engine/animation-sync-groups-in-unreal-engine)
can identify release and touchdown in a future graph. Here those
events remain fixed phase boundaries independent of view and LOD.

## Verify privately

Use the two-direction PineWindfall.py from 95fd7d3c or later. Use one idle CPU as
in PineLanding.md, with the original signed Arbor source d0e03186,
V6 d691ed3f Bodies.h and Live133B folder. Enable assertions.

```
python -B Tests/Wildlife/PineSpringCheck.py ARBOR BODIES_H LIVE133B FRINGE146C_LOG
python -B Tests/Wildlife/PineOffGrid.py LIVE133B FRINGE146C_LOG DEN149C_LOG
```

The in-memory study is 375,128 bytes, SHA256
47d367c2c2f8df93eddd30852691ebfb2152b98b99355b4a3bd1634807ab07a2.
All joins match across all 2,150 vertices within 0.001 mm. Root
velocity matches across the three new joins within 0.01 cm/s.
The sampled ballistic path uses world gravity in the signed log
frame. The incoming and outgoing running speeds are separate issues.

| Measurement | Result |
| --- | ---: |
| Keys and midpoints | 772 poses, 1,790 planted paw samples |
| Maximum anchor error | 0.189 mm |
| Independent fractional poses | 384 poses, 890 anchors, 0.149 mm maximum |
| Minimum sampled ground height over the landing plane | 0.229 mm |
| Wood tests | 82 poses on each of four bole tiers |
| Minimum measured simple clearance at wood tests | 5.394 mm |
| Reversible ground approach | 10 covering discs, 330.5 mm minimum margin |

The outbound launch study ends on the other dry stride at log-local
(396.5, −82) cm and island (−184.446096, 120.779109) m. The near dry stride is (248.5, −82) cm on the same side of the wood.
The previous 192 ms recovery compressed the 50 mm torso sphere into
the ground by 3.78 mm. The new recovery keeps the six-key compression
and shortens its duration from 12 to 8 ms. In 24 extra centre sweeps
the minimum modelled ground margin is 2.15 mm and the wood margin
is 8.48 mm. The forefoot acceleration is higher. Load is unverified. No
claim of continuous collision between samples, compressed skin or
an approved direction under threat. The short accelerations are authored
to close the two joins. Actual loads have not been measured.

## Core seam

For the combined body run PineCrossing.py, then PineCrossing.export()
and the isolated NativeDraft.py with -WildDraft -PineWindfallReview
-OriginalStudy147. The new unsaved PineWindfall147 draft binds all
six clips. Require 582 keys, 36 extra samples and all five joins in
both evaluation modes. Inspect the coat, weights and tail separately.

On the PineWindfall.md route add -PineSpring. InstalledWalk.py --spring
requires both visits with 86 near and 118 far extra sweeps including
the 24 dismount sweeps, the same 38 homes and same live spruce pair.
The far approach is a separate route to the same tree. The diagnostic
cannot grant occupancy or move an animal.

For just the four clips use PineSpringImport.export() and then trial() in a fresh
private PineSpring147 destination with the existing -OriginalStudy147
gate. Keep the private OriginalReview.py contact callback through
53213c2a. Confirm all 388 phase keys, 26 intermediate cuts, 958
anchors and all three joins in both source and compressed evaluations.
Inspect paw, tail and ground contacts at each tier before further use.

Both Wildwood visits in Den149C and the earlier Fringe146C record 38
climbers. The closest recorded home is 106.53 m from the nominated
standing spruce. None can use this log within the 9.1 m home limit.
Den149C rejected installation. This study neither changes that outcome
nor creates a new resident. A separately approved fresh co-admission
and installed same-generation host remain prerequisites.

## Crossing in Wildwood

Use the private NativeDraft project with -OriginalStudy147 -WildDraft
-PineWindfallReview -SavePineDraft. This retains the unapproved draft only
in the staging project. Mount its PineWindfall147 directory at the identical
virtual Wildlife/Staging path in the editor review. Do not copy into Content.
Write the bytes from PineCrossing.crossing(24) and crossing(60) under
Local/Fauna as PineWindfall-147.24frames and PineWindfall-147.frames.
Both files are little-endian, one uint32 clip and ten floats for normalized
time, local origin in cm, forward and up. Each input has a fixed digest.

Use the 3303 PineGlade route with the same private physical bodies,
-PineWindfall -PineSpring -PineGlade -PineGladeMotion. Use PineScene.py
for CSV commands. Repeat in another empty profile adding -PineGladeDetail
and --detail to the generator. Both use a 24 Hz fixed world clock.
The first samples motion at 24 Hz. The lower camera samples at 60 Hz
with one pose per world frame, slowing only the squirrel to 40 percent.
Both use 2840 CSV frames and 120 seconds. Check each closed visit with
PineScene.py --check LOG SCREENSHOT_DIRECTORY and the corresponding detail
option. The frame check joins clip position, signed tree, current plant count
and unique captures. Inspect actual images separately for the first coat,
paw placement and the far landing. The isolated draft and this temporary
preview must never enter the resident list. Remove the motion switch and
mount for the ordinary field control.

## Responding to a walker

For the 24 Hz crossing only, add -PineChoice and replace PineScene.py
with PineChoice.py --mode Quiet. Repeat from fresh profiles with
-PineApproach and --mode Approach or --mode Interrupt. PineFoot places
the observer once on checked terrain. W and S exercise ordinary locomotion.
StormLeft retains the same detached camera. The animal only receives the
actual position, velocity, elapsed stillness and sight test. An approach
during a leap can defer the next departure. The two jumps remain committed.

Use PineChoice.py --mode Approach --check QUIET_LOG APPROACH_LOG and
--mode Interrupt --check QUIET_LOG INTERRUPT_LOG. Run PineChoice.cpp
separately with C++20, assertions, precise floats and warnings as errors.
This is a private encounter at a nominated site. Validate natural route
selection, active population admission, body and foot contacts, escape and
return before adding any home to a fresh world. No timing or network verdict.

## Listening at either rest

Repeat Approach and Interrupt separately with -PineListen and --film on
PineChoice.py. Compare the unmodified control with each corresponding
listening visit using PineListen.py CONTROL_LOG VISIT_LOG 0 for the
ground and 13 for the log. Check the command line, cue history, plant
identities, component-space joints and final settle before departure.
The private overlay borrows the playing pose, has no collision and
returns visibility to the base mesh before launch. A live ambient
occupant, continuous return climb and whole-skin contacts remain untested.

PineChoice156C vs PineListen156C held 247 frames at the fallen spruce.
PineChoice156A vs PineListen156D held 356 on the ground. The fixed camera
records 309 frames for the interrupted crossing or 44 for the first
response on the ground. Camera capture duration differs from alert time.
