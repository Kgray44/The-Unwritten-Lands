"""Rotate only the imported neck subtree over measured Wildwood ground."""
from pathlib import Path
import sys
import RabbitSoles as rabbit
from RabbitSoles import np


class Browsing(rabbit.Skin):
    yaw=0.

    def skin(self,angles):
        cloud,a,b=super().skin(angles)
        # Apply the new local yaw after parent pitch, before skin blending.
        pivot=a['neck']*self.bone['neck']+b['neck']
        yaw=self.yaw
        c,s=np.cos(yaw),np.sin(yaw)
        turned={'neck'}
        for i,name in enumerate(self.order):
            if self.above.get(name) in turned:
                turned.add(name)
            if name not in turned:
                continue
            j,slot=np.where((self.joints==i)&(self.w>0.))
            x=(a[name][:,None]*self.u[slot]+(b[name]-pivot)[:,None]).real
            y=self.points[slot,1]
            w=self.w[j,slot]
            cloud[:,slot,0]+=w*((c-1.)*x-s*y)
            cloud[:,slot,1]+=w*(s*x+(c-1.)*y)
        assert {'jaw','nose','head','ear_left','ear_right'}<=turned
        return cloud,a,b


def test(glb,grid,log):
    ground=rabbit.Floor(grid)
    phases=np.linspace(0.,2.,29)
    stops=[(.94+.12*rabbit.seed(member),leg[3]+leg[4],leg[5]+leg[6])
           for _,member,legs in rabbit.residents(log) for leg in legs]
    assert stops
    for bits in [8,16]:
        body=Browsing(glb,bits)
        minimum=jaw=np.inf
        for angle in [0.,-.17,.17,-.34,.34]:
            body.yaw=angle
            skin,lift=body.pose(phases*0.,feed=1.,beat=phases)
            if angle==0.:
                base=skin.copy()
            else:
                for paw in body.pads.values():
                    assert np.array_equal(base[:,paw],skin[:,paw])
                assert np.array_equal(base[:,:,2],skin[:,:,2])
            for size,end,yaw in stops:
                _,gap=ground.apply(skin*size,np.broadcast_to(end,(len(phases),2)),
                                   np.full(len(phases),yaw),lift)
                minimum=min(minimum,gap.min())
                jaw=min(jaw,gap[:,slice(*body.art.parts['jaw'])].min())
        assert minimum>0. and jaw>1.
        print(bits,'bit',len(stops),'stops',len(stops)*5*len(phases),'poses',
              'minimum bed and jaw clearance mm',round(minimum*10,5),round(jaw*10,5))


if __name__=='__main__':
    test(*map(Path,sys.argv[1:]))
