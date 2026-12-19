"""Check the signed-balance diagnosis against actual producer layer depths.
The survey runs offline and writes its binary response to a pipe only.
"""
import argparse
import hashlib
from pathlib import Path
import subprocess

import numpy as np

from ColluviumScale import WORLD, corners, divide_rays, field, load, recovery


def traverse(grid,data):
    p = divide_rays(grid,np.full(3,348),np.array([530,546,562]))[0]
    site = field(p,data)
    w,d = corners(p,grid)
    mix,_ = recovery(d,w,0.)
    assert abs(site[1,0]-.5)<.004 and mix[1]>.90 and mix[0]==mix[2]==0.
    talus = site[:,1]
    fines = site[:,2]-talus
    assert .18<talus[1]<.20 and .55<fines[1]<.59
    print("Divide at x348, y530/546/562. UV3.y, talus m, fines m, potential mix")
    print(np.column_stack((site[:,0],talus,fines,mix)).round(4))


def interior(grid,data):
    # Strictly interior samples. Avoid double counting shared edges. Check
    # every dry triangle even if slope, litter or other masks hide the change.
    k = np.arange(257*257).reshape(257,257)[:-1,:-1].ravel()
    ids = np.concatenate((k[:,None]+[0,1,257],k[:,None]+[258,1,257]))
    ground = grid.reshape(-1,12)[ids,:2]
    dry = (ground>[7.,26.]).all(axis=(1,2))
    b = data.reshape(-1,3)[ids[dry]]
    deposit,talus,mobile = b.transpose(2,0,1)
    weights = [np.full(3,1./3)]
    for a in (.2,.45):
        weights.extend(np.roll([1.-2.*a,a,a],shift) for shift in range(3))
    affected = []
    for w in weights:
        mix,_ = recovery(deposit,np.broadcast_to(w,deposit.shape),0.)
        # This is the ungated coefficient, before cover, slope and canopy.
        choice = mix>.45
        t = talus[choice]@w
        total = mobile[choice]@w
        affected.append(np.column_stack((total,t,total-t)))
    depth = np.concatenate(affected)
    print(len(depth),"of",len(b)*len(weights),"samples with possible correction >.45")
    print("min, p05, median m of total, talus, fines",
          np.percentile(depth,[0.,5.,50.],axis=0).round(4))
    assert np.isfinite(depth).all() and np.min(depth)>0.
    # Half of Watershed's 12 cm reference layer. A regression check on
    # these two surveys only, never a lower bound for unsampled terrain.
    assert depth[:,0].min()>.06


def run(exe):
    raw = subprocess.check_output([str(exe.resolve())])
    assert hashlib.sha256(raw).hexdigest()=="06e2f67b568e46f413d4004d3c6130b7145c5970552c55140dc853c4492beefe"
    for (digest,_,file,key),data in zip(WORLD[1:],np.frombuffer(raw,"<f4").reshape(2,257,257,3)):
        grid = load(file,key,(257,257,12),"<f4").astype(float)
        assert np.array_equal(grid[:,:,5],data[:,:,0])
        assert (data[:,:,2]>=data[:,:,1]).all()
        print(digest)
        traverse(grid,data)
        interior(grid,data.astype(float))


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("exe",type=Path,help="MSVC /fp:precise ColluviumSurvey executable on Core 0080b3d3")
    run(parser.parse_args().exe)
