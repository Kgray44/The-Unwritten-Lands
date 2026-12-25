"""Predeclared visual rejection heuristics, not physical or temporal acceptance.

Apply ONLY to actual same-camera/full rendered breeze fixture using exact prior
polygons and same ROI analysis. V3 must retain visibly useful band energy while
materially reducing the held V2 ruler-straight repetition. Human visual review,
actual calm and temporal validation remain separate.
"""
from hashlib import sha256
import json
from pathlib import Path
V2_ACTUAL_SHA="89b92c246858a52268f1167ef52f68070632c244d940d08aa6a57dc07f22aecd"
def held_reference(path):
    b=Path(path).read_bytes()
    if sha256(b).hexdigest()!=V2_ACTUAL_SHA:raise ValueError("Exact actual held V2 evidence required")
    r=json.loads(b)
    assert r['actual_receipt_sha256']=='4b4f21b6b09ab1dfbec8a6d07d7cf5753c999c89c8d60c18467c181f588d47e8'
    return r
def rejection_gate(held,candidate):
    close=held['close_metrics']['BankGround_upperleft_reflections']
    old=close['V2'];base=close['Original']
    c=candidate['close_metrics']['BankGround_upperleft_reflections']['V3']
    spark=candidate['wide_metrics']['all_water']['V3']['bright_sparkle_fraction_hp_gt_0p08']
    base_spark=held['wide_metrics']['all_water']['Original']['bright_sparkle_fraction_hp_gt_0p08']
    reasons=[]
    # Retain at least half of the previously demonstrated extra medium-band energy.
    if c['band_rms']<base['band_rms']+.5*(old['band_rms']-base['band_rms']):reasons.append('lost useful visible wind band response')
    if c['direction_coherence']>.65:reasons.append('close streak directional coherence still excessive')
    peak=c['max_nonzero_local_periodicity']
    if peak is not None and peak[1]>.30:reasons.append('close periodic bands still excessive')
    if spark>base_spark+.005:reasons.append('bright highpass sparkle exceeds original +0.5 percentage points')
    return {'rejected':bool(reasons),'reasons':reasons,'visual_acceptance':False,'temporal_acceptance':False}
