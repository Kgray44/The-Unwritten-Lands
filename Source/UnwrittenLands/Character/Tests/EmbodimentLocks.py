"""Full Wren guide coverage. Supply a standalone ExplorerLocksTest executable
or a complete instrumented TurnReel log. Uses the original source mesh.
"""
from pathlib import Path
import argparse
import json
import re
import subprocess

import numpy as np

from EmbodimentJaw import Probe, displace, smooth
from EmbodimentPortrait import remove_clear_shell
from EmbodimentTresses import append_wren


def sample(points,loose,weights,nodes,radial=True):
    """The vertex expression and bilinear fetch, including the azimuth seam."""
    grid = np.array(nodes,dtype=np.float16).astype(float).reshape(14,24,3)
    x,y,z = points.T
    u = np.arctan2(y,x+.00001)*(.15915494309*24.)
    v = np.clip((17.-z)*.25,0.,6.)
    if radial:
        v += (np.minimum(np.hypot(x,y)/8.6,1.4)-v)*smooth(11.5,16.5,z)
    j,k = np.floor(u).astype(int),np.floor(v).astype(int)
    def mix(a,b,t):
        return a+(b-a)*t[:,None]
    def row(index):
        return mix(grid[index,j%24],grid[index,(j+1)%24],u-j)
    def layer(first):
        return mix(row(first+k),row(first+np.minimum(6,k+1)),v-k)
    release = loose*smooth(.01,.34,weights)
    return mix(layer(0),layer(7),release)


def check_surface_motion(cases,p,loose,w,observed):
    # Approximate packed vertex data separately. Keep zero alpha weights
    # in this check. Their release mask is zero but the base still moves.
    q = p.astype(np.float32).astype(float)
    packed = np.rint(w*255.)/255.
    motion = np.asarray([sample(q,loose,packed,field,True) for _,field in cases])
    error = np.linalg.norm(motion-observed,axis=2).max()
    excursion = np.linalg.norm(np.ptp(motion,axis=0),axis=1)
    print("8-bit alpha approximation, zero weights",np.sum(packed==0.),"peak error mm",round(10*error,4))
    assert excursion.min()>.005 and error<.02

    # Each comb stroke adds a trio of ribbons with 21 cross-sections
    # of three, two and two vertices. A moving wisp outside an immobile
    # mass, or a shared translation of all three, must not pass.
    strokes = motion[:,17112:].reshape(len(cases),32,147,3)
    for name,first,n in (("part",0,11),("fringe",11,4),("right",15,6),("left",21,6),("back",27,5)):
        group = strokes[:,first:first+n]
        relative = []
        for start,count in ((0,3),(63,2),(105,2)):
            curve = group[:,:,start:start+21*count].reshape(len(cases),n,21,count,3).mean(3)
            delta = curve[:,:,10]-.5*(curve[:,:,0]+curve[:,:,-1])
            relative.extend(np.linalg.norm(delta,axis=2).max(0))
        print(name,len(relative),"locks, middle displacement vs mean of ends, min median max mm",
              (10*np.percentile(relative,[0,50,100])).round(3))
        assert min(relative)>.005


def displaced_locks(cases,moisture,v,loose,w):
    x,y,z = v.T
    nape = 1.-smooth(-8.,2.,x)
    fringe = loose*smooth(10.4,12.6,x)*(1.-smooth(4.3,6.3,abs(y)))*(1.-smooth(8.4,10.35,z))
    flare = loose*smooth(.005,.135,w)*(1.-smooth(.5,.86,w))*smooth(7.4,9.8,abs(y))
    flare *= smooth(.5,4.,z)*(1.-smooth(11.5,15.8,z))*smooth(-5.,3.,x)
    rim = np.column_stack((x,y,np.full_like(z,.001)))
    rim /= np.linalg.norm(rim,axis=1)[:,None]
    curl = (.24+.21*np.sin(.73*x+.84*y+.27*z))*loose
    for i,nodes in cases:
        wet = moisture[i] if moisture is not None else float(i==1 or i>=110)
        cling = .76*wet
        pushed = v+sample(v,loose,w,nodes,True)
        pushed += rim*(w*(curl*(1.-cling)-cling*(.28+.43*loose)))[:,None]
        pushed[:,0] -= .8*fringe
        pushed[:,1] -= np.sign(y)*flare*.52*(.84+.16*cling)
        pushed[:,2] += fringe*(1.31-.15*cling)-w*(.45*loose+cling*.87)*(1.-.85*nape)
        yield pushed


