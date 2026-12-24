"""Exact, private instance-material usage diagnostic; not a packaged art release."""
from pathlib import Path
import json,re
PINS=Path(__file__).with_name('InstancedMaterialPins.json')
PRIOR='002a28766da8cb875a6144054f5359fd85c38e5b30142c769339f4514925e11e'
PRIOR_MATERIALS={
 'Content/Megaplant_Library/Tree_Norway_Spruce/Materials/MI_Norway_Spruce_Bark_01.uasset':'29158c856a4792d4385d2de237972fb57bdf99c74788a252d8c7a731f4391d87',
 'Content/Megaplant_Library/Tree_Norway_Spruce/Materials/MI_Norway_Spruce_Decorations_01.uasset':'b6219fc5c30798b5cfda1200c9d17ce0dd7fa75088733ea2a0b1c3b9715d171d',
 'Content/Megaplant_Library/Tree_Norway_Spruce/Materials/MI_Norway_Spruce_Foliage_01.uasset':'f45c127ca1c8a43e523868f36034bac0a62528e5bec661f56876758dc561e4e2',
 'Content/Megaplant_Library/Tree_European_Aspen/Materials/MI_European_Aspen_Bark_01.uasset':'8c2163c9bf57f407ca1e09b3b4230963b8c120db947a59e66cb2cc5c40a86fb9',
 'Content/Megaplant_Library/Tree_European_Aspen/Materials/MI_European_Aspen_Foliage_01.uasset':'5aa7f4b43db85d77c3374e001db95e2a802d37fda8bfd370040a8c5fadd50249'}
def valid_sha(v):return isinstance(v,str) and re.fullmatch('[0-9a-f]{64}',v) is not None
def validate(raw,rows,receipt_sha,*,pins=None):
    witness=raw.get('native_instanced_material_trial')
    if witness is None:return False
    if pins is None:pins=json.loads(PINS.read_text(encoding='utf8'))
    assert witness==pins['witness'] and receipt_sha==pins['receipt_sha256']
    assert witness['before_receipt_sha256']==PRIOR and witness['fresh_verified'] is True and witness['fresh_usage_and_parameter_signatures'] is True and witness['usage']=='InstancedSkinnedMesh' and valid_sha(witness['author_sha256'])
    proofs=pins['rows'];assert len(proofs)==5 and {p['package'] for p in proofs}==set(PRIOR_MATERIALS)
    actual={r['package']:r for r in rows};assert len(actual)==501
    for p in proofs:
        assert p['old_sha256']==PRIOR_MATERIALS[p['package']] and valid_sha(p['new_sha256']) and p['new_sha256']!=p['old_sha256'] and actual[p['package']]['sha256']==p['new_sha256']
        assert type(p['before_usage']) is bool and type(p['before_override']) is bool and not (p['before_usage'] and p['before_override']) and p['after_usage'] is True and p['after_override'] is True and p['before']==p['after'] and {'parent','scalar_parameter_values','vector_parameter_values','texture_parameter_values','other_usage'}<=set(p['before']) and len(p['before']['other_usage'])>=10
    return True
