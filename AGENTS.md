# Implementation contract
Status: owner-directed founding requirements, 2026-12-16. Read this file and docs/01-GENESIS.md first. Other docs describe target designs, not existing features. Owner's newer explicit instructions prevail.

## Priority
1. Get a native UE5 character moving immediately, using the installed engine and a standard template.
2. Keep a playable checkpoint available while improving world, visuals, ocean and networking.
3. Preserve native editor authorability, multiplayer-compatible architecture and world identity.
4. Deliver actual evidence, not screenshots masquerading as playable software.

Do not spend the first session designing an engine, writing elaborate governance, creating CI infrastructure, or inventing future mechanics. Use ordinary Unreal workflows. PIE is an acceptable first playable checkpoint; a packaged Windows Development build is the next delivery target, not a prerequisite for showing PIE. Never delay delivery for a custom FFT ocean, infinite terrain, menu polish, or a second human player.

## Non-negotiables
- Unreal Engine 5; normal .uproject, native maps/assets/Blueprints. No alternate engine, external renderer, custom editor dependency, or generated-only asset pipeline.
- One character with local first/third-person switching. Standalone works without a network service or account.
- Authority-first co-op architecture, initially listen server, aim for 2–4 players. Two humans joining successfully is NOT a mandatory gate. Record actual test coverage; owner may accept solo-only progress. No claim of verified co-op unless tested. Do not block independent visual/world work on network testing.
- Real seeded geography, not a fixed map with random trees. Keep seed hidden by default. Deterministic generator and stable IDs; protect existing worlds against silent generator changes.
- Expose reasonable design settings via native editor properties, Data Assets, Blueprints, materials, PCG graphs, etc. C++/shaders for algorithms where useful. Preserve owner edits; no silent bulk regeneration or asset replacement.
- Realistic/cinematic natural world, not a clone of any referenced game. Ocean is a first-class environment; start simple, evolve toward spectral waves.
- No mandatory survival, combat, romance, crafting or story in Genesis. Future optional engineering, companionship and adventure share a common world.
- Do not commit engine source, restricted assets, credentials, local paths containing personal data or massive generated files to this public repo. See references for asset policy.
- Maintain one primary checkout/install, bounded caches and one packaging owner. Maintain at least 30 GiB free on relevant drives or stricter owner policy; preflight expected transient size. No destructive cleanup or engine upgrades without owner authorization.
- Coordinate exclusive writers for binary maps/assets. Never open or overwrite a map concurrently with a human editor. Do not auto-merge binary conflicts.

## Execution and evidence
Start with actual installed-tool discovery, not assumed paths/version. Deliver first playable path/controls as soon as verified. Maintain explicit evidence statuses PASS, FAIL, NOT RUN, OWNER ACCEPTED LIMITATION. A successful compile is not a playable test. A standalone editor launch is not a packaged launch. Local PIE multiplayer is not internet co-op. Document blockers, dependencies, actual logs, revision, known issues, and smallest next action. No invented metrics. Keep old playable build until replacement smoke test passes. Respect active desktop sessions and avoid disruptive simultaneous launches. Update README and a brief status record as implementation progresses; do not let documentation become the critical path.

## Document precedence
This contract and explicit owner decisions govern; Genesis is immediate scope; subsystem designs are intended architecture; roadmap is optional future direction. Proposed asset/class names and numeric defaults may be adjusted with a brief reason. Record material deviations, especially editor or multiplayer tradeoffs. No need for an approval ceremony for small reversible implementation choices.
