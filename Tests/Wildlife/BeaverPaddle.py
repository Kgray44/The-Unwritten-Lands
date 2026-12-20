"""Original, private animation channels on the measured North American beaver rig.

Source rotations are local glTF XYZW. No geometry writes, root translation,
world movement, placement, input, contacts, assets or imports. This is a pose
study. A caller must provide the start phase and a verified bank approach.
"""
import math
from pathlib import Path
import runpy
import sys

rig=runpy.run_path(str(Path(__file__).with_name('BeaverMotion.py')))
check=rig['check']
# Authored targets, separate from any estimate of wild animal swimming speed.
PERIOD=.96
HAUL=1.44


def ease(a,b,x):
    t=min(1.,max(0.,(x-a)/(b-a)))
    return t*t*(3.-2.*t)


def orient(pitch=0.,yaw=0.,roll=0.):
    """Pitch local X, then yaw about Y, then roll about Z."""
    x,y,z=pitch*.5,yaw*.5,roll*.5
    cx,cy,cz=math.cos(x),math.cos(y),math.cos(z)
    sx,sy,sz=math.sin(x),math.sin(y),math.sin(z)
    return (sx*cy*cz-cx*sy*sz,cx*sy*cz+sx*cy*sz,
            cx*cy*sz-sx*sy*cz,cx*cy*cz+sx*sy*sz)


def channels(t,phase=0.,bank=False,amplitude=1.):
    """Sample once at any time. t=0 starts haul directly from the swim phase."""
    check(math.isfinite(t) and t>=0. and math.isfinite(phase),'invalid animation clock')
    check(amplitude in (1.,.7),'unmeasured stroke')
    u=min(t/HAUL,1.) if bank else 0.
    wave=2.*math.pi*((phase+t/PERIOD)%1.)
    arms=1.-ease(.04,.50,u)
    feet=1.-ease(.30,.93,u)
    tail=1.-ease(.45,1.,u)
    lift=math.sin(math.pi*ease(0.,.50,u))**2
    values={
        'neck1':orient(-.16*arms-.21*lift),
        'neck2':orient(.06*arms+.095*lift),
        'spine2':orient(-.14*lift),
        'spine_03':orient(.14*lift),
    }
    for side,sign in (('L',1.),('R',-1.)):
        # Stow front feet under chest. Release first and straighten ahead
        # of the hind recovery. End in the source neutral stance.
        values['clavicle.'+side]=orient(1.48*arms,0.,-.06*arms*sign)
        values['frontLwr.'+side]=orient(-1.55*arms)
        values['frontHorselink.'+side]=orient(-1.18*arms)
        # Open out on power, draw inward on recovery. Left and right are
        # half a stroke apart. The paddle supplies no propulsive kick.
        push=sign*math.sin(wave)
        sweep=sign*math.cos(wave)
        values['rearLeg.'+side+'_01']=orient(feet*(1.12+amplitude*.43*push),
                                            -sign*feet*(.15+.095*sweep))
        values['rearLwr.'+side]=orient(feet*(.18-.24*sweep))
        values['rearHorselink.'+side]=orient(feet*(-.27+.25*sweep))
        # Dorsiflex during recovery so toes clear the sole plane before
        # the last extension. Zero at both ends of the transition.
        fold=4.*feet*(1.-feet)
        values['rearLeg.'+side+'_04']=orient(feet*(.29+.28*sweep)-.52*fold)
        values['rearFoot.'+side]=orient(feet*(.26+.24*push))
    for i,(name,pitch) in enumerate(zip(rig['paddle'][:-1],(.41,-.14,-.105,-.105,-.12))):
        values[name]=orient(tail*pitch,tail*(.021*math.sin(wave-.25*i)+.035))
    return values


def motion(bank=False,phase=0.,amplitude=1.):
    """Complete loop or shore keys, ready for review at 50 samples per second."""
    end=HAUL if bank else PERIOD
    count=round(end*50)
    return [(end*i/count,channels(end*i/count,phase,bank,amplitude)) for i in range(count+1)]


def append_tracks(doc,binary,phase=.125,*,shoal=False):
    """Return a separate in-memory glTF description and a BIN suffix.

    The original keys, existing buffers and source file remain untouched.
    Do not give this seven-clip study to the five-clip importer.
    """
    from copy import deepcopy
    import struct
    copy=deepcopy(doc)
    nodes={n['name']:i for i,n in enumerate(copy['nodes'])}
    check(set(n['name'] for n in copy['animations'])=={'walk','run','idle','sit','sniff'},
          'start from exact land clips')
    size=copy['buffers'][0]['byteLength']
    check(size<=len(binary)<=size+3,'check source BIN')
    suffix=bytearray()
    def write(rows,width):
        while (size+len(suffix))%4:
            suffix.append(0)
        view=len(copy['bufferViews'])
        copy['bufferViews'].append(dict(buffer=0,byteOffset=size+len(suffix),byteLength=len(rows)*width*4))
        for row in rows:
            suffix.extend(struct.pack('<%df'%width,*row))
        accessor=dict(bufferView=view,componentType=5126,count=len(rows),type='SCALAR' if width==1 else 'VEC4')
        if width==1:
            accessor.update(min=[rows[0][0]],max=[rows[-1][0]])
        index=len(copy['accessors'])
        copy['accessors'].append(accessor)
        return index
    strokes=[('PaddleSurface',False,1.),('BankRecovery',True,1.)]
    if shoal:
        strokes.extend([('PaddleShoal',False,.7),('BankShoal',True,.7)])
    for name,bank,amplitude in strokes:
        clip=dict(name=name,samplers=[],channels=[])
        series=motion(bank,phase,amplitude)
        time=write([(t,) for t,_ in series],1)
        for key in sorted(series[0][1]):
            target=nodes[key]
            check(target in copy['skins'][0]['joints'] and 'rotation' not in copy['nodes'][target],
                  'rotation must start at identity')
            out=write([v[key] for _,v in series],4)
            clip['channels'].append(dict(sampler=len(clip['samplers']),target=dict(node=target,path='rotation')))
            clip['samplers'].append(dict(input=time,output=out,interpolation='LINEAR'))
        copy['animations'].append(clip)
    copy['buffers'][0]['byteLength']=size+len(suffix)
    return copy,bytes(suffix)


