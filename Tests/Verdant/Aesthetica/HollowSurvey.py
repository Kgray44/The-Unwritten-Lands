"""Offline A31 clearance and A33 material study. No live V08 grants.

Arguments are the Relics Build directory and Biosphere Sweep2e74 directory.
Use only the two fixture IDs and snapshots. The earlier contact survey
remains a separate regression. Never use either dataset for placement.
"""
from argparse import ArgumentParser
from hashlib import sha256
from itertools import product
from pathlib import Path
import csv

import numpy as np
from CatchmentScale import ground,soil
from FloorShade import shelter
from KeelSurvey import CONTROLS,MIXED,PINS,TRIALS,W,contacts,dry,evaluate,field,impact,load,u

# Review.csv and V3 MixedEdge or MixedSweep at a7dc1a18. Full refers only
# to the offline vertical screen against the then-current mixed population.
PAIRS = (
    (0,"Edge",9537249463988583464,
     "c7806e4c7777207468bfe92264d229a40b568a8f2f425f2c12a551a7db721eb3",
     "156fd099173eea43a14003b03966a9aaa2e5240a44f9cf4bc55becd93e83160c"),
    (2,"Sweep",14826294886281707542,
     "26f870316013e08c7b5864e0f3ad54d0438fd2e695dc1a8461ccf8aa96c9b394",
     "8efc20122d2031efd43af9b871296a903e8aafb3706a1af50e834085854658b9"),
)

# Arbor 9e51fcfc Blowdown.h, rigid all-LOD Hollow bands, metres.
HOLLOW = ((-.08,.70,-.27,.27,-.03,.54),(.70,1.70,-.31,.47,-.03,.71),
          (1.70,2.75,-.28,.35,-.03,.64),(2.75,3.65,-.32,.27,-.03,.65),
          (3.65,4.55,-.26,.22,-.03,.71),(4.55,6.10,-.30,.22,-.03,.54))


def plan(g,points):
    lines = np.array([[p.x,p.y,p.floor_z+p.clearance] for p in points])
    forward = (lines[-1]-lines[0])/5.
    start = lines[0]-.5*forward
    # Rebuild Relics::Tangent on the actual triangular plane at the butt.
    height = np.rint(g[:,:,:1].astype(float)*100.)*.01
    def at(q):
        return field(np.atleast_2d(q),height)[:,0]
    def normal(q):
        east,north = (float((at(q+d)-at(q-d))[0])/.01 for d in np.eye(2)*.005)
        n = np.array([-east,-north,1.])
        return n/np.linalg.norm(n)
    up = normal(start[:2])
    origin = start+.03*up
    assert np.linalg.norm(normal(origin[:2])-up)<1.e-6
    assert abs(forward@up)<1.e-6 and abs(at(origin[:2])[0]-origin[2])<1.e-5
    side = np.cross(up,forward)
    lateral = np.array([-forward[1],forward[0]])/np.linalg.norm(forward[:2])
    basis = np.column_stack((forward[:2],lateral))
    # Cell centres over a five-metre run, 25 mm along by 10 mm across.
    x,y = np.mgrid[.5125:5.5:.025,-.395:.40:.01].reshape(2,-1)
    xy = start[:2]+np.column_stack((x,y))@basis.T
    covered = np.zeros(len(x),dtype=bool)
    for band in HOLLOW:
        corners = np.array(list(product(band[:2],band[2:4],band[4:])))
        offsets = corners@np.stack((forward,side,up))+.03*up
        proj = offsets[:,:2]@np.linalg.inv(basis).T
        lo,hi = proj.min(axis=0),proj.max(axis=0)
        covered |= (x>=lo[0])&(x<=hi[0])&(y>=lo[1])&(y<=hi[1])
    # Reproduce the smoothed frame used by Island.cpp. Independent raw
    # triangle heights govern contact. Avoid treating a log's tangent as
    # the receiving ground normal at oblique crossings.
    dy,dx = np.gradient(height[:,:,0],4.)
    frames = np.stack((-dx,-dy,np.ones_like(dx)),axis=2)
    frames /= np.linalg.norm(frames,axis=2,keepdims=True)
    n = field(xy,frames)
    n /= np.linalg.norm(n,axis=1,keepdims=True)
    return xy,at(xy),n,covered,abs(np.linalg.det(basis))*.025*.01


