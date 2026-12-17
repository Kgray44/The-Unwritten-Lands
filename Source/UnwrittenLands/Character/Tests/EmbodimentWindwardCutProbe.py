"""Optional host probe for the Windward cut. Requires numpy and Pillow.

Compare the old and new cuts using identical 1 mm orthographic samples beneath
both ears. This estimates the area of visible, inward-facing original bob
triangles. It does not model lighting, the full GPU material or head motion.
"""
import json

import numpy as np
from PIL import Image

from EmbodimentPortrait import remove_clear_shell
from EmbodimentPortraitProbe import SOURCE, aperture
from EmbodimentTresses import append_locks, append_windward, append_briar, append_rowan, append_ash, append_elm, append_wren


def underside(points, faces, color, normals, uv, atlas, yaw):
    angle = np.radians(yaw)
    forward = np.array([np.cos(angle), np.sin(angle), 0])
    across = np.array([-forward[1], forward[0], 0])
    x, y, z = (points @ forward, points @ across, points[:, 2])
    side = np.arange(5., 10.1, .10)
    ys = np.concatenate((-side[::-1], side))
    zs = np.arange(-.60, -4.6, -.10)
    depth = np.full((len(zs), len(ys)), -100.)
    inside = np.zeros_like(depth, dtype=bool)
    ly, hy = y[faces].min(axis=1), y[faces].max(axis=1)
    lz, hz = z[faces].min(axis=1), z[faces].max(axis=1)
    relevant = ((ly <= ys.max()) & (hy >= ys.min()) &
                (lz <= zs.max()) & (hz >= zs.min()) &
                ((ly <= -5) | (hy >= 5)))
    for i in np.flatnonzero(relevant):
        a, b, c = faces[i]
        du, dv = y[b]-y[a], z[b]-z[a]
        eu, ev = y[c]-y[a], z[c]-z[a]
        det = du*ev-dv*eu
        if abs(det) < 1.e-9:
            continue
        cols = np.flatnonzero((ly[i] <= ys) & (ys <= hy[i]))
        rows = np.flatnonzero((lz[i] <= zs) & (zs <= hz[i]))
        dy = ys[cols]-y[a]
        dz = zs[rows, None]-z[a]
        r = (dy*ev-dz*eu)/det
        s = (dz*du-dy*dv)/det
        j, k = np.where((r >= 0) & (s >= 0) & (r+s <= 1))
        if not len(j):
            continue
        t, v = r[j, k], s[j, k]
        bary = np.array([1-t-v, t, v]).T
        front = bary @ x[faces[i]]
        row, col = rows[j], cols[k]
        tx, ty = (bary @ uv[faces[i]]*2048).astype(int).T
        keep = (front > depth[row, col]) & (atlas[ty, tx, 3] > .31*255)
        pos = row[keep], col[keep]
        depth[pos] = front[keep]
        inside[pos] = (color[a, 0] == 1 and color[a, 2] == 0 and
                       normals[faces[i]].mean(axis=0) @ forward < 0)
    return int(inside.sum())