def inspect_tracks(doc,binary):
    # Read only the short suffix as animation data.
    result,suffix=append_tracks(doc,binary)
    offset=doc['buffers'][0]['byteLength']
    for view in result['bufferViews'][len(doc['bufferViews']):]:
        view['byteOffset']-=offset
    largest=0.
    for clip in result['animations'][-2:]:
        bank=clip['name']=='BankRecovery'
        expected=motion(bank,.125)
        for channel in clip['channels']:
            sampler=clip['samplers'][channel['sampler']]
            bone=doc['nodes'][channel['target']['node']]['name']
            values=rig['vectors'](result,suffix,sampler['output'])
            clock=rig['vectors'](result,suffix,sampler['input'])
            check(len(values)==len(clock)==len(expected),'packed length')
            for (t,pose),(at,),actual in zip(expected,clock,values):
                check(abs(t-at)<1.e-6,'packed time')
                largest=max(largest,math.dist(pose[bone],actual))
    check(largest<1.e-6 and len(doc['animations'])==5 and len(suffix)<65536,'packed rotation discrepancy')
    print('additional motion bytes',len(suffix),'quaternion error',largest)


def evaluate(path):
    doc,binary=rig['source'](path)
    inspect_tracks(doc,binary)
    nodes=doc['nodes']
    indices={node['name']:i for i,node in enumerate(nodes)}
    parent={c:i for i,node in enumerate(nodes) for c in node.get('children',[])}
    keys=set(channels(0.))
    check(keys<=indices.keys() and not {'hips','root'}.intersection(keys),'unexpected motion joint')
    check(all('rotation' not in nodes[indices[name]] for name in keys),'non-identity bind rotations')
    marks=rig['skin_samples'](doc,binary)
    def frame(values):
        check(set(values)==keys and all(abs(math.hypot(*q)-1.)<1.e-10 for q in values.values()),
              'track changed or invalid quaternion')
        m=rig['mats'](nodes,parent,{(indices[n],'rotation'):v for n,v in values.items()})
        return {k:rig['cm'](rig['apply'](m[j],(0.,0.,0.))) for k,j in rig['binding'].items()},m
    neutral,_=frame({k:(0.,0.,0.,1.) for k in keys})
    def difference(a,b):
        return max(math.dist(a[k],b[k]) for k in a)
    clearance=math.inf
    hind=[m for m in marks if m[0].startswith('rear.')]
    check(len(hind)>0,'missing rear pads')
    for i in range(16):
        phase=i/16
        begin=channels(0.,phase)
        check(difference(begin,channels(PERIOD,phase))<1.e-12,'swim seam')
        check(difference(begin,channels(0.,phase,True))<1.e-12,'shore entry seam')
        check(difference(neutral,frame(channels(HAUL,phase,True))[0])<1.e-9,'shore exit seam')
        h=1.e-5
        def velocity(bank):
            q=channels(h,phase,bank)
            return {k:tuple((a-b)/h for a,b in zip(q[k],begin[k])) for k in keys}
        check(difference(velocity(False),velocity(True))<1.e-6,'entry velocity discontinuity')
        for j in range(18,73,3):
            _,matrix=frame(channels(j/50,phase,True))
            clearance=min(clearance,min(q[2] for _,_,q in rig['deform'](hind,matrix)))
    print('hind sample minimum across start phases cm',clearance)
    check(clearance>=0.,'hind pad crosses the reference plane')
    for bank in (False,True):
        seq=motion(bank,.125)
        postures=[]
        low={}
        for t,values in seq:
            pose,m=frame(values)
            postures.append(pose)
            for name,_,point in rig['deform'](marks,m):
                low[name]=min(low.get(name,math.inf),point[2])
        def span(k,d):
            numbers=[p[k][d] for p in postures]
            return round(min(numbers),3),round(max(numbers),3)
        peak=max(difference(a,b) for a,b in zip(postures,postures[1:]))
        print('haul' if bank else 'swim','keys',len(seq),'joints',len(keys),'cm per step',round(peak,3),
              'height cm',{k:span(k,2) for k in (*rig['original']['PAWS'],'tail_tip','head')},
              'hind Y cm',span('rear_left',1),span('rear_right',1),
              'min surface cm',{k:round(v,3) for k,v in low.items()})
        check(min(low.values())>=0.,'reference plane crossing')
        if not bank:
            for i in range(24):
                check(abs(postures[i]['rear_left'][1]-postures[i+24]['rear_right'][1])<1.,
                      'asymmetric rear reach')
            for k in ('front_left','front_right'):
                check(span(k,2)[0]>neutral[k][2]+6.,'front paws not tucked')
        else:
            for name in ('front_left','front_right'):
                check(max(math.dist(p[name],neutral[name]) for p in postures[36:])<1.e-9,'moving front contact')
            check(difference(neutral,postures[-1])<1.e-9,'land handoff')
    print('PASS 16 phases, normalized rotations, land endpoint and loop')


if __name__=='__main__':
    evaluate(Path(sys.argv[1])/'Local'/'Fauna'/rig['file'])
