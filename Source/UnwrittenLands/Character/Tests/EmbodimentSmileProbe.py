"""Check the fitted smile motion on Ash's prepared LOD 0 vertices in head-local cm.

From the checkout run python -B Source/UnwrittenLands/Character/Tests/EmbodimentSmileProbe.py
Requires NumPy and the private cropped portrait bake. No material or image generation.
"""
import json
from pathlib import Path

import numpy as np

from EmbodimentPortrait import remove_clear_shell
from EmbodimentTresses import append_ash


def smooth(lo, hi, v):
    t = np.clip((v-lo)/(hi-lo), 0., 1.)
    return t*t*(3.-2.*t)


def check():
    source = Path("Local/Anatomy/PortraitMesh.json")
    data = json.loads(source.read_text(encoding="ascii"))
    remove_clear_shell(data)
    append_ash(data)
    points, faces, color, uv = (np.asarray(data[k]) for k in ("vertices","faces","colors","uv"))
    assert (len(points),len(faces)) == (22589,32444)
    x, y, z = points.T
    strand, eye, loose, weight = color.T
    skin = strand+eye+loose == 0.
    lash = (loose == 1.) & (strand == 0.) & (uv[:,1] > .175)
    # Mirror the vertex shader. Include lashes by physical position, since
    # their UV charts meet at the canthi. Exclude hair and both globes.
    d = np.abs(y)-3.04
    h = z-(3.57+.045*d+.126*d*d)
    band = ((1.-np.clip(strand+eye,0.,1.))*smooth(7.6,8.32,x)*
            (1.-smooth(.70,1.32,np.abs(d)))*smooth(-.85,-.15,h)*(1.-smooth(.11,.21,h)))
    active = band>0.
    assert not np.any(active & ((weight>0.) | ~(skin|lash)))
    assert not np.any(active & (np.abs(d)>=1.32))

    # The first row of each lash strip runs close to the lower rim. Keep
    # its displacement close to that of the nearest original skin sample.
    rim = np.flatnonzero(skin & (x>7.6) & (np.abs(d)<1.4) & (np.abs(h)<.25))
    roots = np.flatnonzero(lash & (weight==0.) & (np.abs(d)<1.18) & (np.abs(h)<=.12))
    distances = np.linalg.norm(points[roots,None,:]-points[rim],axis=-1)
    close = distances.min(axis=1)<.08
    anchors = rim[distances.argmin(axis=1)[close]]
    roots = roots[close]
    assert len(roots)==28
    for side in (-1,1):
        half = y*side>0.
        assert half[roots].sum()==14
        assert (half & skin & active).sum()==127 and (half & lash & active).sum()==53

    # Measure each central opening from the foremost upper and lower margins.
    lower, upper = [], []
    for side in (-1,1):
        center = skin & (np.abs(y-side*3.04)<.06)
        for level, ids in ((3.56,lower),(4.49,upper)):
            nearby = np.flatnonzero(center & (np.abs(z-level)<.04))
            ids.append(nearby[np.argmax(x[nearby])])
    assert np.all(band[lower]==1.) and np.all(band[upper]==0.)
    assert np.all(weight[upper]>.99)
    tri = faces[active[faces].any(axis=1)]

    def area(p):
        a,b,c = p[tri].transpose(1,0,2)
        return np.cross(c-a,b-a)

    # Account for the existing cheek lift where it meets the lower edge of the band.
    pad = (skin*smooth(5.4,8.3,x)*(1.-smooth(.15,2.7,np.abs(np.abs(y)-3.9)))*
           (1.-smooth(.42,2.45,np.abs(z-.67))))
    peak, poses = 0., 0
    for smile in (0., .5, 1.):
        for tension in (0., .114, .19):
            openings = []
            for closure in (0., .5, 1.):
                poses += 1
                blink = closure+(1.-closure)*(tension+.036*smile)
                shift = (smile*(1.-blink)*band)[:,None]*np.array([.03,0.,.08])
                if not smile or closure==1.:
                    assert not shift.any()
                assert np.allclose(shift[lower,2],smile*(1.-blink)*.08)
                slip = np.linalg.norm(shift[roots]-shift[anchors],axis=1)
                peak = max(peak,slip.max())
                assert peak<.008
                # Check the local patch against the same blink without the lift.
                before = points+(smile*pad)[:,None]*np.array([.083,0.,.15])
                before[:,2] -= .93*weight*(1.-strand)*blink
                after = before+shift
                assert np.all((area(before)*area(after)).sum(axis=1)>0.)
                openings.append(after[upper,2]-after[lower,2])
                assert np.ptp(openings[-1])<.001
            assert np.all(np.diff(openings,axis=0)<0.) and max(abs(openings[-1]))<.01
            if not tension:
                print(f"Smile {smile:.1f}  center gaps cm {np.round(openings[0],4)}")
    print(f"PASS Ash {poses} poses, {len(roots)} paired lash landmarks, max relative motion {peak*10:.4f} mm")


if __name__ == "__main__":
    check()
