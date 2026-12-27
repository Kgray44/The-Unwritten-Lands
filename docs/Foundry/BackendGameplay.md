# Foundry · Internal gameplay qualification and capture

**Addition to F09/F10 · Dec 26, 2026 · Requested by KG. Implementation and native commissioning in progress.**

The test operator must be able to play a disposable game through the actual game input and menu path, observe it, and collect rendered frames without using the physical keyboard, mouse, desktop or monitor. This is especially important while the owner is gaming, watching a film or otherwise using the computer. It extends [native qualification](Qualification.md), not the production input surface or a second build service.

## Architecture and boundaries

- **Host plan:** an immutable bounded local JSON action plan, created in a unique isolated test profile before the existing shared worker starts the exact development game. No network listener, remote console, shell commands, arbitrary executable, arbitrary file path, production save access, or dynamic code evaluation. Unsupported actions fail closed. Each plan pins the source, native DLL and unique run identity; each receipt binds the actual process, session and plan.
- **Game-thread controller:** a development-only opt-in runner, admitted only in the exact private unattended offscreen standalone context. Input actions use the same Slate/Wayfinder selection and gameplay-controller input paths as ordinary play, not direct page assignment, simulated success or teleporting through a walk test. Read-only observations come from actual player, world, menu, renderer and settings owners. A deliberately scoped teleported diagnostic may be separate but never earns ordinary traversal evidence.
- **Rendered capture:** a bounded game-viewport/render-thread capture of the requested state, not a screen grab or desktop focus operation. Wait for a real completed render and same world/viewport identity; validate image dimensions, full PNG structure/content and SHA256. Distinguish actual game-world or HUD capture from a settings/Slate layer that the path cannot render. A null, black, stale, truncated or unsupported capture is a hold, not a pass.
- **Host evidence parser:** strict typed, ordered actions, positive process identity, exact start token and profile, one terminal receipt per expected action, no extras or duplicate action IDs. Validate complete receipt/image bytes. A failed or interrupted action cannot produce a later fabricated PASS. Preserve the last confirmed state, raw log, partial screenshot evidence and explicit NOT_RUN rows.
- **Foundry boundary:** a specialized adapter joins the existing shared lease only after actual independent native qualification. It never launches a second worker, mutates normal player launchers or current user settings, packages, publishes, merges or releases automatically. Preserve regular F01–F04 practice routes and the currently trusted registry. For an owner using the computer, launch only with genuine offscreen/no-sound flags, bounded rendering, and the existing storage/process guards. Yield rather than interfere with another application.

## Initial typed action envelope

| Action | Meaning | Required observation |
| --- | --- | --- |
| wait_ready | Wait within a fixed deadline for actual world/menu readiness | Readiness, actual world/menu, frame, relevant curtain/route identity |
| menu_select / press | Use allowlisted normal menu targets or mapped keys | Selection and resulting real route/readback; no privileged menu setter |
| move / look | Bounded axes, time and view change through gameplay input | Grounded or relevant locomotion state, position before/after, view, key/input ownership, frame |
| read_state | Read actual game state | Typed current world/pawn/menu/settings; distinguish requested vs effective graphics |
| screenshot | Capture actual fresh rendered frame | PNG path beneath exact run only, checksum, size, frame and source context |
| exit | Leave via existing ordinary game termination | Actual process exit, retention/no-user-save receipt |

The negotiated versioned wire schema belongs to the source contract. The operator must not silently extend allowed actions via plan data. Future domain actions (equipment, drilling, crafting, settings Apply, flight, water observation) are individually typed and implemented through the real existing input/settings ownership paths with independent test evidence.

## First acceptance cases

1. A native offscreen normal-menu session enters an independent Hanami destination, waits until the actual curtain clears, walks on the real ground, captures a fresh frame, opens the real Compass settings route, changes one isolated reversible preference with actual before/mid/after persistence, returns to Windward, re-enters, restores the preference, exits cleanly. Preserve user profile and original launchers. The render captures must identify where they came from; no fake UI screenshot if capture does not include Slate.
2. A separate actual negative plan selects an unsupported action, times out a readiness wait, or tampers with plan/receipt/screenshot identity. It must fail closed without altering a user profile. Source and portable tests precede native. Native test timeline and actual logs remain separate from portable synthetic fixtures.
3. A later grouped case shares one compiled DLL across compatible route, visual, settings, and locomotion checks. No independent native processes may be called one session. Keep cold and warm measurements and compare actual frame pacing. Preserve standalone special profiles until this harness earns equivalent proof.
4. For F10, drive the actual world-owned gathering, custody, crafting, installation, save, exit and fresh-process replay chain. The current separate practice cases must not be reported as a single persistent journey.

## Qualification labels

Portable schema/tests, source integration, native offscreen control, genuine screenshot, normal owner foreground input, physical display/HDR, package, multiplayer and owner aesthetic/performance acceptance are independent. An offscreen game-driven input test may prove actual gameplay logic without proving physical device input or operator acceptance. Keep evidence, scope and limits distinct. Do not mark a launcher playable for the user until the relevant actual entry/return/control gates are met.

The first backend implementation is being developed alongside existing Foundry automation, Hanami, Kestrel and Compass. No new production listener, machine-wide service, automatic release or external endpoint is part of this design.