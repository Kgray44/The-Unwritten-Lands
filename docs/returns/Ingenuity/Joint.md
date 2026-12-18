# Homestead and Ingenuity · isolated two-bay lift

**Status on 18 December 2026** — PASS portable device record and local host simulation. **NOT RUN** joint Unreal build, in-world lift, H01 save/restart or human acceptance. Only [the separate Entry workshop](README.md) has verified Unreal footage. The two-bay test stays editor-only and standalone. No co-op command path, public mark changes, package or launch registration.

## Dependencies and ownership

| Input | Owner and required revision |
|---|---|
| Windward and admission | Genesis Core. The private H01 overlay was prepared on `83e8d66c` including 097 `fe1420c7` and the `fed2d0dc` finite reservoirs. `d74e1a9f` changed docs and `1edb4ef0` changed Wayfinder only. Core retains authority over current main and shared integration. |
| Structure and isolated mark | Homestead H01. `e31e3e9e` is the compiled H01 base after `4256b813`. Use its matching private Core overlay and Embodiment prerequisites, then Homestead's separate private joint hooks. Homestead supplies both ground-backed bays, host device ID, occupancy and removal checks, optional RigData, rollback and stationary player landing. Record the actual host test commit and both lease receipts on execution. |
| Machinery | Ingenuity owns only `Source/UnwrittenLands/Engineering` at `0e654f0475b05c57db750d9d5682b1e0ea4b040c`. On top of `c9a51fb9`, use `eaff2177` for stale commands and missing collision, `477a7507` for the bounded record, `68ad438b` for the lifecycle and `0e654f04` for the existing digest plus recipe version. No grid resampling. Include `Engineering/Joint.h` in the host test translation unit after `Homestead.h`. |
| Independent evidence | Ingenuity `Tests/Ingenuity/JointRecord.cpp` and the read-only audit in `71381a1c`. No changes to the H01 decoder or shipping dependencies. |

## Trial and rollback

Homestead owns the only joint build and solo run in separate shared admissions after its earlier tests. Use a fresh private H01Trial profile, the H01 test setup in `docs/returns/H01/README.md` in the host tree and the additional `-HomesteadRig` flag with `-HomesteadCheck -WaymarkTest`. Never open personal marks. Keep the original Entry and H01-only checks separate.

1. Accept empty device data as no installation. A disassembled but registered device still has a full record. Keep the H01 home payload unmodified and reject nonempty device data without restored supports.
2. Place two eligible aligned, host-owned bays spaced 360 cm along local +Y. Verify stale serial, foreign or repeated ID, reversed pair, unsupported pad, occupied volume and competing installation rejection. Use a grounded approach near local (−176, 82) cm from the first bay. The gate centre is at (−73, 82, 130–162) cm. Require host clearance and unobstructed interaction within 220 cm.
3. Install one device and call `BeginLift`. The controller must issue fresh inspections for each accepted command. Reject stale actions and the wrong far support. Confirm actual attempts to remove **either** support fail and new overlapping construction is refused.
4. After about 1.55 simulated seconds, call `CheckLift` and save both records together with the gate open, water partly spent, load in transit and wheel turning. Check `RejectsForeign` using the recorded device. Preflight target bytes before retiring the previous device. Preserve the prior record for rollback before `Unload` releases its own lock.
5. Restore physical structures first. Validate the saved recipe, digest, authored revision, ordered IDs and local geometry. Keep the payload pending until the local builder is grounded, clear and in range. Rebind through the live serial. Run `CheckResume` and compare `Store` against the saved bytes before the next simulation step. Reject the earlier inspection and verify continued travel on later steps. On failure restore previous structures and machine together. Do not accept a fresh fill as recovery.
6. Run `python -B Tests/Ingenuity/JointAudit.py <private-Probe-file> <joint-log>`. This checks the H01 layout, host identity, nested CRCs, rising load, mass, kinetic energy, lift work and loss against the logged result. It cannot verify spatial clearance, permission checks, whole-slot validity or human input. These need the actual host proof.

To remove the trial, omit the private host hooks and optional record together. Preserve diagnostic slots. Never convert an occupied mark to an empty one. Retain the known working launcher and the separate Entry test.

## Evidence available

- **PASS** MSVC C++20 x64 optimized with precise floating point and warnings as errors. The 224-byte record wraps an unchanged 136-byte device. Rejected 1,792 one-bit mutations, spliced devices, invalid identities, short or long records and invalid states even with repaired checksums. A half-step interrupted lift matched continued execution byte for byte. Packed stores retained their contents.
- **PASS** local C++ rehearsal of the actual joint methods using simulated engine objects, supports, player reach, transforms, collision readiness and time. At 93 steps the upper tank held 868.825394 L, the lift was 0.30561638 m and speed was 8.19403338 rad/s. A changed world origin with unchanged local pads restored the same bytes. Missing readiness, changed recipe, misalignment, obsolete actions and a busy receiver failed closed. Lift height continued to increase after restore. These are simulated host results.
- **PASS** `python -B Tests/Ingenuity/TestJointAudit.py` and a C++ record read independently inside a synthetic two-pad byte sequence. The energy residual reconstructed in Python was below 1e−12 J. No real H01 slot was used for these checks.
