# Headway • A question at the ford

Private source return for [HW01 and HW02](../../Headway/Playtests.md) and [W01-02](../../Waypoints/01-The-First-Homestead.md). The [integration register](../../23-INTEGRATION.md) keeps Wayfinder responsible for the shared menu and Core responsible for admission. No shared gameplay file changes in this range. No package, player acceptance or live site delivery.

## What you will notice in the game after owner activation

A verified print offers **Keep a question** beside **Write about this**. Under **Curiosities** a saved question leads back to its original print. Later lines stay separate. A missing original leaves the words readable. An idea can stay open forever, be set aside, revisited or marked answered. Quiet cues can be turned off. Nothing adds an objective, map pin, unlock or deadline.

1. Core and Wayfinder review [the small menu patch](Wayfinder.patch). In the admitted source checkout run `git apply --check docs/returns/Headway/Wayfinder.patch` and apply with `git apply` only in the owner integration candidate. The Headway implementation is included inside WayfinderAlbum.cpp to reuse its private album adapter. The patch changes the menu header, dispatch, layout selection and print actions. No changes to pawn, binds, camera, build rules, waymarks or maps.
2. Use Win64 Development, Windward, normal renderer and separate empty Saved roots for A and B. No gameplay flags in the normal Development game. For a separate editor trial enable `-FreeGaze -FieldCamera`. Use an ordinary standalone journey with a reachable creek, a saved waymark and a stable world GUID. Record the actual start and walk. The scripted wading probe disables Field Camera and cannot substitute for this route.
3. Walk to a ford. Equip with **B** or D-pad up, raise with right mouse or LT, focus with **F**, shoot with left mouse or RT. Take two visibly distinct photos of the banks. Lower and stow. Open **F10 / Menu → The Explorer’s Journal → Photographs**. In the newest-first album select the earlier print by subject. Choose **Keep a question**, enter “Where does the water go?” and finish typing with Enter. On controller, A leaves typing for the letter dial, left/right selects a character, A writes and X erases. Select **Save as curiosity**. Return to the field and walk away. Verify movement, view, clean camera framing and ordinary menu access. Save with **K** on dry footing and exit fully.
4. Restart A with the same Saved root and waymark. Open **Curiosities → the question → Open print**. Require the first picture. **Add observation** beside the image, save a second line and return from the original album print. Page keys or bumpers scroll the text. Check focus after Enter, cancel, Back during decode, controller/keyboard changes, quick reversal and returning to the camera. Repeat with both V perspectives, 720p and 2560×1600, 130% scale, contrast, muted sound and reduced motion.
5. On a disposable copy reorder the album, remove the original, substitute the other file under its name, restore the original and retry. Require unavailable, unavailable, then the correct picture. Preserve the original lens record. Repeat in another world and B. Check the question, thumb, title and site link never enter a shared view or export. Test a denied guest separately. The pre-existing local screenshot roll is shared within a Saved root. Private journal permissions do not isolate that roll or the operating system.
6. For the paired route carry the same world and question to Willowbend. Only the Echoes owner can supply the committed visible sighting from its pinned history. Walk past the paving, observe the wheel, redeliver, then return by the wall. Link the sighting by choice and add a line. Require one site per observer, intact wording and no automatic survey. In a separate control never open the book. Walk, gather, craft and fit a beam, save and return. Record the first missing prerequisite separately.
7. Optional later steps include writing an intention and keeping a second question. Pair it from the first page, compare, restart and unpair. Page and print numbers help distinguish equal titles. A link cannot change the underlying photo, inventory, repair, map or other page.

## Boundaries and visibility

| Record | Same local profile and world | Other profile or journey | Guest or shared world |
| --- | --- | --- | --- |
| Question, observations, intention, answer, comparison, cue preference | Author only | No projection | No text, link, label or RPC |
| Original and lens metadata | Only the matching camera receipt and image can fill the page | No cross-profile lookup | No new thumbnail, caption or image export |
| Committed site sighting | One per observer and site. Manual link only | Independent observation required | Echoes owns the public site and its history. No visit inherited |
| Optional joint reading trial only | Author previews one exact line and chooses to offer it | No cross-profile opening or guest entry | Only the second seated reader after acceptance, for this revision and invitation. No third viewer, automatic copies, photo, attribution, site or metadata |
| Legacy notes, album, surveys and objects | Existing routes unchanged | Existing owner rules | Meridian retains place knowledge and Keepsake retains objects |

