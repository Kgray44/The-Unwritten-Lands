# Typed portable specialist: PreparedBeam

The new optional routine kind is `foundry_portable_beam_v1`. It does not
register a native Windward case, and produces no game/save/build-release proof.
A reviewed operator installs a routine with these exact fields:

- kind: foundry_portable_beam_v1
- profile: portable-beam-v1
- compatibility: Portable offline only
- cases: ["PreparedBeam"]
- assets: []
- max_batch: 1
- id: unique routine ID
- baseline: exact exclusive reviewed base SHA
- reviewed_source: exact reviewed child SHA
- enabled: true only after Core review

Submit the actual focused Beam source change with exactly this profile and
compatibility; no dependency, no asset or additional cases, no arbitrary
command/tool metadata. Register/admit through existing operator controls.
Standing auto-admission intentionally cannot authorize specialist executable
source. Once explicitly admitted, the AUTO worker freezes and dispatches
without another manual per-stage action. It uses a *single* portable test stage
rather than native prepare/build/Write/Read. Core must install this source
version before enabling a routine.

The frozen Git tree must equal the reviewed source tree, not just share a
revision string. Export bounded text Quartermaster headers and the real Beam
TU into a fresh D-only per-attempt directory. Use the installed CMake policy
and existing Beam suite, one portable C++ build and the exact grouped/
separate/fresh-read and two rejection controls. Existing host worker lease,
storage reservation and player/gaming gates apply; opaque compiler phases
drain rather than orphaning another process. No active UE project or native
cache is used. Output is separate PortableResults/<batch>/<attempt>, never
native Results. Scheduler recovery and explicit retry preserve old attempts.
The source receipt, binary hash and seven physical custody bytes per profile
are checked before a portable pass; exit zero alone is insufficient.

This is source implementation only until an actual Core-reviewed installed
worker executes the exact portable Beam suite. Source/scheduler simulations
do not prove a native construction or persistent game save. Other specialist
cases need their own bounded adapters and reviewed exact source profiles.
