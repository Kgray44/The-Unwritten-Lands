"""Reduced hoof acceptance controls. Does not generate or inspect a reduced UE mesh.

After private StagImport.author and mesh compilation, keep the unapproved draft
loaded and run Genesis.CheckCoastalLods Coastal146 (or the private tag).
Require eight STAG_SOLE passes and STAG_SOLES accepted=1. Compare both LODs
in the editor. Check for floating tips, collapsed splits and planted slip
through the complete transition. The rest witness alone cannot prove gait.
"""
import hashlib
import json
import math
import struct
import sys
from pathlib import Path


def witness(path):
    data = Path(path).read_bytes()
    assert hashlib.sha256(data).hexdigest()=='ec21cb3ecf68a2bc5879c4f7a8dc13c4109f370b0aff2bcb7ed43476b4d4060f'
    n = struct.unpack_from('<I',data,12)[0]
    doc = json.loads(data[20:20+n])
    nodes,skin = doc['nodes'],doc['skins'][0]
    def row(i,k):
        a = doc['accessors'][i]
        view = doc['bufferViews'][a['bufferView']]
        fmt = '<'+str(dict(VEC3=3,VEC4=4)[a['type']])+{5126:'f',5121:'B',5123:'H'}[a['componentType']]
        base = n+28+view.get('byteOffset',0)+a.get('byteOffset',0)
        return struct.unpack_from(fmt,data,base+k*view.get('byteStride',struct.calcsize(fmt)))
    names = ('frontToe.L','frontToe.R','rearToe.L','rearToe.R')
    expected = [(22.78343,27.43462,.42678),(-5.46902,39.57490,.27240),
                (35.92020,-73.82790,.55310),(-4.73920,-48.07367,.39871)]
    for index,toe,point in zip((115573,141752,189786,201677),names,expected):
        v = row(0,index)
        weights = {nodes[skin['joints'][k]]['name']:q for k,q in zip(row(3,index),row(4,index)) if q>0}
        assert set(weights)=={toe,toe.replace('Toe','Foot')} and abs(sum(weights.values())-1.)<1.e-6
        discrepancy = math.dist(point,(v[0]*100,v[2]*100,v[1]*100))
        assert discrepancy < 1.e-5
        print(toe, 'witness cm', point, 'toe fraction', round(weights[toe],5))


def check(text):
    import re
    lines = re.findall(r'STAG_SOLE lod=(\d+) faces=(\d+) limb=(\d+) local_vertices=(\d+) nearest_cm=([0-9.]+) pass=(\d+)', text)
    if len(lines)!=8 or re.findall(r'STAG_SOLES accepted=(\d+)',text)!=['1']:
        return False
    counts = {}
    seen = set()
    for level,faces,limb,hits,distance,ok in lines:
        lod,i,n = int(level),int(limb),int(faces)
        if lod not in (0,1) or i not in range(4) or (lod,i) in seen or int(hits)<3 or ok!='1':
            return False
        seen.add((lod,i))
        if not 0<=float(distance)<=1+lod or not 0<n<=(12000 if lod else 50000):
            return False
        if counts.setdefault(lod,n)!=n:
            return False
    return counts[0]>counts[1]


if __name__=='__main__':
    witness(sys.argv[1])
    sample = ''.join(f'STAG_SOLE lod={lod} faces={n} limb={i} local_vertices=4 nearest_cm=0.85 pass=1\n'
                     for lod,n in enumerate((46000,10500)) for i in range(4))+'STAG_SOLES accepted=1'
    assert check(sample)
    for a,b in [('0.85','1.05'),('local_vertices=4','local_vertices=2'),('10500','13000'),
                ('limb=0','limb=1'),('pass=1','pass=0'),('accepted=1','accepted=0'),('46000','46001')]:
        assert not check(sample.replace(a,b,1))
    assert not check(sample+sample)
    print('control log accepted, eight invalid logs rejected')
    if len(sys.argv)>2:
        assert check(Path(sys.argv[2]).read_text(encoding='utf-8-sig',errors='replace'))
        print('native log met the static sole criteria')
