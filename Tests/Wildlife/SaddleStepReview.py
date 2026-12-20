"""Supplement PineCrossing's existing reader. No importer, registration or save."""
import math
import PineCrossing as crossing
import SaddleStep as step

review=crossing.review
require=step.base.require
LABEL='PineStep'
PIN=(915960,'c724b42852973e9c3f74600a887b0fdde851a048e9c2993fc404a5233d505b9b',
     96,43,crossing.RETURN_ROLES+step.EXTRA)


class Audit(crossing.ReturnAudit):
    def __init__(self):
        super().__init__()
        self.bind=step.esc['binding'](step.esc['art']['build']())
        self.reset_step()

    def reset_step(self):
        self.more=self.worst=self.count=0
        self.exits={}
        self.locks=set()

    def grip(self,role,u,bones):
        t=u if role==step.ROLE else 1.
        _,anchors,slack=step.pose(self.bind,t)
        require(len(anchors)>=2 and slack>1.,'unsupported authored step')
        for k,(station,x,z,y) in anchors.items():
            self.locks.add((k,station))
            for name,reach in [(k,0.),('claw_'+k,1.94)]:
                expected=(x+reach-step.travel(t),y,z-step.RAD)
                error=math.dist(expected,bones[name][0])
                require(error<.015,'moving pad or digit '+name)
                self.worst=max(self.worst,error)
                self.count+=1

    def frame(self,role,u,bones):
        if role in crossing.RETURN_ROLES:
            require(not self.more,'unexpected old role')
            return super().frame(role,u,bones)
        require(self.extra==485 and self.more<291 and
                (role,u)==(step.EXTRA[self.more//97],(self.more%97)/96.),'wrong ascent sequence')
        if u in (0.,1.):
            self.exits[role,u]=bones
        self.grip(role,u,bones)
        self.more+=1

    def finish_step(self,sample,reach):
        require(self.more==291 and len(self.exits)==6 and len(self.locks)==22,'missing bark step')
        all_poses={**self.ends,**self.exits}
        pairs=[(role,step.ROLE) for role in crossing.RETURN_ROLES[8:]]
        pairs.extend((step.ROLE,role) for role in step.EXTRA[1:])
        pairs.extend((a,b) for a in step.EXTRA[1:] for b in step.EXTRA[1:])
        gap=max(review['compare'](all_poses[a,1.],all_poses[b,0.],reach,.015) for a,b in pairs)
        for j in (1,9,15,22,26,30,38,41,48,54,65,69,78,84,93):
            u=(j+.5)/96.
            self.grip(step.ROLE,u,sample(step.ROLE,u))
        summary=(f'step_keys={self.more} stations={len(self.locks)} anchors={self.count} '
                 f'climb_join_cm={gap:.6f} climb_pad_cm={self.worst:.6f}')
        self.reset_step()
        return summary

    def complete(self,sample,reach):
        result=self.finish_step(sample,reach)
        return super().complete(sample,reach)+' '+result


def select():
    require(review['STUDIES'].get(LABEL,PIN)==PIN,'conflicting staged study')
    review['STUDIES'][LABEL]=PIN
    return LABEL,Audit()
