"""Exact source row-major height transfer candidate. No engine, no original writes."""
import argparse,hashlib,json
from pathlib import Path
from PIL import Image
import numpy as np
RAW_SHA="97a110abde191c2cf1dd30cf93c169c9e4395792568a4a7dd3757571f5a704bd"
FIELD_SHA="a07e535e8dd845f574ab24abca1cdb96e2dc53adf1dbcb282802755d4921dd72"
FIELD_SHA1="bc9dcd8268ce59af84a054e71f0a47dc63ca7735"
def prepare(source):
    assert source.resolve()==source and hashlib.sha256(source.read_bytes()).hexdigest()==RAW_SHA
    with Image.open(source) as im:assert im.mode=="I;16" and im.size==(2048,2048);b=np.asarray(im,dtype="<u2").tobytes()
    assert len(b)==8388608 and hashlib.sha256(b).hexdigest()==FIELD_SHA and hashlib.sha1(b).hexdigest()==FIELD_SHA1
    return b
def main():
    p=argparse.ArgumentParser();p.add_argument("--source",type=Path,required=True);p.add_argument("--emit-owner-reviewed",action="store_true");p.add_argument("--output",type=Path);a=p.parse_args()
    b=prepare(a.source)
    if a.emit_owner_reviewed:
        o=a.output;assert o is not None and o.resolve()==o and o.parent.is_dir() and not o.exists() and o.name=="StudioPhotographicReliefHeight16.raw"
        assert o.is_relative_to(Path(r"D:\UnwrittenLands\Tests")) and o.parent.name=="Saved" and o.parent.parent.name.startswith("WayfinderTest-Studio-Coverage-DuffBeds-PhotoRelief-")
        with o.open("xb") as f:f.write(b)
        assert hashlib.sha256(o.read_bytes()).hexdigest()==FIELD_SHA
    else:assert a.output is None
    print(json.dumps({"status":"EXACT_PHOTOGRAPHIC_HEIGHT_FIELD_SOURCE_ADMITTED","source_sha256":RAW_SHA,"field_sha256":FIELD_SHA,"field_sha1":FIELD_SHA1,"bytes":len(b),"actual_source_uint16":True,"emitted":a.emit_owner_reviewed,"native_launch":False,"release_eligible":False}))
if __name__=="__main__":main()
