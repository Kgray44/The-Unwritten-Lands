"""A six metre cut through broken turf. Pure metric surface data for Unreal.

Model intact root plates, clods piled at their edges, subordinate roots
and the occasional run of embedded stones. Coordinates and heights in mm.
Reflectance contains no directional illumination or occlusion.
"""
from hashlib import sha256
import json
from pathlib import Path
import struct

import numpy as np

if __package__:
    from . import Bake
else:
    import Bake

N, SPAN, SEED = 1024, 6400., 7110403
MM = SPAN/N
NAME = "T_Sod_Field.tga"
mix,smooth,sat = Bake.mix,Bake.smooth,Bake.sat


class Soil(Bake.Tile):
    def __init__(self):
        super().__init__(SEED,N)
        self.mm = MM
        self.features = {}
        f = self.noise
        # Raised ground holds connected root mats. Long denuded margins
        # follow an oblique, wandering drainage fabric. The turf is torn
        # into little rafts by decay and animal traffic.
        v = self.v+.055*f(4)+.014*f(14)+.0042*f(43)
        season = .49*f(7,14,self.u,v)+.36*f(12,39,self.u,v)+.26*f(18)
        clay = .56*f(23)+.33*f(44)+.23*f(93)
        crumbs = .54*f(110)+.45*f(211)+.27*f(418)
        grit = .64*f(337)+.24*self.grains()
        tear = .22*clay+.19*crumbs+.081*grit
        mat = smooth(-.12,.17,season+tear)
        face = smooth(-.23,.29,clay+.41*crumbs-.37*season)
        self.mat,self.clay,self.crumbs,self.grit = mat,clay,crumbs,grit
        self.z = 9.4*season+17.*(mat-.5)+9.*(face-.5)+6.5*clay+4.7*crumbs+1.63*grit
        self.value = .79+.29*mat+.14*face+.12*clay+.16*crumbs+.19*grit+.08*f(51)

    def patch(self,key,centre,angle,a,b,margin):
        # Oriented, periodic support containing bend and boundary damage.
        self.features[key] = self.features.get(key,0)+1
        c,s = np.cos(angle),np.sin(angle)
        rx = int((abs(c)*a+abs(s)*b+margin)/MM+2.)
        ry = int((abs(s)*a+abs(c)*b+margin)/MM+2.)
        assert 2*max(rx,ry)<N
        x,y = centre/MM-.5
        i = np.arange(round(x)-rx,round(x)+rx+1)
        j = np.arange(round(y)-ry,round(y)+ry+1)
        dx,dy = (i[None,:]-x)*MM,(j[:,None]-y)*MM
        return np.ix_(j%N,i%N),c*dx+s*dy,-s*dx+c*dy

    def aggregate(self):
        rnd = self.rng.uniform
        # Fractured packets of loam. Break each pile into a few relatively
        # large slabs and a longer tail of crumbled material below the rim.
        for _ in range(410):
            centre = rnd(0.,SPAN,2)
            theta = rnd(-np.pi,np.pi)
            for j in range(self.rng.integers(5,18)):
                a = rnd(56.,136.) if j<2 else 13.+67.*rnd()**2
                b = a*rnd(.37,.97)
                offset = self.rng.normal(0.,103.,2)
                ij,u,v = self.patch("peds",centre+offset,theta+self.rng.normal(0.,.57),a,b,.6*a)
                c,g = self.crumbs[ij],self.grit[ij]
                x,y = u/a,v/b
                rim = np.maximum(np.hypot(x+.13*y,y),np.maximum(.91*x-.78*y,-.53*x-.96*y)+rnd(-.27,.18))
                d = rim+.29*c+.127*g+.14*self.clay[ij]
                cap = 1.-smooth(.73,1.13,d)
                rise = cap*min(17.,.34*b)*(.48+.42*sat(1.-d)+.20*g)
                self.z[ij] += rise*sat(1.-.047*np.maximum(0.,self.z[ij]))
                pigment = rnd(.58,1.26)+.33*c+.18*g
                self.value[ij] = mix(self.value[ij],pigment,.84*cap)

    def stone(self):
        rnd = self.rng.uniform
        for _ in range(123):
            centre = rnd(0.,SPAN,2)
            theta = rnd(-np.pi,np.pi)
            for _ in range(self.rng.integers(3,15)):
                a = 13.+rnd()**3*90.
                b = a*rnd(.45,.96)
                ij,u,v = self.patch("embedded",centre+self.rng.normal(0.,129.,2),
                                    theta+self.rng.normal(0.,.9),a,b,.46*a)
                x,y = u/a,v/b
                c = self.crumbs[ij]
                rim = np.maximum(np.hypot(x,y),np.maximum(.91*x-.78*y,-.64*x-.87*y)+rnd(-.31,.11))
                rim = np.maximum(rim,np.abs(.33*x+.79*y-.28))
                d = rim+.087*c+.047*self.grit[ij]
                mask = (1.-smooth(.78,1.06,d))*(1.-.53*self.mat[ij])
                crown = np.minimum(1.-.41*x-.24*y,1.6*(1.-sat(d*d)))
                bed = self.z[ij]
                z = bed.mean()+min(29.,.58*b)*(.28+.72*crown)+1.7*c
                wet = smooth(-5.,3.,z-bed)
                self.z[ij] = mix(bed,z,mask*wet)
                self.value[ij] = mix(self.value[ij],rnd(.78,1.72)+.21*c+.13*self.grit[ij],mask*wet)

    def runners(self):
        # Woody cords shrink along their exposed span. Fork at a shared
        # centreline, disappear into the humus, and avoid regular straight cuts.
        rnd = self.rng.uniform
        def cord(p,angle,length,radius,fork):
            a = length*.5
            c,s = np.cos(angle),np.sin(angle)
            axial,across = np.array([c,s]),np.array([-s,c])
            bend,wave = rnd(-.22,.22)*a,rnd(-.067,.067)*a
            ij,u,v = self.patch("runners",p+a*axial,angle,a,radius,abs(bend)+abs(wave)+radius)
            t = sat(.5+.5*u/a)
            def skew(s):
                return bend*4.*s*(1.-s)+wave*np.sin(4.*np.pi*s)
            thickness = radius*(1.-.69*t)
            d = np.abs(v-skew(t))/thickness+.13*self.crumbs[ij]
            ends = smooth(0.,.11,t)*(1.-smooth(.76,1.,t))
            profile = np.sqrt(sat(1.-d*d))*ends
            rise = np.minimum(17.,thickness*1.24)*profile
            self.z[ij] += rise*sat(1.-.046*np.maximum(self.z[ij]-9.,0.))
            self.value[ij] = mix(self.value[ij],rnd(.97,1.51)+.24*self.grit[ij],profile)
            if fork:
                k = rnd(.16,.51)
                start = p+axial*(length*k)+across*skew(k)
                cord(start,angle+rnd(.27,1.13)*self.rng.choice([-1,1]),length*.56,radius*.74,False)
        for _ in range(184):
            cord(rnd(0.,SPAN,2),rnd(-np.pi,np.pi),rnd(194.,830.),rnd(7.,19.),True)

    def build(self):
        self.aggregate()
        self.stone()
        self.runners()
        z = 44.*np.tanh((self.z-self.z.mean())/44.)
        # A centered derivative through the real relief. Encode the slopes
        # as a unit upper hemisphere. B is the linear dry value multiplier
        # divided by two, A is height in +/-48 mm, both independent of light.
        du,dv = [(np.roll(z,-1,k)-np.roll(z,1,k))/(2*MM) for k in (1,0)]
        inv = 1./np.sqrt(1.+du*du+dv*dv)
        value = self.value/self.value.mean()
        pack = np.stack((.5-.5*du*inv,.5-.5*dv*inv,.5*value,.5+z/96.),axis=-1)
        if not np.isfinite(pack).all() or (pack[:,:,2]<=0.).mean()>.001:
            raise ValueError("Invalid soil field")
        return np.rint(255*sat(pack)).astype(np.uint8)


