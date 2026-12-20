"""Verify a completed private BeaverViews session, including the exported frames."""
from pathlib import Path
import hashlib
import re
import struct
import zlib
import sys

from BeaverReach import roles,coat,pin


def review(log,folder):
    text=Path(log).read_text(errors='replace')
    assert 'Engine exit requested' in text and '-BeaverSide' in text
    assert not re.search(r'Fatal error|Log\w+: Error:|Traceback \(most recent call last\)',text)
    sources=re.findall(r'BEAVER_SOURCE sha256=([a-f0-9]+)',text)
    if '-BeaverCoat' in text:
        assert sources==[coat]
    else:
        # The initial comparison predates BEAVER_SOURCE.
        assert sources==[pin] or (not sources and 'BeaverReach-158.glb' in text)
    for marker in ('BEAVER_DRAFT clips=4 keys=244 gameplay=0 saved=0',
                   'BEAVER_RIG joints=44 ','BEAVER_VIEWS complete=60 world=0'):
        assert text.count(marker)==1,marker
    rows=re.findall(r'BEAVER_REACH role=(\w+) mode=([^\n]+?) keys=(\d+) bound_cm=([\d.]+)',text)
    expected={(name,mode) for name in roles for mode in ('SOURCE','COMPRESSED')}
    assert len(rows)==len(expected)
    for name,mode,n,bound in rows:
        tag,=[m for m in ('SOURCE','COMPRESSED') if m in mode]
        expected.remove((name,tag))
        assert int(n)==roles[name] and 0<=float(bound)<=.25
    assert not expected
    frames=set()
    padding=[]
    for name,depth,stride in (('PaddleShoal',34.,1),('PaddleSurface',37.,4)):
        marker=f'BEAVER_SIDE role={name} frames={48//stride} depth_cm={depth} pitch_deg=6'
        assert text.count(marker)==1
        for i in range(0,48,stride):
            raw=(Path(folder)/f'{name}-{i:02}.png').read_bytes()
            assert raw[:8]==b'\x89PNG\r\n\x1a\n' and struct.unpack_from('>II',raw,16)==(1280,720)
            # ExportRenderTarget can leave capacity bytes after IEND.
            # Validate through the final PNG chunk. Never share raw buffers.
            pos=8
            while True:
                count,kind=struct.unpack_from('>I4s',raw,pos)
                end=pos+8+count
                assert zlib.crc32(raw[pos+4:end])==struct.unpack_from('>I',raw,end)[0]
                pos=end+4
                if kind==b'IEND':
                    assert count==0
                    break
            padding.append(len(raw)-pos)
            frames.add(hashlib.sha256(raw[:pos]).digest())
    assert len(frames)==60
    print('trailing bytes excluded',max(padding))
    print('private swim review',len(frames),'distinct frames, worst joint bound cm',max(float(x[3]) for x in rows))


if __name__=='__main__':
    if not __debug__:
        raise SystemExit('Assertions required')
    review(*sys.argv[1:])
