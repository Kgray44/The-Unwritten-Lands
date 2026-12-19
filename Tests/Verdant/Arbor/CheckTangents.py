"""Replay birch terminal cap tangent splits on the actual float32 buffers."""
import subprocess

import numpy as np
from CheckNeedle import ROOT, Verify
import Birch


def check():
    for name in Birch.HABITS:
        for lod in range(4):
            m=Birch.model(name,lod)
            points=np.column_stack([m.points,m.normals,m.uv]).astype("<f4")
            indices=np.array(m.faces,dtype="<i4")
            data=np.array([len(points),indices.size],dtype="<i4").tobytes()
            data+=points.tobytes()+indices.tobytes()
            lines=subprocess.check_output([ROOT/"Saved/ArborSeats/tangents.exe"],input=data).decode().splitlines()
            cap=name if not lod else None
            actual=dict(tuple(map(int,line.split())) for line in lines[:-1])
            expected={i:n for i,(_,n) in Verify.BIRCH_CAPS.get(cap,{}).items()}
            if actual!=expected or lines[-1]!=f"count {Verify.render_vertices(m,cap)}":
                raise ValueError((name,lod,lines,expected))
            print(name,lod,lines[-1],"split vertices",actual)


if __name__=="__main__":
    check()