def radial_gaps(tri,points):
    """Exact ray intersections, grouping directions for the broad phase."""
    tri = tri[np.abs(np.linalg.det(tri))>.0001]
    inv = np.linalg.inv(tri)
    # Normalised positive combinations stay in the cone about the
    # triangle's central ray. Expand by half a direction bin diagonal.
    directions = tri/np.linalg.norm(tri,axis=2)[:,:,None]
    center = directions.mean(axis=1)
    center /= np.linalg.norm(center,axis=1)[:,None]
    width = 12.
    radius = np.max(np.linalg.norm(directions-center[:,None],axis=2),axis=1)
    assert radius.max()<np.sqrt(2.)
    radius += np.sqrt(3.)/(2.*width)
    cells = np.floor(points*(width/np.linalg.norm(points,axis=1))[:,None])
    keys = cells@np.array([1.,32.,1024.])
    ordered = np.argsort(keys)
    gaps = np.empty(len(points))
    for ids in np.split(ordered,np.nonzero(np.diff(keys[ordered]))[0]+1):
        target = (cells[ids[0]]+.5)/width
        use = np.linalg.norm(center-target,axis=1)<=radius
        rays = points[ids]
        a,b,c = np.einsum("ij,bjk->kib",rays,inv[use])
        depth = np.where((a>=-1.e-8)&(b>=-1.e-8)&(c>=-1.e-8),a+b+c,np.inf).min(axis=1)
        assert np.isfinite(depth).all()
        gaps[ids] = np.linalg.norm(rays,axis=1)*(1.-1./depth)
    return gaps


def neck_test(cases,moisture,data,changed):
    """Compare nape samples with the outer skin, in the fitted head's frame."""
    p,c,faces = (np.asarray(data[key]) for key in ("vertices","colors","faces"))
    origin = np.array([0.,0.,-1.])
    skin = np.all(c[:,:3]==0.,axis=1)
    tri = p[faces[skin[faces].all(axis=1)]]-origin

    region = faces[changed[faces].any(axis=1)]
    changed = np.zeros(len(p),dtype=bool)
    changed[region] = True
    assert np.all(c[changed,0]==1.) and p[changed,0].max()<1.6
    local = np.full(len(p),-1,dtype=int)
    local[changed] = np.arange(changed.sum())
    inner = local[region]
    v = p[changed].astype(np.float32).astype(float)
    loose,w = c[changed,2:].T
    w = np.rint(w*255.)/255.
    observed = []
    edges = np.unique(np.sort(inner[:,((0,1),(1,2),(2,0))].reshape(-1,2),axis=1),axis=0)
    for pushed in displaced_locks(cases,moisture,v,loose,w):
        observed.append(np.concatenate((pushed,pushed[edges].mean(axis=1),pushed[inner].mean(axis=1))))
    points = np.asarray(observed)
    gaps = radial_gaps(tri,points.reshape(-1,3)-origin).reshape(len(cases),-1)
    low = [s.min() for s in np.split(gaps,[len(v),len(v)+len(edges)],axis=1)]
    print("Nape vertices, edge midpoints and triangle centers",len(v),len(edges),len(inner),
          "minimum radial gaps in mm",(10*np.array(low)).round(3))
    assert min(low)>0.,points[np.unravel_index(gaps.argmin(),gaps.shape)]


