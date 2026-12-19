"""Registered Massif vs Mulch shots, followed by separate terrain-only tests."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import re
import numpy as np

import ColluviumScale as C
import MassifScale as S
from Evidence import PAGE
from Tools.Verdant.Aesthetica import LaminaField as L

REGIONS = (
    ((746,278,816,330),(820,249,935,306),(965,184,1123,255),(1125,132,1265,216)),
    ((245,57,389,170),(196,276,334,358),(397,121,512,178)),
)
PAIRS = (("RockB","RockC"),("CuestaA","CuestaB"))


def capture(root,job,digest,trial):
    material = "Massif" if trial else "Mulch"
    log = (root/"Evidence"/("118-WildwoodWalk"+job+".log")).read_text(errors="replace")
    assert ("WILDWOOD_MASSIF bound=1 material=MI_Massif" in log)==trial
    shots = C.photos(root,job,digest,material)
    poses = re.findall(r"RIDGE_EYE detached=\d xyz=([\d.,-]+) direction=([\d.,-]+) fov=([\d.]+) "
                       r"sun=24.000,132.000,8.000 cloud=-0.200 rain=0.000",log)
    assert len(poses)==4
    signature = [poses]
    for pattern,count in ((r"VALLEY_READY recipe=8 available=1 producer=\w+ digest=\w+",1),
                          (r"VALLEY_MESH points=\d+ faces=\d+ fields=1 sampled=\d+ stream=\d+ rate=[\d.]+",1),
                          (r"WILDWOOD_FOREST digest=\w+ trees=\d+ bodies=\d+ outside=\d+ groups=\d+ ids=\w+",1),
                          (r"WILDWOOD_LITTER building=1 digest=\w+ snapshot=\w+",1),
                          (r"WILDWOOD_SCARPS accepted=\d+ visible=\d+ omitted=\d+ groups=\d+",1),
                          (r"REGION_EYE digest=.*",12)):
        entries = re.findall(pattern,log)
        assert len(entries)==count,(job,pattern,len(entries))
        signature.append(entries)
    return shots,signature


def evidence(root,k):
    left,right = PAIRS[k]
    digest = S.WORLD[k+1][0]
    a,x = capture(root,left,digest,False)
    b,y = capture(root,right,digest,True)
    assert x==y
    return a,b,x[0]


def tracks(dark):
    # At a pixel require five dark observations along one of nine nearly
    # downward directions spanning 20 rows. Count each centre once.
    hit = np.zeros_like(dark)
    for dx in range(-4,5):
        good = dark.copy()
        for step in (-2,-1,1,2):
            good &= np.roll(dark,(step*5,step*dx),(0,1))
        hit |= good
    return hit[10:-10,8:-8]


def summary(patches,threshold):
    samples = np.concatenate([d.ravel() for d in patches])
    traces = np.concatenate([tracks(d<threshold).ravel() for d in patches])
    return np.array([np.percentile(samples,2),np.median(samples),100.*(samples<threshold).mean(),
                     100.*traces.mean()])


def image_review(a,b):
    for shot in (9,10,11,32,33):
        ratio = (b[shot]@S.Y+4.)/(a[shot]@S.Y+4.)
        windows = [ratio[t:h,l:w] for l,t,w,h in REGIONS[int(shot>11)]]
        print(shot,"p02 median %dark %tracks",np.round(summary(windows,.75),3))
    # Separate from the wall. Check the near path for unrelated changes.
    delta = np.concatenate([abs(a[i][555:690,440:800]@S.Y-b[i][555:690,440:800]@S.Y).ravel()
                            for i in (9,10,11)])
    print("path |luma delta| p50 p95 p99",np.round(np.percentile(delta,[50,95,99]),2))


def geometry(grid,pose,box):
    # RidgeEye logs one tick before each walking capture. Its measured eye
    # and sun are better controls than a nominal pawn-height reconstruction.
    position,angles,fov = pose
    xyz = np.fromstring(position,sep=",")*.01
    pitch,yaw = np.deg2rad(np.fromstring(angles,sep=","))
    f = np.array([np.cos(pitch)*np.cos(yaw),np.cos(pitch)*np.sin(yaw),np.sin(pitch)])
    right = np.array([-np.sin(yaw),np.cos(yaw),0.])*np.tan(np.deg2rad(.5*float(fov)))/640.
    down = np.cross(right,f)
    l,t,r,b = box
    y,x = np.mgrid[t:b,l:r].reshape(2,-1)
    rays = f+(x[:,None]-639.5)*right+(y[:,None]-359.5)*down
    return S.intersect(grid,xyz,rays,(right,down))[:3]


def study(data,grid,swale):
    a,b,poses = data
    for i,shot in enumerate((9,10,11,32)):
        boxes = REGIONS[int(shot==32)]
        p,n,jac = [np.concatenate(x) for x in zip(*(geometry(grid,poses[i],box) for box in boxes))]
        masks = S.mask(grid,p,n,jac,swale)
        reg = [np.s_[t:d,l:r] for l,t,r,d in boxes]
        measured = np.concatenate([np.log((b[shot][k]@S.Y+4.)/(a[shot][k]@S.Y+4.)).ravel() for k in reg])
        yield shot,boxes,p,n,jac,masks,measured


def diffuse(normals,alt=24.,yaw=132.,strength=8./1.3):
    el,az = np.deg2rad([alt,yaw])
    sun = np.array([-np.cos(el)*np.cos(az),-np.cos(el)*np.sin(az),np.sin(el)])
    return 1.+strength*np.maximum(0.,normals@sun)


def windows(boxes,array):
    cursor = 0
    parts = []
    for l,t,r,b in boxes:
        count = (b-t)*(r-l)
        parts.append(array[cursor:cursor+count].reshape(b-t,r-l))
        cursor += count
    assert cursor==len(array)
    return parts


def ridges(image,threshold):
    # Sample lines spanning 20 rows or columns. Require a dark core with
    # bilateral lighter shoulders. Four of five points must agree. Track
    # both steep and shallow tangents to catch a rotated artifact too.
    strengths = []
    for swap in (False,True):
        data = image.T if swap else image
        best = np.zeros_like(data,dtype=bool)
        for dx in range(-4,5):
            along = np.array([5,dx])
            across = np.array([-dx,5])
            valleys = np.minimum(np.roll(data,across,(0,1)),np.roll(data,-across,(0,1)))
            score = data/valleys
            core = score[5:-5,5:-5]
            cut = np.percentile(core,5) if threshold is None else threshold
            dark = score<min(1.,cut)
            votes = sum(np.roll(dark,along*j,(0,1)).astype(np.uint8) for j in (-2,-1,0,1,2))
            best |= (votes>=4)&dark
        strengths.append(best.T if swap else best)
    return np.stack(strengths)[:,15:-15,15:-15].reshape(2,-1)


def bilateral(boxes,signal,threshold):
    marks = np.concatenate([ridges(a,threshold) for a in windows(boxes,signal)],axis=1)
    return 100.*marks.mean(1)


def compare(row,maps,mix,relief,directions=False):
    shot,boxes,p,n,jac,masks,measured = row
    old,new,a,b,ao,angle,read,*_ = S.response(p,n,jac,maps,masks,mix=mix,relief=relief)
    # Diffuse response only. Same source rock, fill and original normals.
    # Occlusion affects the fill component. No colour or exposure fit.
    signal = new/old*(diffuse(b)+(ao-1.))/diffuse(a)
    assert np.isfinite(signal).all() and signal.min()>0.
    assert np.all(signal[read==0]==1.) and np.all(new[read==0]==old[read==0])
    assert np.array_equal(a[read==0],b[read==0])
    parts = windows(boxes,signal)
    probe = summary(parts,.60)
    assoc = np.corrcoef(np.log(signal),measured)[0,1]
    tilt = np.percentile(angle,95)
    # Signed changes under two other lighting profiles. Preserve colour
    # variation independently of the amount of normal perturbation.
    tails,lighting = [],[signal]
    for key in (9./1.15,2./1.35):
        ratio = new/old*(diffuse(b,61.,157.,key)+(ao-1.))/diffuse(a,61.,157.,key)
        tails.append(np.percentile(ratio,2))
        lighting.append(ratio)
    if directions:
        # Per-direction fifth percentile makes repeated faint strokes
        # comparable even after reducing the whole material's intensity.
        return np.concatenate([bilateral(boxes,y,cut) for cut in (.80,None) for y in lighting])
    return np.r_[probe,assoc,tilt,np.std(np.log(new/old)),tails]


def section_maps():
    info = json.loads(Path(L.__file__).with_name("Lamina.json").read_text())
    for file in (Path(L.__file__),Path(L.Bake.__file__),Path(L.M.__file__)):
        assert sha256(file.read_bytes().replace(b"\r",b"")).hexdigest()==info["sources"][file.name]
    file = L.Bake.DEST/"Lamina"/L.NAME
    assert sha256(file.read_bytes()).hexdigest()==info["sha256"]
    levels = S.pyramid(file,1024)
    h,tone = L.section(L.Bake.Tile(L.SEED))
    assert np.array_equal(L.M.pack(h,tone),np.rint(levels[0]*255))
    for axis in (0,1):
        delta = abs(h-np.roll(h,1,axis))
        assert np.percentile(np.take(delta,0,axis=axis),99)<np.percentile(delta,99.99)
    for name,mapset in (("Massif",S.pyramid(S.Bake.DEST/"Massif"/L.M.NAME,1024)),("Lamina",levels)):
        z = mapset[0]
        x,y = abs(z[:,:,0]*2.-1.),abs(z[:,:,1]*2.-1.)
        stain = S.u(.11,.60,x)*(1.-S.u(.18,.53,y))
        print(name,"source flank fraction >.5",round(float((stain>.5).mean()),5))
        if name=="Lamina":
            assert (stain>.5).mean()<.005
    return levels


def verify_sampling(row,layers):
    _,_,p,n,jac,masks,_ = row
    for mip in (0,3,5):
        old,new,a,b,ao,angle,*_ = S.response(p,n,jac,layers,masks,minimum=mip)
        assert np.isfinite(angle).all() and np.max(angle)<20.
        if mip==5:
            assert np.array_equal(old,new) and np.array_equal(a,b) and np.all(ao==1.)


def review(root,directions=False):
    swale = [x-.5 for x in S.pyramid(S.Bake.DEST/"Swale/T_Swale_Field.tga",512)]
    base = (S.pyramid(S.Bake.DEST/"Escarpment/T_Fissure_Field.tga",1024),
            S.pyramid(S.Bake.DEST/"Fracture/T_Fracture_Field.tga",2048))
    old = (*base,S.pyramid(S.Bake.DEST/"Massif"/S.M.NAME,1024))
    refit = (*base,section_maps())
    for k,(digest,_,file,key) in enumerate(S.WORLD[1:]):
        grid = S.load(file,key,(257,257,12),"<f4").astype(float)
        print(digest,PAIRS[k])
        data = evidence(root,k)
        if not directions:
            image_review(*data[:2])
        # 32/33 share a camera. Sample it once and measure both PNGs above.
        if directions:
            print("Steep/shallow % pairs. Observed .88 and p05, modeled .80 and p05 for logged, noon, cloud")
        else:
            print("Model p02, median, %<.60, %tracks, correlation to original change,",
                  "p95 normal degrees, SD log albedo ratio, noon and cloud p02")
        for row in study(data,grid,swale):
            original = compare(row,old,1.,1.,directions)
            subdued = compare(row,old,.28,.75,directions)
            lamina = compare(row,refit,1.,1.,directions)
            if directions:
                print(row[0],"observed",np.round([bilateral(row[1],np.exp(row[-1]),t) for t in (.88,None)],3))
            for name,values in (("Massif",original),("Subdued",subdued),("Lamina",lamina)):
                print(row[0],name," ".join(f"{v:.4f}" for v in values))
            if directions:
                assert np.isfinite(lamina).all()
                assert lamina[:6].max()<original[:6].max()
                continue
            # These thresholds refer to the relative diffuse proxy. The
            # displayed screenshots above cannot certify either candidate.
            assert original[4]>.30 and np.isfinite(lamina).all()
            assert subdued[2]<original[2] and lamina[2]<original[2]
            assert lamina[3]<original[3] and .90<lamina[1]<1.08
            assert lamina[6]>subdued[6] and lamina[5]<7.
            if row[0]==11:
                verify_sampling(row,refit)
    return True


def viewer(root):
    stations = []
    for k,names in enumerate(PAIRS):
        evidence(root,k)
        for walk,shots in ((True,(9,10,11)),(False,(32,33))):
            frames = []
            for shot in shots:
                photos = [(root/"Tests"/("BookRoute-118-WildwoodWalk"+job)/"Saved/Screenshots/WindowsEditor"/
                           f"ScreenShot{shot:05d}.png").resolve().as_uri() for job in names]
                frames.append([*photos,f"Shot {shot}"])
            stations.append(dict(label=("Aretes" if k==0 else "Cuesta")+(" approach" if walk else " Divide"),
                                 tags=["Mulch · "+names[0],"Massif · "+names[1]],walk=walk,frames=frames,
                                 source="0080b3d3 / 22c8600d · matching light, terrain and forest per pair",
                                 note=("Follow the black strokes on the right cliff through three walking samples."
                                       if walk else "Look for long parallel lines above the stream in two still holds.")+
                                      " These captures show the original Massif trial. Both corrections remain offline."))
    page = PAGE.replace("STATIONS",json.dumps(stations,ensure_ascii=True).replace("<","\\u003c"))
    page = page.replace("Matched gameplay","Cliff material comparison").replace("station.walk?6:0","station.walk?1:0")
    path = Path(__file__).parent/"Generated/Review/Massif.html"
    path.parent.mkdir(parents=True,exist_ok=True)
    if not path.exists() or path.read_text(encoding="utf-8")!=page:
        with path.open("x",encoding="utf-8",newline="\n") as out:
            out.write(page)
    print(path)


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root",type=Path,help="Managed root with Tests and Evidence")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--viewer",action="store_true",help="Link original gameplay PNGs only")
    mode.add_argument("--directions",action="store_true",help="Test steep and shallow sustained contrast")
    args = parser.parse_args()
    viewer(args.root) if args.viewer else review(args.root,args.directions)
