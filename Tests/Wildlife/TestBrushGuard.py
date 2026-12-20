"""Den149F early pivot. Independent replay against a real 24 Hz stop and support.
Usage: TestBrushGuard.py Den149F.log Offers.csv WildwoodMixedCm.bin
Also require InstalledWalk.py on the source run in Core. No game writes.
"""
from pathlib import Path
import math
import re
import sys

import BrushGuard as b
import BrushGuardImport as trial
import RefugeGrade as grade
from RefugeGrade import np

require = b.require
KEY = b.refuge['KEY']
EVENT = 10167019767438754
RATE = b.RATE


def replay(text):
    def only(pattern):
        hits = re.findall(pattern,text)
        require(len(hits)==1, 'expected once '+pattern)
        return hits[0]
    event = rf'key={KEY} generation=(\d+) clock=([\d.]+) '
    generation, start = only('WILDS_WALK event=turn '+event)
    stamp, restart = only('WILDS_WALK event=clear '+event)
    require(stamp==generation, 'travel during hold')
    a, stop = map(float,only(rf'WILDS_EXIT_HOLD key={KEY} generation={stamp} previous=([\d.]+) '
                             r'clock=([\d.]+) along=-0.52000 .*?held_cm=0.00000 visitors=1\b'))
    start, restart = map(float,(start,restart))
    require(abs(a-start-2./24.)<.00051 and abs(stop-a-1./24.)<.00001 and
            restart-stop>3.5, 'different interruption')
    tick = round((restart-a)*24.)
    require(abs(restart-a-tick/24.)<.00051, 'unmatched clock')
    seat = rf'key={KEY} id={EVENT} phase=4 clock=([\d.]+) '
    point = r'X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+)'
    legs = re.findall('WILDS_WARREN '+seat+'from='+point+' to='+point,text)
    require(len(legs)==2 and legs[0][1:]==legs[1][1:] and
            [float(row[0]) for row in legs]==[start,restart], 'moved between attempts')
    x,y,z,u,v,w = map(float,legs[0][1:])
    require(abs(math.hypot(u-x,v-y)-107.)<.003, 'wrong exit')
    poses = {}
    for row in re.findall(r'WILDS_PATH kind=5 id=2218310907 time=([\d.]+) '
                          r'xyz=([-\d.]+),([-\d.]+),([-\d.]+) valid=1 ',text):
        time,px,py,pz = map(float,row)
        step = round((time-a)*24.)
        if -2<=step<=tick+17:
            require(step not in poses and abs(time-a-step/24.)<.00002, 'wrong cadence')
            poses[step] = (px,py,pz)
    require(len(poses)==tick+20,'missing pose')
    for i,(px,py,pz) in poses.items():
        phase = min(1.,max(0.,((i-tick)/24.-.26)/.43))
        f = b.smooth(phase)
        require(math.dist((px,py),(x+f*(u-x),y+f*(v-y)))<=.012, 'host travel mismatch')
        if phase==0.:
            require(pz==poses[0][2], 'planted height changed')
    print('logged poses',len(poses),'to accepted exit',a,'restart tick',tick)


def held_out(m):
    count, least = 0, 100.
    for degrees in (-180.,180.):
        for cut in (.031,.14,.224,.34,.455,.5,.625,.742,.827,.93,.973):
            for fn in (b.brace,b.finish):
                for i in range(54):
                    _,anchors,reach,_ = fn(m,i/53.,cut,degrees)
                    require(sum(a[2] for a in anchors.values())>=2 and
                            all(a[1]>=0. for a in anchors.values()),'lost stance')
                    count += 1
                    least = min(least,reach)
    require(least>.2,'leg reach')
    print('held out',count,'reach mm',10*least)


def inspection(body, role, t, pose, m):
    sign = -180. if role.endswith('Left') else 180.
    fn = b.brace if role.startswith('Brace') else b.finish
    _,anchors,margin,yaw = fn(m,t,b.CUT,sign)
    require(margin>.2 and sum(a[2] for a in anchors.values())>=2,'stance')
    c,s = math.cos(yaw),math.sin(yaw)
    rot = np.array([[c,s,0.],[-s,c,0.],[0.,0.,1.]])
    worst = rigid = 0.
    for paw,(angle,_,plant) in anchors.items():
        if not plant:
            continue
        origin,axes = pose[paw]
        for extension in (0.,1.9):
            # Compare two fixed points to catch heel rotation at a fixed toe.
            offset = np.array([extension,0.,0.])
            rest = m.bind[paw]+offset
            want = rest @ np.array([[math.cos(angle),math.sin(angle),0.],
                                     [-math.sin(angle),math.cos(angle),0.],[0.,0.,1.]])
            actual = (origin+offset@axes) @ rot
            worst = max(worst,math.dist(want,actual))
            rigid = max(rigid,math.dist(want,rest@rot))
    return body.vertices(pose)@rot, grade.SIZE*worst, grade.SIZE*rigid