def scalp_test(cases,moisture,data,changed):
    """Radial skin depths at the reshaped upper points and triangle centres."""
    p,c,faces = (np.asarray(data[key]) for key in ("vertices","colors","faces"))
    origin = np.array([.35,0.,5.55])
    skin = np.all(c[:,:3]==0.,axis=1)
    tri = p[faces[skin[faces].all(axis=1)&(p[faces,2].max(axis=1)>3.)]]-origin
    inv = np.linalg.inv(tri[np.abs(np.linalg.det(tri))>.0001])
    # For a ray d and triangle with row matrix M, d M^-1 gives
    # barycentric weights scaled by inverse distance along the ray.
    def gap(points):
        minimum = 1.e6
        near = (np.linalg.norm((points-origin)/(10.3,7.9,10.35),axis=1)<1.045)
        directions = points[near]-origin
        for i in range(0,len(directions),96):
            rays = directions[i:i+96]
            b = np.einsum("ij,bjk->ibk",rays,inv)
            depth = np.where((b>=-1.e-8).all(axis=2),b.sum(axis=2),np.inf).min(axis=1)
            assert np.isfinite(depth).all()
            minimum = min(minimum,np.min(np.linalg.norm(rays,axis=1)*(1.-1./depth)))
        return minimum

    remap = np.full(len(p),-1,dtype=int)
    remap[changed] = np.arange(changed.sum())
    inner = remap[faces[changed[faces].all(axis=1)]]
    v = p[changed].astype(np.float32).astype(float)
    loose,w = c[changed,2:].T
    w = np.rint(w*255.)/255.
    low = np.full(2,1.e6)
    for pushed in displaced_locks(cases,moisture,v,loose,w):
        low = np.minimum(low,[gap(pushed),gap(pushed[inner].mean(axis=1))])
    print("Reshaped points and triangle centers",len(v),len(inner),"minimum tested radial gaps in mm",(10*low).round(3))
    assert low.min()>=0.