def review(archive,screen):
    assert "clamp(.74+.30*ffScatter+.16*ffHollow,.40,.96)" in W.CONTACT
    assert "fwData.z==10. ? .39" in W.CONTACT
    for ix,kind,event,pin,proof in PAIRS:
        name,_,grid,_,survey = CONTROLS[ix]
        terrain,signature,snapshot,_ = TRIALS[ix]
        g = load(grid,survey,(257,257,12),"<f4")
        raster = load(screen/(name+"MixedCanopy.rgba"),MIXED[ix],(513,513,4),np.uint8)
        log = (screen/"BeltFloor.txt").read_text()
        part = log.split(name+"Mixed slope\n",1)[1].split("Mixed slope\n",1)[0]
        assert "world="+terrain in part and "id="+signature in part and "snapshot="+snapshot in part
        report = screen/(name+"Mixed"+kind+".csv")
        assert sha256(report.read_bytes()).hexdigest()==proof
        with report.open(encoding="utf-8",newline="") as src:
            rows = csv.reader(src)
            assert next(rows)==["Event","Form","Parts","Bands","Prefix","Full"]
            assert [r for r in rows if r[-1]=="1"]==[[str(event),"452","61","1","1","1"]]
        # Fixture identity substitutes for live world and rights token here only.
        key = W.Ticket(int(survey[:32],16),PINS[ix][0],int(terrain,16),int(snapshot,16),8,1,int(proof[:16],16))
        cert,points = contacts(archive/(name+"-Review.csv"),pin,key)
        assert cert=={event:452}
        sheet = W.pack(key,points,certified=cert)
        xy,z,n,covered,area = plan(g,points)
        layer,stone,_,mask,site,c = evaluate(g,raster,xy,substrate=True)
        assert site[:,1].min()>26. and abs(z-site[:,0]).max()<1.e-5
        room = layer*dry(z,c[:,3],stone,u(.52,.86,site[:,5]),0.,mask)
        touch,aged,pressure = np.array([impact(sheet,x,y,h,v,key=key)
                                        for (x,y),h,v in zip(xy,z,n)]).T
        assert not pressure[~covered].any()
        # Bracket the unknown high-frequency cavity value from 0 to 1.
        # The original near litter atlas, albedo and lighting remain outside
        # this test. A plan view beyond a band is not camera visibility.
        signals = ground(np.column_stack((xy,z)),np.full(len(z),.0035))[1]
        scatter = .33*signals[2]+.30*signals[3]+.45*signals[5]
        low = room*touch*np.clip(.74+.30*scatter,.40,.96)
        high = room*touch*np.clip(.90+.30*scatter,.40,.96)
        damp = soil(site,signals)[2]
        shade = shelter(*c.T,site[:,4])
        dew = np.clip(.67*damp+.33*c[:,2]+.13*shade,0.,1.)
        wet = .60*dew+.40*shade
        pad = np.clip(touch-pressure,0.,1.)*wet*(.38+.62*aged/np.maximum(.001,touch))
        outside = ~covered
        assert (low<=high).all() and (high<=1.).all()
        if ix==2:
            assert z.max()<4.5 and (stone==1.).all() and not high.any()
        else:
            assert low[outside].max()>.05 and room.mean()>.90
            assert .45<np.count_nonzero(outside&(low>=.05))*area<.46
            assert .51<np.count_nonzero(outside&(high>=.05))*area<.52
        print(name,event,"height range, mean support",np.round([z.min(),z.max(),room.mean()],4),
              "positive response outside bands m2, >=5% m2 lower/upper, >=10% m2 lower/upper",
              np.round([sum(outside&(high>0.))*area]+[sum(outside&(a>=q))*area
                       for q in (.05,.10) for a in (low,high)],4))
        print("all / outside integrated contribution m2, outside peak and peak moss upper bounds",
              np.round([a.sum()*area for a in (low,high,low[outside],high[outside])]+
                       [high[outside].max(),(pad*high)[outside].max()],5))


if __name__=="__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("archive",type=Path)
    parser.add_argument("screen",type=Path)
    args = parser.parse_args()
    review(args.archive,args.screen)