def check_eye_clearance(points, faces, color, uv, atlas, hazel=False, willow=False, linden=False):
    """Estimate lid coverage of the Windward cut at the fitting limits.

    Head-local coordinates, no mips. Use equal lateral gusts at all three hair
    anchors and a neutral mouth. These samples do not predict specular glare.
    """
    def smooth(lo, hi, values):
        t = np.clip((values-lo)/(hi-lo), 0, 1)
        return t*t*(3-2*t)

    x, y, z = points.T
    strand, eye, loose, weight = color.T
    free = strand*loose
    if hazel:
        # The alternate finish hides the old brow cards and raises the
        # center sweep. No vertical lift on skin, eyes or pinned roots.
        eyebrow = (loose > .5) & (strand < .5) & (uv[:, 1] < .175)
        faces = faces[~eyebrow[faces].all(axis=1)]
        fringe = (free*smooth(10.4,12.6,x)*(1.-smooth(4.3,6.3,np.abs(y)))*
                  (1.-smooth(8.4,10.35,z)))
        assert np.max(fringe) > .9 and np.max(fringe[weight==0]) == 0
        assert np.all(z[fringe>0] > 6.)
        print("Willow fringe vertices" if willow else "Hazel fringe vertices", np.count_nonzero(fringe), "masked brow vertices", eyebrow.sum())
    nape = 1-smooth(-8, 2, x)
    phase = np.sin(points @ np.array([.73, .84, .27]))
    rim = np.column_stack((x, y, np.full_like(x, .001)))
    rim /= np.linalg.norm(rim, axis=1, keepdims=True)
    eyes = eye > .5
    pivot = np.column_stack((np.full(eyes.sum(), 7.84), np.sign(y[eyes])*3.046,
                             np.full(eyes.sum(), 4.119)))
    dx, dy, dz = (points[eyes]-pivot).T
    for wind, length, cling, yaw, pitch in ((0, .45, 0, 0, 0),
                                           (-2.5, -1, 0, -5, -3.84),
                                           (2.5, 2, 1, 6, 4.8),
                                           (-2.5, 2, 1, -5, 4.8)):
        base = points.copy()
        drag = wind * (.77 + free*.31 + .092*phase)
        curl = (.24 + .21*phase)*(1-cling)
        outward = free*curl - cling*(.28+free*.43) - .83*np.minimum(0, drag*rim[:, 1])
        delta = rim*outward[:, None]
        delta[:, 1] += drag
        delta[:, 2] -= (free*length+cling*.87)*(1-.85*nape)
        base += delta*(weight*strand)[:, None]
        if hazel:
            base[:, 0] -= (.8 if willow else .62)*fringe
            base[:, 2] += (1.31-.15*cling if willow else .88-.32*cling)*fringe
        if linden:
            assert hazel and willow
            flare = (free*smooth(.005,.135,weight)*(1.-smooth(.50,.86,weight))*
                     smooth(7.4,9.8,np.abs(y))*smooth(.5,4.,z)*
                     (1.-smooth(11.5,15.8,z))*smooth(-5.,3.,x))
            shift = .52*(.84+.16*cling)*flare
            assert .32 < shift.max() <= .52
            assert not np.any(shift[(free==0)|(weight==0)|(z<=.5)|(weight>=.86)])
            max_inset = .64*(.84+.16*cling)*flare
            assert np.all((np.abs(base[:,1])-max_inset)[shift>0] > 5.1)
            base[:,1] -= np.sign(y)*shift
            print("Linden temple vertices", np.count_nonzero(shift), "max inset cm", round(shift.max(),3))
        a, b = np.deg2rad([yaw, pitch])
        vx = np.cos(b)*dx-np.sin(b)*dz
        base[eyes] = pivot + np.column_stack((np.cos(a)*vx-np.sin(a)*dy,
                                              np.sin(a)*vx+np.cos(a)*dy,
                                              np.sin(b)*dx+np.cos(b)*dz))
        counts = []
        for blink in (0, .114, .19, 1):
            moved = base.copy()
            moved[:, 2] -= .93*weight*(1-strand)*blink
            counts.append([aperture(s, moved, faces, color, uv, atlas) for s in (-1, 1)])
        print("fitting", wind, length, cling, yaw, pitch, "open/rain/limit/blink", counts)
        assert min(counts[0]) > 350 and min(counts[2]) > 200 and max(counts[3]) < 10
        assert (np.diff(counts, axis=0) < 0).all()


def check_sweep(previous, fitted, colors):
    """Compare the leading edge after Willow and Linden's vertex offsets.
    Both cuts share the same motion masks and texture coordinates here.
    Sample wind in local X, with no rotation about the head or jaw.
    """
    def smooth(a,b,t):
        u = np.clip((t-a)/(b-a),0,1)
        return u*u*(3.-2.*u)
    mask = (colors[:,0]==1.) & (np.abs(previous[:,1])<=4.) & (previous[:,2]>6.2)
    loose,weight = colors[mask,2:].T

    def front(points, wind, cling, length):
        x,y,z=points[mask].T
        fringe=loose*smooth(10.4,12.6,x)*(1.-smooth(8.4,10.35,z))
        dx = x/np.sqrt(x*x+y*y+.001**2)
        phase = np.sin(.73*x+.84*y+.27*z)
        drag = wind*(.77+loose*.31+.092*phase)
        outward = loose*(.24+.21*phase)*(1.-cling)-cling*(.28+loose*.43)
        push = drag + dx*(outward-.83*np.minimum(0.,drag*dx))
        fore = x+weight*push-.8*fringe
        tip = z+fringe*(1.31-.15*cling)-weight*(loose*length+cling*.87)
        return np.array([fore.max(),tip[(fore>10.)&(loose==1.)].min()])

    for wind,cling,length in ((0.,0.,.45),(-2.5,0.,-1.),(2.5,0.,2.),
                              (0.,.76,.45),(-1.4,1.,2.),(1.4,1.,2.)):
        old = front(previous,wind,cling,length)
        new = front(fitted,wind,cling,length)
        print("Fitted sweep",wind,cling,length,"before and after X/min loose Z",old.round(2),new.round(2))
        assert .45<old[0]-new[0]<1.35 and new[1]>5.8