def coverage(cases,lark=False,finch=False,moisture=None,radial=True):
    data = json.loads(Path("Local/Anatomy/PortraitMesh.json").read_text(encoding="ascii"))
    remove_clear_shell(data)
    if lark:
        from EmbodimentLark import append_lark
        append_lark(data)
    else:
        append_wren(data)
    c = np.array(data["colors"])
    hair = c[:,0]==1
    source = np.asarray(data["vertices"])
    if finch:
        from EmbodimentFinch import tailor
        assert lark
        tailor(data)
        final = np.asarray(data["vertices"])
        changed = np.any(final!=source,axis=1)
        def radius(points):
            return np.linalg.norm((points-(.35,0,5.55))/(10.3,7.9,10.35),axis=1)
        skin = np.all(c[:,:3]==0.,axis=1)&(source[:,2]>=4.8)
        assert radius(source[skin]).max()<1.04
        upper = changed&(source[:,2]>4.8)
        rear = changed&~upper
        assert np.all(hair[changed]) and min(final[upper,2])>4.8
        assert min(radius(final[upper]))>1.055 and min(radius(source[upper]))>1.055
        assert rear.sum()>1500 and source[rear,0].max()<-.39 and source[rear,2].max()<3.81
        base = rear&(c[:,2]==0)
        trailing = rear&(c[:,2]==1)
        assert min(final[base,2])>min(source[base,2])+2.
        assert min(source[base,2])<min(final[trailing,2])<min(final[base,2])-.8
        triangles = np.asarray(data["faces"])
        triangles = triangles[np.any(changed[triangles],axis=1)]
        def area(points):
            a,b,d = points[triangles].transpose(1,0,2)
            return np.cross(d-a,b-a)
        original,new = area(source),area(final)
        size = np.linalg.norm(original,axis=1)
        ratio = np.linalg.norm(new,axis=1)/size
        cos = np.sum(original*new,axis=1)/(ratio*size**2)
        assert cos.min()>.80 and ratio.min()>.40 and ratio.max()<1.5
        scalp_test(cases,moisture,data,upper)
        neck_test(cases,moisture,data,rear)
        print("Finch",changed.sum(),"shaped vertices, triangle area ratio",
              np.array([ratio.min(),ratio.max()]).round(3),"minimum facing",round(cos.min(),3))
    p = np.asarray(data["vertices"])[hair]
    loose,w = c[hair,2:].T
    x,y,z = p.T
    assert len(p)==(21816 if lark else 17112) and np.count_nonzero(loose==0)==5961
    assert not np.any(c[~hair,0])
    masks = {"crown":z>=12.,"fringe":(z>=5.)&(z<12.)&(x>=7.),
             "nape":(z<12.)&(x<=-4.),"left":(z<12.)&(x>-4.)&((x<7.)|(z<5.))&(y<0.),
             "right":(z<12.)&(x>-4.)&((x<7.)|(z<5.))&(y>=0.)}
    assert np.all(sum(mask.astype(int) for mask in masks.values())==1)
    faces = np.asarray(data["faces"])
    if lark:
        # Preserve every vertex and index of the previous cut. The new
        # arcs over the ears also enter the jaw probe. Transported normals
        # must follow the same Unreal winding as the existing face.
        points = np.asarray(data["vertices"])
        normals = np.asarray(data["normals"])
        extra = faces[32444:]
        assert extra.shape==(5120,3) and extra.min()>=22589
        assert np.all(c[22589:,0]==1) and np.all(c[22589:,2]==1)
        assert np.min(points[24794:,2])>-2.1 and np.min(points[22589:24794,2])>9. and np.max(points[22589:,2])<18.
        assert np.count_nonzero(points[22589:,2]>np.max(points[:22589,2]))>=50
        a,b,d = points[extra].transpose(1,0,2)
        face_normal = np.cross(d-a,b-a)
        area = np.linalg.norm(face_normal,axis=1)
        assert np.min(area)>.0001
        unit = face_normal/area[:,None]
        assert np.min((unit*normals[extra].mean(axis=1)).sum(axis=1))>.80
        print("Lark surface detail",len(extra),"triangles, peak z",round(points[:,2].max(),3))
    remap = np.full(len(c),-1,dtype=int)
    remap[hair] = np.arange(len(p))
    tris = remap[faces[hair[faces].all(axis=1)]]
    edges = np.concatenate([tris[:,[0,1]],tris[:,[1,2]],tris[:,[2,0]]])
    edges = np.unique(np.sort(edges,axis=1),axis=0)
    a,b = edges[(z[edges]>14.).all(axis=1)].T
    rest = np.linalg.norm(p[a]-p[b],axis=1)
    major = rest>.05
    distortion = []
    observed = []
    for i,nodes in cases:
        shift = sample(p,loose,w,nodes,radial)
        assert np.isfinite(shift).all()
        observed.append(shift)
        q = p+shift
        ratio = np.linalg.norm(q[a]-q[b],axis=1)[major]/rest[major]
        distortion.append(np.max(np.abs(ratio-1.)))
    print("Max relative length change at crown above 14 cm",round(max(distortion),4))
    assert max(distortion)<.20
    if lark:
        check_surface_motion(cases,p,loose,w,observed)
    if radial:
        # The top of the underlayer used to translate as one piece.
        # Check differential bending, excluding every loose strand.
        part = (source[hair,2]>=17.)&(loose==0)
        assert part.sum()==68
        span = np.ptp(np.asarray(observed)[:,part],axis=1)
        peak = np.max(np.linalg.norm(span,axis=1))
        print("Spread of displacements over the highest 68 base vertices in mm",round(10*peak,3))
        assert peak>.01
    movement = np.linalg.norm(np.ptp(observed,axis=0),axis=1)
    for name,mask in masks.items():
        for layer in (0,1):
            subset = mask&(loose==layer)
            if not subset.any():
                continue
            report = np.percentile(movement[subset],[0,50,95])
            print(name,("base","outer")[layer],subset.sum(),"original zero weights",
                  np.sum(subset&(w==0.)),"excursion min/median/p95 cm",report.round(3))
    assert np.min(movement)>.005
    zero = np.count_nonzero(w==0.)
    print("Full hair coverage",np.count_nonzero(movement>.005),"/",len(p),"including",zero,"zero weights")
    assert np.median(movement[z>12.])<np.median(movement[z<0.])
    # Remove the best rigid translation and rotation of each base section.
    # Moving the cap as a solid object must not count as flex.
    for key,mask in masks.items():
        surface = mask&(loose==0)
        shaped = p[surface]-p[surface].mean(axis=0)
        def residual(offset):
            changed = shaped+offset[surface]
            changed -= changed.mean(axis=0)
            u,_,v = np.linalg.svd(shaped.T@changed)
            if np.linalg.det(u@v)<0.:
                u[:,-1] *= -1.
            error = changed-shaped@u@v
            return np.sqrt(np.mean((error**2).sum(axis=1)))
        values = np.asarray(list(map(residual,observed)))
        print(key,"base peak deviation from rigid fit in mm",round(10*max(values),3))
        assert max(values)>.01
    return movement


