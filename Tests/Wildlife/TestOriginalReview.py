"""Offline checks with Core's two original GLBs. No editor or file writes."""
from pathlib import Path
import math
import runpy
from types import SimpleNamespace as Record
import sys

study = runpy.run_path(str(Path(__file__).with_name('OriginalReview.py')))
require = study['require']


def veto(function, *args):
    try:
        function(*args)
    except ValueError:
        return
    raise AssertionError('accepted bad control')


def transform(angle, scale=1.):
    return Record(rotation=Record(x=0.,y=0.,z=math.sin(angle*.5),w=math.cos(angle*.5)),
                  scale3d=Record(x=scale,y=scale,z=scale), translation=Record(x=0.,y=0.,z=0.))


def test(shelf=None):
    native = study['native']
    ref = transform(.7)
    p, axes = native(transform(.7+math.pi/2.),ref)
    require(math.dist(axes[0], (0.,1.,0.))<1.e-6 and math.dist(axes[1], (-1.,0.,0.))<1.e-6,
            'native basis with reoriented reference')
    veto(native,transform(0.,.95),ref)
    for label, (_, _, rate, n, roles) in study['STUDIES'].items():
        item = study['source'](label,shelf)
        _,_,_,_,parents,bind,reach = item
        require(len(bind)==n and len(parents)==n-1 and max(reach.values())>1., 'incomplete rig')
        clips = [Record(get_name=lambda s=s:'Prefix_'+s) for s in roles]
        matcher = study['match']
        require(set(matcher(label,clips))==set(roles), 'role matching')
        veto(matcher,label,clips[:-1])
        veto(matcher,label,clips+[clips[0]])
        veto(matcher,label,clips[:-1]+[Record(get_name=lambda:'Fake'+roles[-1])])
        frames = 0
        compare = study['compare']
        tested = False
        for role,t,pose in study['frames'](label,item):
            require(compare(pose,pose,reach)==0., 'identity error')
            for _,basis in pose.values():
                require(all(abs(math.hypot(*v)-1.)<1.e-5 for v in basis),'basis scale')
            if not tested:
                # Rotate a weighted joint in place while preserving every joint position.
                key = max(reach,key=reach.get)
                point, (a,b,c) = pose[key]
                wrong = dict(pose)
                wrong[key] = (point, (b,tuple(-u for u in a),c))
                veto(compare,pose,wrong,reach)
                wrong[key] = ((point[0]+.11, *point[1:]),(a,b,c))
                veto(compare,pose,wrong,reach)
                wrong[key] = ((point[0]+.08, *point[1:]),(a,b,c))
                veto(compare,pose,wrong,reach,.10,dict.fromkeys(bind,.025))
                tested = True
            frames += 1
        require(frames==len(roles)*(rate+1), 'missing keys')
        print('PASS',label,frames,'poses',n,'bones, clip, twist, offset and bind vetoes')


if __name__=='__main__':
    test(sys.argv[1] if len(sys.argv)>1 else None)