def check(build, atlas):
    data = json.loads((SOURCE / "PortraitMesh.json").read_text(encoding="ascii"))
    remove_clear_shell(data)
    first = len(data["vertices"])
    base = len(data["faces"])
    build(data)
    points, faces, normals, color, uv = (
        np.asarray(data[k]) for k in ("vertices", "faces", "normals", "colors", "uv"))
    assert np.allclose(np.linalg.norm(normals, axis=1), 1, atol=1.e-4)
    a, b, c = points[faces[base:]].transpose(1, 0, 2)
    outward = np.cross(c-a, b-a)
    avg = normals[faces[base:]].mean(axis=1)
    assert ((outward*avg).sum(axis=1) > 1.e-6).all()
    assert (color[first:, :3] == (1, 0, 1)).all()
    assert np.all((0 <= color) & (color <= 1))
    tx, ty = (uv[first:]*2048).astype(int).T
    assert (atlas[ty, tx, 3] >= 250).all()
    if build==append_wren:
        previous = json.loads((SOURCE / "PortraitMesh.json").read_text(encoding="ascii"))
        remove_clear_shell(previous)
        append_ash(previous)
        for key in ("faces","uv","colors"):
            assert previous[key]==data[key]
        old = np.asarray(previous["vertices"])
        check_sweep(old,points,color)
        delta = old-points
        x,y,z = old.T
        moved = delta[:,0]>0.
        assert np.all(delta[:,1:]==0.) and np.all(delta[:,0]>=0.)
        assert np.all(color[moved,0]==1.) and np.all(z[moved]>6.2)
        assert np.all(np.abs(y[moved])<8.5) and np.all(x[moved]>8.)
        assert np.array_equal(normals[~moved],np.asarray(previous["normals"])[~moved])
        for loose in (0.,1.):
            section = (color[:,0]==1.)&(color[:,2]==loose)&(np.abs(y)<4.)&(z>7.)
            a,b = x[section].max(),points[section,0].max()
            assert 1.23<a-b<1.31
            print("Wren", "locks" if loose else "bob", "front cm",round(a,3),round(b,3),
                  "moved", np.count_nonzero(moved&section))
        check_eye_clearance(points, faces, color, uv, atlas, hazel=True, willow=True, linden=True)
    if build==append_elm:
        original = json.loads((SOURCE / "PortraitMesh.json").read_text(encoding="ascii"))
        remove_clear_shell(original)
        append_ash(original)
        for key in ("vertices","faces","colors","uv"):
            assert np.array_equal(data[key],original[key])
        old = np.asarray(original["normals"])
        diff = np.linalg.norm(normals-old,axis=1)
        kept = (np.arange(len(points))<first) | (points[:,2]<=.5) | (np.abs(points[:,1])<=3.8)
        assert np.all(diff[kept]==0.) and np.count_nonzero(diff>.01)>1000
        assert diff.max()<.56
        # Compare normals across nearby layers. Skip consecutive rows on
        # the same ribbon. Preserve variation across the bundle as a whole.
        x,y,z = points.T
        ix = np.flatnonzero((np.arange(len(x))>=first) & (np.abs(y)>7.55)
                            & (x>-1.) & (z>4.) & (z<12.5))
        pairs = []
        for i in ix:
            dist = np.linalg.norm(points[ix]-points[i],axis=1)
            pairs.extend((i,j) for j in ix[(dist<.26)&(dist>.015)&(ix>i+4)])
        assert len(pairs)>1000
        def angle(values):
            a,b = values[pairs].transpose(1,0,2)
            return np.median(np.degrees(np.arccos(np.clip((a*b).sum(axis=1),-1.,1.))))
        before,after = angle(old),angle(normals)
        assert .45*before<after<.8*before
        print("Elm neighboring pairs",len(pairs),"median angles",round(before,2),round(after,2),
              "vertices changed over .01",np.count_nonzero(diff>.01))
        check_eye_clearance(points, faces, color, uv, atlas, hazel=True, willow=True, linden=True)
    if build==append_ash:
        source = json.loads((SOURCE / "PortraitMesh.json").read_text(encoding="ascii"))
        remove_clear_shell(source)
        append_rowan(source)
        start = len(source["vertices"])
        assert len(points)==start+900 and len(faces)==len(source["faces"])+800
        assert np.array_equal(faces[:len(source["faces"])],source["faces"])
        assert np.array_equal(color[:start],source["colors"]) and np.array_equal(uv[:start],source["uv"])
        old = np.asarray(source["vertices"])
        same = (old[:,2]>1.) | (np.arange(start)<first) | (color[:start,3]==0.)
        assert np.array_equal(points[:start][same],old[same])
        previous = np.asarray(source["normals"])
        assert np.array_equal(normals[:start][same],previous[same])
        assert np.count_nonzero(np.linalg.norm(normals[:start]-previous,axis=1)>.01)>100
        assert points[start:,2].max()<1. and points[:,2].max()<17.4
        # Fifty forks. Positive widths and smoothly increasing response
        # make the thinner free ends follow the roots through a gust.
        tips = points[start:].reshape(-1,9,2,3)
        response = color[start:,3].reshape(-1,9,2)
        width = np.linalg.norm(tips[:,:,0]-tips[:,:,1],axis=-1)
        assert np.all((width>.004)&(width<.13))
        assert np.all(np.diff(response[:,:,0],axis=1)>0.)
        for sign in (-1,1):
            blown = tips[:,:,:,1]+sign*response*2.5
            assert np.max(np.abs(np.diff(blown,axis=1)))<1.6
        print("Ash forks",len(tips),"minimum tip width mm",round(width.min()*10.,3))
        check_eye_clearance(points, faces, color, uv, atlas, hazel=True, willow=True, linden=True)
    if build==append_rowan:
        original = json.loads((SOURCE / "PortraitMesh.json").read_text(encoding="ascii"))
        remove_clear_shell(original)
        append_briar(original)
        for key in ("faces","uv","colors"):
            assert original[key]==data[key]
        before = np.asarray(original["vertices"])
        move = points-before
        affected = move[:,1]>0.
        assert np.all(move[:,(0,2)]==0.) and move[:,1].min()==0.
        assert np.all(move[:first]==0.) and np.all(move[color[:,3]==0.]==0.)
        assert 0.<move[:,1].max()<1.4 and points[affected,1].max()<-7.55
        assert np.all(np.asarray(original["normals"])[~affected]==normals[~affected])
        print("Rowan tucked vertices",affected.sum(),"peak cm",round(move[:,1].max(),3))
        check_eye_clearance(points, faces, color, uv, atlas, hazel=True, willow=True, linden=True)
    if build in (append_windward, append_briar):
        assert points[first:, 2].max() < 17.4
        check_eye_clearance(points, faces, color, uv, atlas)
        if build == append_briar:
            check_eye_clearance(points, faces, color, uv, atlas, hazel=True)
            check_eye_clearance(points, faces, color, uv, atlas, hazel=True, willow=True)
            check_eye_clearance(points, faces, color, uv, atlas, hazel=True, willow=True, linden=True)
    results = []
    for yaw, wind in ((0, 0), (-18, 0), (18, 0), (0, -2.5), (0, 2.5)):
        moved = points.copy()
        moved[:, 1] += wind*color[:, 3]*color[:, 0]
        results.append(underside(moved, faces, color, normals, uv, atlas, yaw))
        if yaw == 0:
            for sign in (-1, 1):
                assert aperture(sign, moved, faces, color, uv, atlas) > 400
    print(build.__name__, len(points), "vertices", len(faces), "triangles",
          "exposed under-ear samples", results)
    return np.array(results)


if __name__ == "__main__":
    texture = np.asarray(Image.open(SOURCE / "T_WandererPortrait.png"))
    before = check(append_locks, texture)
    after = check(append_windward, texture)
    assert (after < .10*before).all()
    latest = check(append_briar, texture)
    assert (latest < .10*before).all()
    tucked = check(append_rowan, texture)
    assert (tucked < .10*before).all()
    ash = check(append_ash, texture)
    assert (ash < .10*before).all()
    assert np.array_equal(check(append_elm, texture),ash)
    assert np.array_equal(check(append_wren, texture),ash)
    print("EMBODY_WINDWARD_CUT PASS")