def jaw(cases,moisture=None,lark=False,finch=False):
    tool = Probe(lark,finch)
    for index,nodes in cases:
        wet = moisture[index] if moisture is not None else float(index==1 or index>=110)
        flow = sample(tool.p,np.ones_like(tool.w),tool.w,nodes)
        before = displace(tool.p,tool.w,np.zeros((3,3)),wet*.76,.45)+flow
        tool.check(before)
    tool.summary()


def standalone(path):
    report = subprocess.run([str(path.resolve()),"--samples"],check=True,text=True,capture_output=True)
    assert "PASS 336 coupled nodes" in report.stdout
    cases = []
    for line in report.stdout.splitlines():
        if line.startswith("sample "):
            _,i,vectors = line.split(" ",2)
            cases.append((int(i),np.fromstring(vectors,sep=" ").reshape(336,3)))
    assert [i for i,_ in cases]==[0,*range(10,40),1,*range(110,140)]
    print("Dry and wet gusts and turns at 60 Hz")
    return cases



# Diagnostic for the 1014 x 550 fixed TurnReel camera only. Offset of the
# best matching texture patch in pixels, not a physical guide displacement.
def texture(frame):
    from PIL import Image
    with Image.open(frame) as image:
        return np.asarray(image,dtype=np.float64)[:,:,:3].mean(axis=2)


def track(u,v,x,y,w,h,search=16):
    target = u[y:y+h,x:x+w].copy()
    target -= target.mean()
    patch = v[y-search:y+h+search,x-search:x+w+search]
    candidates = np.lib.stride_tricks.sliding_window_view(patch,(h,w))
    norm = np.maximum(1.e-5,candidates.std(axis=(2,3))*target.std()*w*h)
    match = np.einsum("ijkl,kl->ij",candidates,target)/norm
    dx,dy = np.unravel_index(np.argmax(match),match.shape)[::-1]
    return dx-search,dy-search,match[dy,dx],match[search,search]


def pixels(prior,frames):
    regions = {"crown":(422,72,72,40),"fringe":(544,101,64,30),"back":(375,175,50,60),
               "eye":(548,196,56,52),"background":(74,179,55,58)}
    shifted = {"crown":0,"back":0}
    for i in (139,155,156,172):
        u,v = texture(prior[i]),texture(frames[i])
        for name,rect in regions.items():
            x,y,best,center = track(u,v,*rect)
            print(i,name,"pixel offset",x,y,"best and unshifted correlation",round(best,3),round(center,3))
            if name in ("eye","background") and (abs(x)+abs(y)>1 or best<.93):
                raise ValueError("Check camera and weather match before comparing hair")
            if name in shifted and best>.5 and best>center+.1 and 2.<=np.hypot(x,y)<16.:
                shifted[name] += 1
    if min(shifted.values())<3:
        raise ValueError("Insufficient rendered change at the crown or back. Inspect this cut in motion.")


