# Paired native opacity evidence audit (offline; independent of active bake)

The original proof discarded refused triangles before adding their physical
source area. Thus 512 and 1024 retained fractions could refer to different
accepted subsets. The native driver already disallows any refusal for its
strict author-feasibility result, so this is a measurement-report correction,
not grounds to retroactively label an otherwise blocked result successful.

New offline auditor binds exact ordered source UV0/XYZ samples, asset,
material, actual clip and source roster between both resolutions. It reports
total physical source area regardless of refusal; accepted/refused source
areas; explicit zero-refusal and zero-retention counts; refusal categories,
sample indices and area; retained-fraction bounds over all source area; and
convergence/fragment counts on the intersection of accepted samples. The
same paired denominator is used at both resolutions. No fragment cost
projection or author feasibility is permitted when any sample is refused.
A genuinely clear accepted triangle is a measured zero, not missing evidence.

Synthetic regression: a high-resolution checkerboard exceeds the work
budget for a large source triangle while a smaller UV triangle remains
accepted at both resolutions. Full source area is 2.5; high resolution
refuses 0.5; same paired source area is 2.0; paired delta is zero but strict
feasibility still fails and fragment projection remains null. Degenerate
UV, zero retained area, reordered samples, changed clip and legacy metric
replay are also covered.

When the actual native bake has a measured terminal receipt, the auditor
validates source identity, equal asset and retention attestations, native
completion log and each private sample hash; it replays the original
accepted-only measurements before producing paired aggregate metrics only.
No private UV/XYZ or mask samples are emitted; no modifications to current
native driver or source branch. Use OpacityEvidenceAudit.py receipt
private_samples_dir native_log fresh_output_json after actual receipt.
A blocked native run is not rescued by this auditor.

A paired-feasible result supports only further single-branch author
qualification, not whole-tree or whole-world lighting. Must retain all
130,071 original bark triangles, model actual foliage mask, verify source
geometry bounds, real shadow transmission and performance before expansion.

The exact serializer-only compile repair fe14475174bed4497431f02ed5f57a2b75ac4745
is also admitted by this offline auditor. Its source diff from f3d9e364 is
one line, passing the already-shared JSON reference directly to the installed
UE5.9 API. No mask, geometry, thresholds or native asset changes. The original
failed compile receipt and earlier offline audit remain preserved.