def bake():
    folder = Bake.DEST/"Sod"
    if folder.exists():
        raise FileExistsError(folder)
    soil = Soil()
    rgba = soil.build()
    data = struct.pack("<BBB9xHHBB",0,0,2,N,N,32,40)+rgba[:,:,[2,1,0,3]].tobytes()
    info = {"name":NAME,"seed":SEED,"size_px":N,"width_mm":SPAN,"numpy":np.__version__,
            "fields":["unit normal X","unit normal Y","linear dry multiplier / 2","height +/-48 mm"],
            "origin":"The Unwritten Lands original V4 matted soil, broken clods, stones and roots",
            "features":soil.features,"bytes":len(data),"sha256":sha256(data).hexdigest(),
            "sources":{p.name:sha256(p.read_bytes().replace(b"\r",b"")).hexdigest()
                       for p in (Path(__file__),Path(Bake.__file__))}}
    folder.mkdir(parents=True,exist_ok=False)
    with (folder/NAME).open("xb") as f:
        f.write(data)
    with (folder/"bake.json").open("x",encoding="utf-8") as f:
        f.write(json.dumps(info,indent=2)+"\n")
    print(json.dumps(info))
    print("channels p05/50/95",np.percentile(rgba,[5,50,95],axis=(0,1)))


if __name__=="__main__":
    bake()