def reel(path,control,check_pixels=False,lark=False,finch=False):
    from EmbodimentTurn import read
    flags,frames,pose,_ = read(path,True)
    if finch!=("-explorerfinch" in flags) or finch and not lark:
        raise ValueError("Select --finch only for fitted Lark frames")
    if lark!=("-explorerlark" in flags):
        raise ValueError("Select --lark only for Lark frames")
    required = {"-explorerfullhair","-explorerchestnut","-explorerdrapehair"}
    if not required<=flags:
        raise ValueError("Use Chestnut with full hair and drape")
    content = path.read_text(encoding="utf-8-sig",errors="replace")
    if lark:
        study = "-hairreststudy" in flags
        low = "-hairlowstudy" in flags
        surface = re.findall(r"EMBODY_SURFACE frame=(\d+) lod=(\d+) motion=(\S+)",content)
        assert surface==[(str(i),str(int(low)),str(float(not study))) for i in (0,24,139,172,311)]
    rows = re.findall(r"EMBODY_FIELD frame=(\d+) row=(\d+) sample=(\S+)",content)
    frameset = (0,15,24,33,47,65,110,139,156,172,212,245,276,311)
    if [(int(i),int(j)) for i,j,_ in rows]!=[(i,j) for i in frameset for j in range(14)]:
        raise ValueError("Missing or unordered guide samples")
    fields = np.array([list(map(float,v.split(","))) for _,_,v in rows]).reshape(len(frameset),336,3)
    assert np.isfinite(fields).all() and np.linalg.norm(fields,axis=2).max()<=3.4
    assert np.all(fields[:,:24]==fields[:,0:1]) and np.all(fields[:,168:192]==fields[:,0:1])
    assert np.min(np.linalg.norm(np.ptp(fields,axis=0),axis=1))>.005
    if control:
        from PIL import Image
        original,prior,before,_ = read(control,True)
        change = "-explorerfinch" if finch else "-explorerlark" if lark else "-explorerfullhair"
        expected = flags-{change}
        if lark:
            if study:
                raise ValueError("Use the moving take as --reel")
            if "-hairreststudy" in original:
                change = "-hairreststudy"
                expected = flags|{change}
            elif low or check_pixels:
                raise ValueError("Use a matching frozen Lark control for motion checks")
        if (original!=expected or set(prior)&set(frames) or
                not np.allclose(before,pose,rtol=0.,atol=[.02,.02,.001])):
            raise ValueError("Need distinct frames of the same take changing only "+change)
        if lark:
            # Keep wind, inertia and pose identical when judging only the
            # new strands. Use the same field checks on the original cut.
            baseline,_ = reel(control,None,lark="-explorerlark" in original,finch="-explorerfinch" in original)
            if not np.allclose(fields,np.array([values for _,values in baseline]),rtol=0.,atol=.0001):
                raise ValueError("The two cuts have different motion inputs")
            print("Matched guide fields for both takes")
        if check_pixels:
            pixels(prior,frames)
        for title,section in (("dry",range(12,35)),("rain",range(125,148))):
            delta = []
            for n in section:
                with Image.open(prior[n]) as a, Image.open(frames[n]) as b:
                    diff = np.abs(np.asarray(a,dtype=np.int16)[:,:,:3]-np.asarray(b,dtype=np.int16)[:,:,:3])
                delta.append([diff[70:440,307:707].mean(),diff[70:440,:200].mean(),diff[70:440,814:].mean()])
            print(title,"mean absolute RGB change, head and two background regions",
                  np.mean(delta,axis=0).round(3))
    return list(zip(frameset,fields)),pose[:,2]


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--solver",type=Path)
    mode.add_argument("--reel",type=Path)
    parser.add_argument("--control",type=Path)
    parser.add_argument("--check-pixels",action="store_true",help="Check the matching 1014 x 550 TurnReel areas")
    parser.add_argument("--lark",action="store_true",help="Check the additional upper layers")
    parser.add_argument("--finch",action="store_true",help="Check the reduced Lark fit")
    parser.add_argument("--height-only",action="store_true",help="Historical Chestnut before radial crown")
    args = parser.parse_args()
    args.lark |= args.finch
    if args.height_only and args.lark:
        parser.error("Only the original Wren used height alone")
    if args.check_pixels and not args.control:
        parser.error("Check pixels against a matching --control")
    if args.solver and args.control:
        parser.error("Use --control only with --reel")
    cases,wet = (standalone(args.solver),None) if args.solver else reel(args.reel,args.control,args.check_pixels,args.lark,args.finch)
    coverage(cases,args.lark,args.finch,wet,not args.height_only)
    jaw(cases,wet,args.lark,args.finch)
    print("EMBODY_LOCKS PASS",len(cases),"fields on original geometry")