The solo adapter uses the private Wayfinder directory, world GUID, terrain digest, authored revision and local observer. Different Saved roots must stay distinct. Moving the root changes its identity. A shared local player slot is not an account. Network sessions are denied pending Fellowship identity and grants. A world fork must receive a distinct world identity from Core. No seed, original bytes or personal directory is stored in the record.

The existing private writer publishes a checked, versioned .book file inside Notes-v1 by same-directory replacement. Existing .txt files stay untouched. Unknown, damaged or conflicting records are preserved. Failed writes retain the open draft for retry or copying. The draft does not survive process loss. Each line accepts up to 180 UTF-16 units. A page holds 32 lines. A notebook holds up to 256 pages, 512 sighting references and 512 KiB of payload, whichever fills first. It reads a bounded file on entry and rechecks before writing. Measure game-thread cost at the limit. Screen changes cancel the async print reader and generation and owner checks precede upload. Only a single known sighting is offered for linking until Echoes supplies safe display labels for multiple sites.

## Paired owner hook

The solo question has no Echoes dependency. The optional [adapter](../../../Source/UnwrittenLands/Headway/ObservedMill.h) and paired test use the private Echoes mill interface at `4f4bd73a2ba30c3c34f095f979ee10e775115201`. Include the adapter only with that interface. The owner calls this on the game thread after validating the actual local observer, world lineage, receipt and pinned history.

```cpp
Headway::FJournal::Deliver(User, Committed.EventId, Headway::ObservedMill{Pinned, Committed});
```

User is the existing Wayfinder session. Committed must already target its local observer. Never rewrite the recipient at delivery. Missing authority means no call. Redelivery cannot create a second sighting. A false result means no new private commit and must never cause a second world action. No production sightline publisher is assumed.

## Optional visiting and reading trial • HW07

The native path stays solo. [Visit.cpp](../../../Tests/Headway/Visit.cpp) exercises two additional owner boundaries together, using fixture seats, principals and sightlines. The exact private commits are in [visit.py](../../../Tests/Headway/visit.py). They are separate from main and optional for the ford.

- Echoes addresses a committed receipt to a connection. Before dispatch the owner re-resolves the ready controller, policy and island and checks [MayDeliverMill](../../../Source/UnwrittenLands/Headway/VisitingMill.h). A new connection requires fresh authorization. The trial follows the Echoes fixture convention of JournalKey(actor) for a visitor and the four world GUID parts in order. Core must confirm a stable mapping before native use. A visit grant alone never yields a sighting. The recipient validates again with ObservedMill. Only their own local writer can save it.
- For [SharedLine](../../../Source/UnwrittenLands/Headway/SharedLine.h) use one author-local selection per live Touchstone channel. The channel outlives that selection. The owner supplies non-recycled book, page and snapshot handles for this specific line, the notebook revision, the saved world, two live seats and explicit show and view grants. Keepsake item fields remain empty. Rebuild ReadingAccess from current Fellowship visits at each action. No private text, IDs or profile data go to an intermediary host.
- Preview the exact line and the intended recipient locally. Explain that the words themselves can reveal places or names. Only an explicit offer followed by the intended reader's affirmative answer can display the line. Render the result of View only for that recipient. Clear old pixels on empty, on any invalidation and before a page turn. Call Withdraw on dismissal or disconnect. A new preview ends the previous view. Touchstone owns invitation and expiry. A decline, expired ticket or old connection never substitutes for acceptance. No durable export or search index.
- This test uses synchronous owner calls in one process per phase. Network activation requires a private recipient-only presentation path, owner-resolved rights and live peer tests. Do not copy a notebook to the server or enable the solo UI for guests.

## Reproduce without Unreal

