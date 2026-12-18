# Wren on Windward · two-player contact

## WHAT YOU WILL NOTICE IN THE GAME

Core shipped the sitting correction and ordinary Field actions in Windows Development 096 (c01c0ded). The new gaze and joint animation described below are separate editor-tested returns. Build 096 still uses the earlier reach.

On the normal Windward landing, open **Field actions** with **E** or the displayed binding. Use the arrow keys and **Enter** for **Sit down** and then **Stand up**. A gentle slope now works on the first attempt when the supporting ground is continuous and dry. A ledge, water or a blocked seat can still prevent sitting.

With two players on the same build, stand facing one another on open dry ground about a metre apart. Open **Field actions**, select the other explorer under **Together** and choose **High five** or **Shake hands**. The other person chooses **Accept invitation** or **Decline**. Either player can use **End gesture** during contact. Try letting both gestures finish, then end a handshake just as the hands lift. **V** changes perspective. A direct rear view can hide the companion. The comparison uses a side view.

In the candidate the inviter lifts first. Both explorers lean into a high contact, recoil, then lower their hands. The handshake closes around the grip, lifts, dips and releases. The knees and free arms follow the shift of weight. The characters stay at their standing positions. Cancelling releases authority immediately. The hand returns relative to its own body even if the player turns away.

## Scope and adoption

- Base 6a8c4df1473eba13041d34da031a929d5556eaf1 (#68, atop #64). Capture control b95225cd23f3064c611b25c19c2d40b233e38ffa. Candidate implementation 661f840a, corrected release and editor build 5b52d1656ee8bde35abbe80ef6058ceee6095e1f. Final capture eacc3db5c49beb579e3bdd8c14d75d3d202a1660 changed the test only.
- Character/ExplorerDynamics.h contains the timing and monotone withdrawal. ExplorerExpression.cpp and .h contain the pose and accepted lead role. Tests/ExplorerDynamicsTest.cpp, EmbodimentDuet.py and EmbodimentDuetCheck.py cover timing, joints, identity and clips. No asset, save, input or licensing change. No per-frame network messages. The accepted gesture state has one extra bool. Rebuild all endpoints together.
- Genesis Core alone integrates. Keep the newer shadow, water, camera and UI work. For rollback remove #73 as a unit on both ends while retaining the #68 base. The 096 seating correction and Wayfinder actions can stand independently.

## Matched measurements

UE 5.9 Win64 Development Editor, ordinary Windward outfit and map, scripted local listen host and owning client, two worlds on one PC. Both runs used the same input schedule, a staged 100 cm approach and side view. No actor movement or camera writes during actions. The script called the real Hands request, consent and cancellation functions. It did not drive the menu. Four evaluated bodies per tick, 241 ticks per run, 24 Hz. Both runs passed the request, action, return and interruption assertions with clean shutdown. The comparison passed all matched cue checks within 2 ms. It also read the candidate's lead role on both copies of each character.

| Measurement | Earlier | Revised |
|---|---:|---:|
| High-five frames where both worlds had less than 6 cm between estimated palm centres | 7 | 4 |
| Median wrist bend near high-five contact | 65.5° | 37.9° |
| Median palm height above elbow near high-five contact | 15.79 cm | 25.39 cm |
| Median wrist bend near clasp | 27.8° | 15.3° |
| Peak palm travel in one frame during interrupted handshake | 22.40 cm | 10.81 cm |
| Peak palm travel in one frame during full high five | 12.76 cm | 13.99 cm |
| Peak palm travel in one frame during full handshake | 6.83 cm | 7.65 cm |
| Largest corresponding palm discrepancy across worlds during high five | 0.82 cm | 1.04 cm |
| Largest corresponding palm discrepancy across worlds during handshake | 0.49 cm | 0.79 cm |

The faster preparation increased peak travel in the uninterrupted gestures. At high-five samples 25 and 26 the narrowest signed separation between corresponding distal joint centres was 1.5374 cm. Each thumb remained 1.88 cm on its own side. During handshake rise at 1.113 s and dip at 1.488 s the palm centres stayed 4.10 cm apart in both worlds. The lift was +3.36 cm and dip −2.99 cm. Wrist angle uses the forearm and wrist-to-middle-knuckle directions. These checks cannot establish skin clearance or the fit of future outfits.

## Reproduction and limits

Use the shared Unreal lease with player priority, normal test profile and private logs. Run Character/Tests/EmbodimentDuet.py offscreen with `-unattended -RenderOffscreen -NoSound -NoLiveCoding -NoAutoRecompile -WaymarkTest -benchmark -fps=24 -CompanionTest -MULTIHOME=127.0.0.1 -ExplorerShots` on each pinned revision. Run `python -B Source/UnwrittenLands/Character/Tests/EmbodimentDuetCheck.py Local/Duet-before.log Local/Duet-after.log`. Use the later reader for both. Check the lease and log for errors independently of the exit code.

- PASS Duet-build and Duet-after, uncontended. Earlier module d65b7289 SHA256 AECF10B079EA1E3E9A6C35BC266F76081A9A994B0568304F510264BD976EE918. Revised module SHA256 C8FDD67A22D9AA3A909B8A3B6D68BF995BC7845FF64292E503052AA1C4D3C86C.
- PASS local uncut pair ScreenShot11782–11949 and 11950–12117 (168 frames each, 1009 × 544). The separate interruption is 12118–12141. Local WrenDuet.mp4 and WrenDuetRelease.mp4 decoded at 168 and 24 frames. Open WindwardReview.html for slow playback. No public upload of private screenshots.
- PASS MSVC C++17 timing, stagger, common contact, monotone cancellation during changes of pace and return at 24, 30, 60, 90, 120 and 240 Hz. The filmed cancellation was stationary and came from the guest.
- PASS prior Wayfinder PairB 6a8577ee with the earlier poses. Independent invitation controls, refusal, withdrawal, acceptance and end were exercised through the menus. All four seated hips read 14.5000–14.5002 cm above their local support.
- PASS Wren-neutral and Wren-look on the preceding #68 code. 288 frames per take at 24 Hz, peak eye rotation 2.447° to 6.185°, head yaw range 5.612° to 12.444°. Eye motion preceded 1° of head yaw by five frames. A check assuming identical eyelid tension across different face directions was invalid. Sun-facing changes the tension.
- NOT RUN on this revision with public network conditions, two physical machines, extreme body proportions, all terrains or in a package. Capture readback and fixed time preclude performance claims. A separate no-capture timing pass should measure WandererContact inside WandererPose without summing nested scopes. Free Gaze seating and side orbit require the separate combined trial.
