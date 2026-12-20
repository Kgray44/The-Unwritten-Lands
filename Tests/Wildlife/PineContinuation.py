"""Paired 101 / 451 preview suffix. Packs Core's FSample layout in memory.
No import, file output, registration, animation authority or review switch.
"""
import hashlib
import math
import struct
import PineCrossing as pc
import PineAttend as attend
import PineHomeCheck as test

np,home,walk,require=test.np,test.home,test.walk,test.require
ROLES=pc.ROLES+home.ROLES+attend.ROLES
BEGIN=math.fsum((pc.landing.FLIGHT_SECONDS,pc.landing.BRACE_SECONDS,*pc.spring.DURATION))
FORMAT=struct.Struct('<I10f')
# Match the previous controller payloads, including the original 128 ms brake.
PREFIX={24:(38,'6d3bdfe61c9cec3adcde23c0ce2b29522374bdba'),
        60:(95,'647e882df7daded2febc10365b5a85fef4b93694')}
LENGTHS=(home.SECONDS[0],*(home.SECONDS[1],)*4,home.SECONDS[2],attend.DURATION)
END=BEGIN+math.fsum(LENGTHS)
PIN=(751048,'26dda40bfb20fda4e6806313596f90799aad601612009adda032db3caac8c717',96,43,ROLES)


def encode(saddle=False):
    mesh,bind=test.setup()
    motions={k:lambda t,role=k:pc.landing.sample(bind,role,t)[0] for k in pc.landing.ROLES}
    motions.update({k:lambda t,role=k:pc.spring.pose(bind,role,t)[0] for k in pc.spring.ROLES})
    motions.update(home.actions(bind,0))
    if saddle:
        motions['SpireCatch']=lambda t:home.contact(bind,t,home.SADDLE)[0]
    motions.update(attend.actions(bind,home.SADDLE if saddle else home.PADS[0]))
    require(tuple(motions)==ROLES and len(set(ROLES))==11,'different preview roles')
    return home.land.stage['encode'](mesh,motions,'PineSquirrel','PineCoat','PineBody',rate=96)


class Link:
    def __init__(self,source):
        self.trail=test.Trail(source)
        xy=source[-1]
        self.zero=np.array((*xy(0.,0.),xy.z))*100.
        self.frame=np.array(xy.axes)
        require(np.linalg.det(self.frame)>.999999 and
                np.linalg.norm(self.frame@self.frame.T-np.eye(3))<1.e-9 and
                math.dist(self.zero+self.frame.T@home.spring.FINISH,self.trail.start)<.0001,
                'log origin differs from far landing')

    def segment(self,index,phase):
        require(0.<=phase<=1. and 0<=index<7,'outside measured return')
        if index==0:return self.trail.pivot(phase)
        if index<=4:return self.trail.bound(phase,index-1)
        return self.trail.rise(phase if index==5 else 1.)

    def packet(self,segment,t,side):
        require(side in (-1,1),'signed alert only')
        role=(6,7,7,7,7,8,9 if side<0 else 10)[segment]
        pos,f,_,n=self.segment(segment,t)
        # The root is 6.4 cm below the centre along the actual local up.
        # UE rotates this through the *fallen* basis even on the upright.
        local=self.frame@(pos-self.zero-6.4*n)
        return FORMAT.pack(role,t,*local,*(self.frame@f),*(self.frame@n))

    def tape(self,rate,side,*,contacts=False):
        require(type(rate) is int and rate in PREFIX,'unapproved sample clock')
        header=pc.crossing(rate)
        count,digest=PREFIX[rate]
        require(len(header)==count*FORMAT.size and hashlib.sha1(header).hexdigest()==digest and
                (count-1)/rate<BEGIN<=count/rate,'prefix or time origin')
        rows=[header]
        if contacts:
            # Comparison capture only. Quantize the duration of each clip
            # in the suffix, keeping all four plants on both capture grids.
            # Do not change a host clock, flight duration or resident route.
            steps={24:(12,4,4,4,4,7,3),60:(30,10,10,10,10,18,6)}[rate]
            for i,n in enumerate(steps):
                rows.extend(self.packet(i,j/n,side) for j in range(n))
            rows.append(self.packet(6,1.,side))
            require(len(rows)+count-1==math.ceil(END*rate)+1,'different capture length')
            return b''.join(rows)
        # Use the same absolute sample clock across the join. Do not
        # restart the new action at the next whole frame or duplicate a cut.
        for j in range(count,math.ceil(END*rate)):
            t=j/rate-BEGIN
            for i,length in enumerate(LENGTHS):
                if t<length:
                    rows.append(self.packet(i,t/length,side))
                    break
                t-=length
        # Hold the final four fixed grips while the existing preview retires.
        rows.append(self.packet(6,1.,side))
        require(len(rows)+count-1==math.ceil(END*rate)+1,'dropped sample')
        return b''.join(rows)