Use a VS 2022 x64 developer shell, a disposable output directory and a compiler with C++20. Put build outputs outside the checkout. Use the existing storage guard first. These are separate runs. The solo test takes only the Outing executable. For the paired test EchoSource points to the Echoes checkout’s Source directory. B3 points to the engine’s installed ThirdParty/BLAKE3/1.3.1 directory.

```powershell
cl.exe /nologo /std:c++20 /EHsc /W4 /WX /utf-8 /permissive- /Fo"$Out/Outing.obj" /Fe"$Out/Outing.exe" Tests/Headway/Outing.cpp
cl.exe /nologo /std:c++20 /EHsc /W4 /WX /utf-8 /permissive- /I"$EchoSource" /Fo"$Out/Willowbend.obj" /Fe"$Out/Willowbend.exe" Tests/Headway/Willowbend.cpp
python -B Tests/Headway/cold_return.py "$Out/Outing.exe" "$Out/Willowbend.exe"
cl.exe /nologo /std:c++20 /EHsc /W4 /WX /utf-8 /MD /I"$B3/c" /Fo"$Out/Media.obj" /Fe"$Out/Media.exe" Tests/Headway/Media.cpp "$B3/lib/Win64/Release/BLAKE3.lib"
cl.exe /nologo /std:c++20 /EHsc /utf-8 /ISource/UnwrittenLands/UI/WayfinderII /Fo"$Out/PrintGuard.obj" /Fe"$Out/PrintGuard.exe" Tests/WayfinderII/PrintGuard.cpp
python -B Tests/Headway/media_loss.py "$Out/Media.exe" "$Out/PrintGuard.exe"
# Optional Field Camera method test with the pinned Meridian archive types.
python -B Tests/Headway/lens_return.py "$Out" "$B3"
# Optional joint route with the local Git objects listed in visit.py.
python -B Tests/Headway/visit.py "$Out"
```

**PASS, isolated.** Six processes cover saved associations, identity failures, stale drafts, out-of-order events, repeat visits, comparison, Unicode and size limits. A four-process paired test uses Echoes’ validator with synthetic sightlines. A separate four-process test uses two synthetic PNGs, the installed BLAKE3 library and Wayfinder’s print guard. The image check uses fixture IDs and does not exercise the live .lens decoder. The joint test does not establish a physical walk or real co-op.

**PASS, portable lens records.** [lens_return.py](../../../Tests/Headway/lens_return.py) ran ten processes with two distinct shutter IDs over identical synthetic PNG bytes. It uses the unchanged Field Camera PackDetails, ReadDetails and JournalCaption methods, Wayfinder's bounded read and Headway's Reference and Resolve methods. The first record reopened, accepted a second line, then rejected a different ID under the same filename and digest, a different world, another leaf, damage, truncation, excess size and loss. Both replacement records still resolved under their own identities. Restoring the original restored access. The second receipt stayed valid throughout. The test uses Meridian's portable types at b4ab7483f3899390f515b501d2e23c3f9a10c952 with test extensions for stills, fixed ASCII filenames, repeated-byte GUIDs, lower-case digests and no wildlife tail. This checks the method logic only. Native serialization, field capture, image decoding, rendering and world return still need the game.

**PASS, optional paired trial.** Seven processes, four for the original ford record and three for invitation, visit and rejoin. The last three checked 58, 33 and 31 conditions. The guest had zero pages throughout and 0, 1, 1 sightings. This includes failure before a private write, successful redelivery, a second route, an edited page, denied access, a third reader, decline, timeout, withdrawal, replacement connection and renewed consent. The original author's record stayed byte-identical. No peer transport or in-game disclosure was exercised.

**NOT RUN.** Core integration, native gameplay, actual photo and restart, UI performance and appearance, accessibility, peer privacy, shared world return, map fog and owner acceptance. The one-line intention and comparison are partial HW05 and HW06 increments. The three invention routes, equipment familiarity, native selective reading and longitudinal play remain dependent on their domain owners and game trials.

**Proposed tracker row** • Headway, private prototype, HW01–08, 10%. Next prove the original from two real field captures after process exit and re-entry, then test a second private profile.

**Rollback** • Omit this range and the owner hooks, or remove the hooks first and revert the contribution in reverse order. Preserve the notebook and original media. No migration or world rollback is needed.
