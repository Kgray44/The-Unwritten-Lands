# Surface swimming and first bank contact

Private source-only motion follow-up to [BeaverMotion](BeaverMotion.md).
The [Vermont beaver fact sheet](https://dec.vermont.gov/sites/dec/files/wsm/wetlands/docs/Beaver%20FactSheet.pdf)
describes alternating hind strokes and folded forelimbs at normal swimming
speed. [Field accelerometry of Eurasian beavers](https://journals.plos.org/plosone/article?id=10.1371/journal.pone.0136751)
also separates swimming posture from standing and walking. Treat its
behaviour categories as a comparison only. The phase, cadence, angles and
bank transition below are original animation choices. No measured biological
cadence is claimed.

Run `python -B Tests/Wildlife/BeaverPaddle.py .` where the exact primary
file exists. Read-only, no engine or asset writes. At 50 Hz the private
study supplies 49 keys of PaddleSurface and 73 of BankRecovery across
25 existing joints, leaving root and hips to the host. Local glTF XYZW.
`append_tracks(doc,binary,phase)` returns a new document plus a BIN suffix.
If admitted later, use only the original buffer's declared byte length
before appending the suffix, then repack GLB chunks and padding in a separate
trial. Keep the approved input and its five-clip importer unchanged.
The selected pair starts at the same phase. Switch at the loop seam,
or evaluate `channels` at the live phase when the bank route is verified.

* Swim holds the front toes under the chest at 18.34 cm in the model
  frame. Rear legs scull half a stroke apart. The paddle end stays near
  23.5 cm with slight yaw. This is surface swimming only.
* On approach the chest lifts while the forefeet unfold. The forefeet
  reach the neutral pose halfway through the recovery. Hind strokes
  diminish and the feet flex clear before extension. The paddle settles
  last. This ends at the actual bind stance, prior to any land gait.
* The first try produced a sampled rear pad 0.494 cm below model zero and
  1.323 cm fore-toe drift in the second half. Revised flex and lift passed
  16 phase joins including entry velocity, loop and neutral endpoints.
  Nineteen recovery times per phase gave a minimum sampled rear height
  of 0.1366 cm. Both front toe joints stay within 1e-9 cm of neutral over
  the second half at the baked phase. The in-memory suffix was 49,288
  bytes, maximum quaternion round trip error below 4e-8.

There is no water surface, ground motion, buoyancy or world contact proof
in these model-space tests. Only a sparse skin subset is checked. Require
a supported shore route, full skin and self-intersection checks, head and
nostril clearance, timed load transfer and live slope-relative paw plants
before calling this a haul-out. No dive, alert slap, turning clip, terrain
rights, spawn or gameplay activation is supplied.
