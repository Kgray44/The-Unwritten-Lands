import importlib.util
from pathlib import Path
p=Path(__file__).resolve().parents[2]/"Tools"/"StudioBermudaSharedSeatAtlas.py"
s=importlib.util.spec_from_file_location("atlas",p);m=importlib.util.module_from_spec(s);s.loader.exec_module(m)
for i in range(m.WIDTH):
    u=(i+.5)/m.WIDTH
    assert m.decode(u,23,16000000,(13.5,1,i+1,16000000))==(13.5,1)
    assert m.decode(u,23,16000000,(13.5,1,i+1,15999999))==(0,0)
    assert m.decode(u,23,16000000,(13.5,0,i+1,16000000))==(0,0)
    assert m.decode(u,23,16000000,(13.5,1,i+2,16000000))==(0,0)
assert m.decode(.5/m.WIDTH,24,1,(0,1,1,1))==(0,0)
assert m.decode(.5/m.WIDTH,0,1,(35.001,1,1,1))==(0,0)
assert m.decode(float("nan"),0,1,(0,1,1,1))==(0,0)
assert "SeatAtlas.Load" in m.HLSL and "seat.w!=Generation" in m.HLSL
print("PASS source-only atlas decode 4096 ordinal and stale-generation cases; no GPU/native acceptance")