def inspect(offers, terrain):
    fixed, _, length, edges, limits = grade.support(offers,terrain)
    raw = b.study()
    audit = trial.Guard(raw)
    src = audit.src
    body = grade.Body(src)
    decoded = {n:(tracks,mat) for n,tracks,mat in trial.angles['decode'](raw)}
    def at(name,t):
        return trial.previous['evaluate'](*decoded[name],src[-1],t)
    for name,t,pose in trial.review['frames'](b.LABEL,src):
        audit.frame(name,t,pose)
    print(audit.complete(at,src[-1]))
    m = b.brush['build']()
    held_out(m)
    # Two rendered points per planted paw, all weighted vertices, all
    # stored times and half intervals. Include a conservative chord guard
    # for the full 180-degree pivot even on the shorter remaining turn.
    upright = fixed[:2] - (fixed[:2]@grade.UP)[:,None]*fixed[2]/fixed[2,2]
    planes = np.vstack((fixed[2],-fixed[2],fixed[1],-fixed[1],-fixed[0],fixed[0],edges,
                        upright[0],-upright[0],upright[1],-upright[1]))
    offsets = np.array([0.,50.,24.,24.,87.,75.,*limits,75.,87.,24.,24.])
    norms = np.linalg.norm(planes,axis=1)
    origin = fixed[0]*(52.*length)+grade.UP*.12
    for role in b.ROLES[3:7]:
        err = grade.bounds(src,'Pivot',decoded[role][0],body.reach,length)
        best = np.full(len(planes),1.e6)
        slip = rigid = 0.
        for i in range(2*RATE+1):
            t = i/(2*RATE)
            cloud, drift, old = inspection(body,role,t,at(role,t),m)
            slip, rigid = max(slip,drift),max(rigid,old)
            guard = .001+(max(err[max(0,(i-1)//2)],err[min(RATE-1,i//2)])-.001)/4.
            world = cloud@fixed+origin
            best = np.minimum(best,((world@planes.T).min(axis=0)+offsets)/norms-guard)
        print(role,'rigid and solved drift mm',10*rigid,10*slip,
              'floor and side mm',10*best[0],10*min(best[2:4]),'minimum mm',10*min(best))
        require(min(best)>.092 and slip<.005 and rigid>1., 'planted contact or clearance')



def controls(text):
    """An almost identical timeline must not silently reuse these clips."""
    tag = f'WILDS_EXIT_HOLD key={KEY}'
    old = re.search(re.escape(tag)+r' .*?previous=([\d.]+) clock=([\d.]+)',text)
    require(old is not None, 'no departure check')
    line = old[0]
    skew = line.replace(old[1],f'{float(old[1])+1./24.:.6f}').replace(
        'clock='+old[2], f'clock={float(old[2])+1./24.:.6f}')
    clock = f'{float(old[1]):.5f}'
    mark = f'WILDS_PATH kind=5 id=2218310907 time={clock} '
    require(mark in text,'missing accepted sample')
    def refuse(call):
        try:
            call()
        except ValueError:
            return
        raise ValueError('missed adverse control')
    for wrong in (text.replace(line, skew, 1),text.replace(mark, 'missing ', 1),
                  text.replace('along=-0.52000 gap=', 'along=-0.42000 gap=',1),
                  text.replace(mark,mark.replace('2218310907','2218310908'),1)):
        require(wrong!=text,'missing mutation')
        refuse(lambda:replay(wrong))
    joints = {'front_left':((0.,0.,0.),((1.,0.,0.),(0.,1.,0.),(0.,0.,1.)))}
    drift = {'front_left':((.056,0.,0.),joints['front_left'][1])}
    refuse(lambda: trial.review['compare'](joints,drift,{'front_left':1.},.055))
    for u in (-1.,0.,1.,math.nan):
        refuse(lambda:b.finish(None,0.,u,180.))
    print('refused timeline 4, evaluated pose 1, cuts 4')


if __name__=='__main__':
    log,offers,terrain = map(Path,sys.argv[1:])
    first = log.read_text(errors='replace').split('VALLEY_GENESIS recipe=8')[1]
    replay(first)
    controls(first)
    inspect(offers,terrain)
