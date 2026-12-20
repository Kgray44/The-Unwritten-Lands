# Beaver source check

Source [Grab3D, North American beaver](https://grab3d.com/models/animals/north-american-beaver/),
rigged GLB marked CC0-1.0 on the armature. Read only from
`Local/Fauna/north-american-beaver-rigged.glb`, 17,797,244 bytes,
SHA256 `d923309056db5708ce296e1486c71273450804675fa3574b26d2f9b37e52d115`.
The existing author helper now uses this exact file without renaming it.
No materials, skeletons, animations or geometry are committed.

Run `python -B Tests/Wildlife/BeaverMotion.py .` outside Unreal. The
`binding` and `digest` values from that module are the two arguments for
BeaverImport.author during a separately admitted private review. No UE pass.
Local glTF +Z faces forward. Conversion to UE puts the midline near +Y.
The pelvis-to-chest alignment yields -88.025 degrees because the hips
are slightly off centre. Check against the paired feet before committing
an offset. Front markers are frontToe.L and frontToe.R. Rear markers
are rearToe.L and rearToe.R. Use hips, chest and head, not the jaw.
The six paddle landmarks in order are tail_01, tail1, tail2, tail4,
tail_05 and tail_06. Do not infer the chain from lexical order.

## Land animation

The exact source passed the bind and independent toe articulation checks.
The two gaits still need correction. At the stored keys, in centimetres:

| Clip | Keys | First to last toe delta FL / FR / RL / RR | Paddle end joint height | Lowest sampled rear skin L / R |
|---|---:|---|---|---|
| walk | 17 | 0 / 0 / 0 / 0 | 41.88 to 51.69 | -1.80 / -2.20 |
| run | 10 | 5.52 / 3.76 / 7.30 / 2.31 | 48.57 to 60.15 | -1.57 / +1.43 |

Every 257th vertex was sampled, 917 probes total. Kept 193 weighted
primarily to the paddle and 29 to foot or toe bones. The maximum weight
sum discrepancy was 0.000182 or less before local normalization. With
inverse bind matrices the retained markers reproduce the rest mesh
within 0.000005 cm. This sparse test can demonstrate a crossing of
model Z zero. It cannot certify full sole clearance or actual contact
with a particular slope. The joint at the paddle end is well above
its 15.54 cm bind height in both moving clips. Review the skin before
assuming this is a natural carry. A closed gait loop alone is insufficient.

Keep the source for rig evaluation. Rework the running seam, lower the
paddle and plant individual paws against approved ground. Require a separate
swim and bank set before a playable trial. No habitat, collision,
movement authority or save data changes.
