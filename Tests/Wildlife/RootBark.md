# The same rabbit behind weathered bark

Private reader extension to 4752d38f. Use the existing [InstalledWalk](InstalledWalk.md)
G/H route with the approved prepared 3303 host. For the separate surface trial
add `-WoodlandRootBark` in both processes. Keep the original control without it.
Add `--root-bark` to InstalledWalk.py, InstalledRestore.py, BrushFit.py,
TestBrushArrival.py and WarrenObserve.py only for logs from the variant.
Keep `--revision 3303` on InstalledWalk and the normal inputs and gates on every
reader. The new switch is mutually exclusive with the original G/H fixture.
It has no effect on spawning, geometry, occupancy, saves or collision.

Require an unattended offscreen game trial and the same installed 7901
derivative from each physical generation between admission and publication.
A ticket can repeat in another process. Check it inside the matching visit.
All views must still name the same physical mesh, and all existing checks
for body, face counts, support, resident, time, restored profile and marks remain.
Use Relics' separate DenViews for the optical control. The open front
and known LOD 3 edge ray constrain any claim about concealment.

`python -B Tests/Wildlife/TestRootBark.py PROFILE PRE_LOAD_SHA FIRST_LOG LOAD_LOG`
takes the **original** 149G/H pair. It checks the original restart and three
recorded visits first, then creates surface rows only in memory. Both passed
and 26 changed cases failed, including moving the marker after installation,
a marker bound to a stale generation, mutation of a single rib view and mixed
surfaces across restart. No new Unreal launch or 7901 gameplay result.
