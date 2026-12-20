"""Isolated blade alignment using the original jaw and all three authored meadow levels."""
import math
import sys
from pathlib import Path
import RabbitSoles as body
from RabbitSoles import np
import BrowseGrass as grass


def jaws(glb):
    rig=body.Skin(glb)
    beat=np.linspace(0.,1./3.5,43)
    cloud,_=rig.pose(beat*0.,feed=1.,beat=beat)
    b=cloud[:,slice(*rig.art.parts['jaw'])]
    assert rig.art.parts['jaw']==(528,564) and b.shape==(43,36,3)
    return b,np.array([f for f in rig.art.faces if 528<=min(f) and max(f)<564])-528


def radial(scale,bed):
    meshes=[grass._patch(i) for i in range(3)]
    for i,a,b in grass.blades():
        slots=(7*(12*(i//3)+i%3),5*(6*(i//3)+i%3),3*i)
        turn=-math.atan2(b[1]-a[1],b[0]-a[0])
        c,s=math.cos(turn),math.sin(turn)
        rot=np.array([[c,s,0.],[-s,c,0.],[0.,0.,1.]])
        root=np.array([*a[:2],0.])
        leaves=[(np.asarray(m.points[start:start+n])-root)@rot
                for m,start,n in zip(meshes,slots,(7,5,3),strict=True)]
        yield i,[p*scale+np.array([0.,0.,bed]) for p in leaves]


def margin(path,leaf):
    # A support plane through the lower edge of the blade, lateral to
    # its lean. Bound every triangle by its vertices at this instant.
    root=leaf[:2].mean(axis=0)
    top=leaf[-1] if len(leaf)==3 else leaf[2:4].mean(axis=0)
    axis=np.cross(leaf[1]-leaf[0],top-root)
    axis/=np.linalg.norm(axis)
    if axis[0]<0:
        axis=-axis
    return np.min(leaf@axis)-np.max(path@axis,axis=1)



def cut(jaw,tri):
    # Intersect each animated jaw triangle with a sagittal plane just
    # off a seam. Keep each triangle's actual line segment separately.
    faces=jaw[:,tri]
    a,b=faces,np.roll(faces,-1,axis=2)
    left=a[:,:,:,1]<.01
    edges=left!=np.roll(left,-1,axis=2)
    assert (edges==edges[:1]).all()
    mask=edges[0]
    v=a[:,mask]
    delta=b[:,mask]-v
    t=(.01-v[:,:,1])/delta[:,:,1]
    assert 0.<t.min() and t.max()<1.
    return (v+delta*t[:,:,None]).reshape(len(jaw),-1,2,3)


def pierce(section,leaf):
    # The first near/middle strip is coplanar. The far level is a
    # triangle. Require even its narrowing width at this height.
    x,y,z=section.transpose(3,0,1,2)
    a=leaf[:2].mean(axis=0)
    b=leaf[-1] if len(leaf)==3 else leaf[2:4].mean(axis=0)
    assert max(abs(a[1]),abs(b[1]))<1.e-6 and np.max(abs(y-.01))<1.e-6
    assert abs(leaf[0,0]-leaf[1,0])<1.e-5 and abs(leaf[0,2]-leaf[1,2])<1.e-5
    w=(z-a[2])/(b[2]-a[2])
    assert 0.<w.min() and w.max()<1.
    width_a=abs(leaf[0,1])
    width_b=0. if len(leaf)==3 else abs(leaf[2,1])
    assert ((1.-w)*width_a+w*width_b).min()>.011
    d=x-(a[0]+w*(b[0]-a[0]))
    return np.any(d[:,:,0]*d[:,:,1]<0.,axis=1)



def out_of_reach(leaf):
    low=leaf[:2].mean(axis=0)
    high=leaf[2] if len(leaf)==3 else leaf[2:4].mean(axis=0)
    # Radial fixture only. All points on this static strip at or above
    # 2 cm will be ahead of the most forward sampled lower lip.
    assert high[0]>low[0] and high[2]>low[2]
    t=np.clip((2.-low[2])/(high[2]-low[2]),0.,1.)
    return low[0]+t*(high[0]-low[0])>14.


def measure(jaw,section,scale,bed,gaps):
    rows=[]
    for i,leaves in radial(scale,bed):
        base=leaves[0][:2].mean(axis=0)
        tip=leaves[0][-1]
        # The authored curvature scales with the patch, not with the
        # difference between the final tip height and the foot.
        def cuts(shift):
            x=[]
            for leaf in leaves:
                a=leaf[:2].mean(axis=0)
                b=leaf[2] if len(leaf)==3 else leaf[2:4].mean(axis=0)
                assert a[2]<2.746<b[2]
                x.append(a[0]+(b[0]-a[0])*(2.746-a[2])/(b[2]-a[2])+shift)
            return np.array(x)
        zero=cuts(0.)
        for g in gaps:
            # Move the entire authored patch as a unit. Do not modify a blade.
            shift=np.array([13.464+g-zero.max(),0.,0.])
            x=cuts(shift[0])
            if x.min()<=6.417 or np.max(abs(x-13.464))>=2.:
                continue
            if scale==1.:
                yaw,miss=grass.attempt(base+shift,tip+shift)
                assert abs(yaw)<1.e-6 and np.max(abs(miss-abs(x-13.464)))<1.e-5
            moved=[a+shift for a in leaves]
            sep=min(margin(jaw,a).min() for a in moved)
            clear=all(out_of_reach(a) for a in moved)
            hits=np.array([pierce(section,a) for a in moved])
            assert (sep<=0. or not hits.any()) and (not clear or not hits.any())
            rows.append((i,g,sep,clear,hits.all(axis=0).sum(),hits.any()))
    return np.asarray(rows)


def test(glb):
    j,f=jaws(glb)
    assert len(f)==68 and j[:,:,0].max()<13.87 and j[:,:,2].min()>2.21
    section=cut(j,f)
    for scale,bed,gaps in [(1.,0.,(.05,.15,.30,.45,.60,.90,1.25,1.55,1.95)),
                           (.93,.23,(-.17,.22,.52,.83,1.16,1.67,1.91)),
                           (1.09,-.37,(-.23,.37,.71,1.07,1.31,1.71,1.94))]:
        a=measure(j,section,scale,bed,gaps)
        no=a[:,2]>0.
        refuse=a[:,3]>0.
        hit=a[:,4]>0.
        print('scale,soil',scale,bed,'accepted, separated, all-tier witness, flagged, separated left',
              len(a),no.sum(),hit.sum(),refuse.sum(),(no&~refuse).sum())
        print('largest separation witness',a[a[:,2].argmax()])
        assert hit.any() and no.any() and refuse.any() and not (refuse&hit).any()
        assert not (refuse&~no).any()


if __name__=='__main__':
    test(Path(sys.argv[1]))
