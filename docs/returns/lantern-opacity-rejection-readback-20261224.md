# Native opacity rejection readback

Actual fe144751 module compiled, then the one-branch native Python commandlet
returned an empty native string 1.22s after script start. The old code used
the same empty result for every gate, so the real reason is unproven; no
bake completion, explicit shader failure or exact native graph rejection was
logged. The native asset/author receipt, source stage and old failure remain
intact. Do not weaken any gate or rerun unchanged.

This source-only diagnostic successor logs the exact first rejection code
and relevant aggregate stage data (asset, source descriptor/slot count,
material blend, UV channel and graph dependence flags, clip, bake return/
dimensions/encoding/opacity count, source slot and UV domain, final source
triangle counts). The existing predicates and rejected-empty return behavior
are unchanged. It does not log raw private mask or source XYZ. The existing
successful geometry output is unchanged and native Python still fails on a
rejection. No new native launch, asset authorship, or release proof.

Only after actual first Studio playable and root-coordinated native slot,
run the identical bounded one-branch native proof with these diagnostics.
A graph dependence/UV rejection will require a legitimately different
material-aware source sampling approach, not bypassing it. If the source
material is opaque rather than masked, investigate its actual geometry rather
than inventing opacity. If the bake itself rejects, inspect exact returned
size/encoding or uniform mask. No claim on the lighting fix yet.
