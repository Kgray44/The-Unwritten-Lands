"""Build a disposable v3 test vector from V6's complete, signed sweeps.

Usage in a NEW private output folder: python -B PreviewInputs.py Sweep2e74
Input receipts are test oracles. They cannot grant authority in a live world.
"""
import csv
from hashlib import sha256
from pathlib import Path
import struct
import sys



# Exact 2e74f668 comparison inputs. Changes to sweeps, verdicts or prior
# transforms need a separate analysis, even if totals have not changed.
FROZEN = {
    "Corrie-Sweep": "a057e90e13117d97a7d07ca65fbcbe6b68931d0c95132343d2eb8efa81a1cd35",
    "CorrieMixedEarly": "37f48284cb279796b27d240471ab9d88d1af29ffe2d304cf678b63ec93fbb012",
    "CorrieMixedSweep": "01178e55ec877b5749da167296194b37cd092b33822efa78399b25735348225f",
    "Ridge-Sweep": "c2ce44f6cb9473cf30920fb1ac2e94d51a87eed7f00f1c35ab46cc5bef147612",
    "RidgeMixedEarly": "89f213e176b208e662d453fbc554f265c0164908f4f88b7d0a624ba7ffcfce6a",
    "RidgeMixedSweep": "8efc20122d2031efd43af9b871296a903e8aafb3706a1af50e834085854658b9",
    "Wildwood-Sweep": "07de52e78d331c1b08c8a28a8a1e39a180e1537b163832b78fe23f7c65f2d1a5",
    "WildwoodMixedEarly": "16d815d6f5719f6cb5288e55c989c43eb9ced4ef9246024c5147370e6010c282",
    "WildwoodMixedSweep": "d23e963a0a3d6e4e1c2974daf63fcb2cc6e398ee87ebce02f541808afa32ed97",
}


def receipt(head, parts):
    h = 14695981039346656037
    words = list(head)
    for ordinal,values in parts:
        words.extend(ordinal)
        words.extend(struct.unpack("<5Q",struct.pack("<5d",*values)))
    for word in words:
        h = ((h ^ word)*1099511628211) & ((1 << 64)-1)
    return h


def make(folder, name, seed, producer, digest, snap, count, length, previous):
    def read(label):
        data = (folder/(name+label+".csv")).read_bytes()
        assert sha256(data).hexdigest()==FROZEN[name+label]
        return list(csv.DictReader(data.decode("ascii").splitlines()))

    prefix = {int(r["Event"]):r for r in read("MixedSweep") if int(r["Prefix"])}
    assert len(prefix)==count
    rows = []
    for r in read("-Sweep"):
        key = int(r["Event"])
        if key not in prefix:
            continue
        t = prefix[key]
        assert t["Form"]==r["Form"]
        item = key,int(t["Form"]),int(t["Parts"]),int(r["Ordinal"])
        values = tuple(float(r[k]) for k in ("X","Y","RadiusM","LowM","HighM"))
        rows.append((item,values))
    rows.sort(key=lambda r:(r[0][1]!=454,r[0][0],r[0][3]))
    assert len(rows)==length
    head = 3,seed,producer,digest,snap,count,length
    stamp = receipt(head,rows)
    with open(name+"-Claims.txt","x",encoding="ascii") as f:
        print(*head,stamp,file=f)
        for item,values in rows:
            print(*item,*(format(value,".17g") for value in values),file=f)
    old = read("MixedEarly")
    assert len(old)==previous
    with open(name+"-Control.txt","x",encoding="ascii") as f:
        for r in old:
            print(*(r[k] for k in ("Id","Form","X","Y","Z","Scale","Yaw","Crown")),file=f)
    print(name,"event envelope",format(stamp,"016x"),"parts",length)


if __name__=="__main__":
    assert __debug__ and len(sys.argv)==2
    root = Path(sys.argv[1])
    make(root,"Wildwood",204,0x54530107,0x845b1ddb,0x7a44f0a524e30890,9,477,477)
    make(root,"Corrie",232,0x54530110,0x996ef6ce,0xe42f6a24afc9ca47,4,292,379)
    make(root,"Ridge",204,0x54530116,0xcdc194a5,0xe9206c1404374d35,5,230,496)
