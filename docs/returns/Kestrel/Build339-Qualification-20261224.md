# Kestrel · Windows Build 339 qualification

**Local normal-play publication verified, 2026-12-24 15:30 EST.** Built source `2a50293b7c72b71af4efb4bc46b699fce4a1a851`. Normal launcher registry, verified build record and packaged slot receipt agreed on ID 339 and that source. Existing private forest preview remains independent; no licensed asset is included here. This record is not a protected-main merge or owner visual/handling acceptance.

## Actual verification

- Editor: 11/11 native flight routes passed (cruise, flare, natural landing, bank, mouse, flight, low jump, straight/banked stall, swoop and high dive); independent real Artisan basket gate passed before cooking.
- Cook/stage: AutomationTool exit 0, 108.74 s BuildCookRun. Staged 17/17 gameplay tests passed, including atmosphere, cruise, flare, terrain landing, stalls, bank, wearable, mouse, material write/read, flight, low jump, Quartermaster write/resume and Artisan basket/resume. Required general gameplay and destination smoke/return checks passed before normal publication. No interrupted staged practice attempts.
- Real staged held-forward cruise: 111.3918 m in 14.26 s versus 15.63 m in 3.55 s for the matched folded baseline. Initial launch speeds were 7.6006 and 7.6000 m/s; 13.46 s loaded and 9.01 s stable. This is one fixed qualification course, not a universal glide ratio.
- Staged explicit flare: articulated trailing flap 38.00 degrees, carrier bounded at 8.00 degrees, clean terrain landing. Unassisted natural landing: 32.31 m, 7.45 s airborne, no rejected or rescued attempts.
- Editor actual swoop 198.4932 m versus 19.0698 m baseline; high dive 432.0909 m versus 38.4222 m baseline. Both actual test routes passed with real landing. These are editor qualification results, not additional staged package-specific routes.

The predecessor's calm-flare corridor sampling was dependent on the arriving pawn rather than the island. The new canonical island-lattice survey and bounded half-cell refinement keep the preflight requirements intact; both separate targeted native proof and complete requalification were required. Previously preserved failure evidence remains intact. No gameplay autopilot or corridor bypass was added to achieve a pass.

## Evidence pins (private local evidence; SHA-256)

| Receipt | SHA-256 |
|---|---|
| Normal verified build | `571e94196049fcf8727bc943b97d6ed2dc716128cdf8cfbd30cc8aca923a66e6` |
| Staged practice | `4ed612e577e5b9d9724b62a49ae90893bda09899afebc478545acaef9869e36c` |
| Editor flight | `ac503361feb65ca2a6b67aec6e81acdc9650c75260a368d15f065e299ba5fe57` |
| Editor Artisan | `769fa9e8b78889f9ea0ac8146e94713c7406ed382462d9425421c4a045ef8270` |
| Canonical flare audit | `07f37eb30b46e63781aa561b61a75841339b0bedf2a8e88dd6e35c6fa343cfb7` |
| Packaged file inventory | `9fec10a0c5578bcb6489962991605eee84cc73aacc23b901859b0a799637c3bd` |

Next: owner playtest for cinematic, player-controlled flight feel and environment-specific flight. Source integration into main is a distinct operation; do not merge the entire local combined history indiscriminately.
