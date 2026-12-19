"""V08 offline replay against V6 c0397d1a and precise MixedWooda72f canopy.

Invoke with the V6 CSV directory followed by the V3 raster directory.
All event IDs are proposals. No actual placement, render or live water.
"""
from argparse import ArgumentParser
import csv
from hashlib import sha256
from pathlib import Path

import numpy as np
from FloorShade import TRIALS
from ForestFloorScale import CONTROLS, MIXED, dry, field, load, u
from Margins import evaluate
from WoodContactScale import W, impact

PINS = (
    (0x54530107,16,"dac68deb4bad16ab5a3a64bec1cd1e4b2dead77abe727e1c4383f712691e48c9"),
    (0x54530110,8,"a33919767a388e7b0fe66c39cefa8626057a9af5af9ef242c4727f789de4267b"),
    (0x54530116,11,"fe7862fbfae3829fa1276be769626c4e4d540506668edf033e5e9f1f06ac7f3b"),
)


def contacts(path,pin,key):
    assert sha256(path.read_bytes()).hexdigest()==pin
    grants,points = {},[]
    with path.open(encoding="utf-8",newline="") as f:
        reader = csv.reader(f)
        assert next(reader)==["Event","Form","Station","X","Y","Z","RadiusM","ClearanceM","Decay"]
        for e,form,k,x,y,z,r,c,d in reader:
            assert grants.setdefault(int(e),int(form))==int(form)
            points.append(W.Support(key,int(e),int(k),float(x),float(y),float(z),float(r),float(d),float(c),True))
    return grants,sorted(points,key=lambda p:(p.event,p.ordinal))


def survey(archive,forest):
    for case,digest,trial,ref in zip(CONTROLS,MIXED,TRIALS,PINS):
        name,_,grid,_,pin = case
        terrain,_,snapshot,_ = trial
        producer,expected,csv_pin = ref
        g = load(grid,pin,(257,257,12),"<f4")
        raster = load(forest/(name+"MixedCanopy.rgba"),digest,(513,513,4),np.uint8)
        # Fingerprints stand in for world and grant token only in this test.
        key = W.Ticket(int(pin[:32],16),producer,int(terrain,16),int(snapshot,16),8,1,int(csv_pin[:16],16))
        certified,points = contacts(archive/(name+"-Keel.csv"),csv_pin,key)
        assert len(points)==11*expected and len(certified)==expected
        sheet = W.pack(key,points,certified=certified)
        assert W.pack(key,reversed(points),certified=certified)==sheet
        peak = max(sheet.pixels[2:4*W.DATA*W.SIZE:4])
        assert peak<=W.MAX_BIN
        rows = np.array([(p.x,p.y,p.floor_z,p.clearance) for p in points]).reshape(-1,11,4)
        first,axis = rows[:,:1,:2],rows[:,10:,:2]-rows[:,:1,:2]
        # 2.5 cm intervals along all 5 m beds, including the 11 actual samples.
        xy = (first+axis*np.linspace(0.,1.,201)[None,:,None]).reshape(-1,2)
        layer,stone,_,mask,site,c = evaluate(g,raster,xy,substrate=True)
        z = site[:,0]
        assert abs(z.reshape(-1,201)[:,::20]-rows[:,:,2]).max()<.00001
        assert site[:,1].min()>26.
        kept = np.array([min(W.query(sheet,key,x,y),key=lambda p:(x-p[0])**2+(y-p[1])**2)
                         for x,y in xy])
        xy_err = np.linalg.norm(xy-kept[:,:2],axis=1).max()
        z_err = np.abs(kept[:,2]-z).max()
        assert xy_err<.00018 and z_err<.002
        # Use actual split-plane height on both sides. Test pressure separately
        # from the broader decomposed bark fringe and from substrate eligibility.
        transverse = np.stack((-axis[:,:,1],axis[:,:,0]),axis=2)
        transverse /= np.linalg.norm(transverse,axis=2,keepdims=True)
        full = []
        for offset in (-.036,-.018,0.,.018,.036):
            q = xy+np.repeat(transverse[:,0,:]*offset,201,axis=0)
            h = field(q,g)[:,0]
            hits = np.array([impact(sheet,x,y,t,key=key)[2] for (x,y),t in zip(q,h)])
            full.append(int(sum(hits>.99)))
            if abs(offset)>.035:
                assert not hits.any()
            else:
                assert hits.reshape(-1,201)[:,1:-1].min()>.99
        room = layer*dry(z,c[:,3],stone,u(.52,.86,site[:,5]),0.,mask)
        per_log = room.reshape(-1,201).mean(axis=1)
        withheld = np.flatnonzero(per_log<.01)
        print(name,"events, references, peak cell, upper read count",expected,sheet.count,peak,1+4*peak,
              "max XY and Z error mm",np.round(np.array([xy_err,z_err])*1000.,4),
              "pressure samples by offset",full,"protected samples",sum(room==0.))
        for k in withheld:
            centre = 201*k+100
            print("low floor eligibility",points[11*k].event,np.round(xy[centre],2),
                  "height, stone, response",np.round([z[centre],stone[centre],per_log[k]],5))
        assert (per_log>.5).any()
        # Supply a repeatable V08 inspection point, without assigning a live pose.
        k = np.flatnonzero(per_log>.5)[0]
        print("V08 candidate",points[11*k].event,certified[points[11*k].event],
              "centre XYZ m",np.round(rows[k,5,:3],3))


if __name__=="__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("archive",type=Path)
    parser.add_argument("forest",type=Path)
    args = parser.parse_args()
    survey(args.archive,args.forest)
