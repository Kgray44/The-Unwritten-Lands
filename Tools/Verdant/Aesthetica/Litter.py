"""Original Wildwood leaf, needle, thatch and humus relief. All distances in mm.

Each cell has its own periodic boundary. The apron is copied after normals
and occlusion so both sides of a wrap have identical filter footprints.
Run with Python + NumPy. Never imports photography or Unreal content.
"""
from hashlib import sha256
import json
from pathlib import Path
import struct

import numpy as np

if __package__:
    from . import Bake
    from .Bake import sat, smooth, mix, colour
else:
    import Bake
    from Bake import sat, smooth, mix, colour

N, BORDER, MM = 960, 32, .875
CELL = N+2*BORDER
WIDTH = MM*N
TYPES = ("Hay", "Spruce", "Hardwood", "Humus")
SEED = 186033
# Local dry tissue targets agreed with the tree artist. Linear reflectance.
OCHRE = [.31, .143, .041]
STRAW = [.33, .212, .084]
NEEDLE = [.123, .073, .028]
BIRCH = [.41, .324, .212]
ROT = [.091, .045, .019]
UMBER = [.114, .055, .021]


class Forest(Bake.Tile):
    def __init__(self, kind):
        super().__init__(SEED+TYPES.index(kind), N)
        self.kind = kind
        self.mm = MM
        self.features = {}
        self.random = self.rng.uniform
        # Aggregate, hummock, crumbs and individual soil grains. Preserve
        # the larger relief under new debris and bury it in low pockets.
        f = self.noise
        self.hummock = f(5)+.38*f(13)
        clods = .65*f(29)+.43*f(61)
        self.clods = clods
        self.crumb = .68*f(99)+.37*f(204)+.22*f(381)
        self.grit = .60*f(357)+.33*self.grains()
        self.mass = sat(.43+.43*self.hummock+.59*clods+.28*self.crumb)
        self.z = 2.25*self.hummock+2.12*clods+1.46*self.crumb+.46*self.grit
        self.rough = .82+.057*self.grit+.08*self.crumb
        self.rgb = colour([.028,.016,.009], [.115,.071,.038], self.mass)
        if kind=="Hay":
            self.rgb *= np.array([1.18,1.46,1.06],np.float32)
        if kind=="Humus":
            self.rough -= .083
            self.rgb *= np.array([.77,.89,.92],np.float32)
        self.rgb *= np.maximum(.44,1.+.37*self.crumb+.4*self.grit)[...,None]
        self.q = np.array([*self.random(0,WIDTH,2)])
        self.angle = self.random(-np.pi,np.pi)

    def group(self):
        self.q = self.random(0,WIDTH,2)
        self.angle = self.random(-np.pi,np.pi)

    def patch(self, length, width, bend=0., centre=None, angle=None, spread=86.):
        """Small oriented rectangle with a margin for antialiasing and bend."""
        if centre is None:
            centre = self.q+self.rng.normal(0.,spread,2)
        if angle is None:
            angle = self.angle+self.rng.normal(0.,.82)
        c,s = np.cos(angle),np.sin(angle)
        a,b = .5*length,.5*width+abs(bend)
        r = int((abs(c)*a+abs(s)*b)/MM+2.5)
        t = int((abs(s)*a+abs(c)*b)/MM+2.5)
        assert 2*max(r,t)<N
        x,y = centre/MM-.5
        i = np.arange(round(x)-r,round(x)+r+1)
        j = np.arange(round(y)-t,round(y)+t+1)
        dx,dy = (i[None,:]-x)*MM,(j[:,None]-y)*MM
        u = c*dx+s*dy
        v = -s*dx+c*dy
        return np.ix_(j%N,i%N),u,v-bend*(1.-(u/a)**2)

    def deposit(self, label, ij, mask, raised, rgb, rough, settle=.15):
        # Compress underlying grains where a lamina or woody splinter
        # bridges them. Keep the long soil wave and previous solid pieces.
        cover = mask[...,None]
        self.rgb[ij] = mix(self.rgb[ij],rgb,cover)
        self.rough[ij] = mix(self.rough[ij],rough,mask)
        h = self.z[ij]
        self.z[ij] = h+mask*(raised-settle*self.grit[ij]-.10*np.maximum(0.,h-4.))
        self.features[label] = self.features.get(label,0)+1

    def stones(self):
        rnd = self.random
        for _ in range(54):
            self.group()
            for _ in range(int(rnd(12,38))):
                length = 2.4+32.*rnd()**4.6
                width = max(1.4,length*rnd(.38,.96))
                ij,u,v = self.patch(length,width,spread=44.)
                x,y = 2.*u/length,2.*v/width
                grain,crumb = self.grit[ij],self.crumb[ij]
                d = np.maximum(np.hypot(x,y)+.11*crumb,
                               np.maximum(.93*x-.84*y,.59*y+.71*x)-rnd(-.08,.33))
                d = np.maximum(d,np.abs(x*.74+y*.46+.25))
                rim = d+.066*grain
                # Abraded crown bounded by planar contacts and a chipped rim.
                pore = smooth(.36,.94,-grain-.26*crumb)
                lift = np.minimum(sat(1.-rim**2)**.58,.88+.14*x-.22*y)
                raised = .31+min(6.,.35*width)*lift-.36*pore
                pebble = mix(np.array([.064,.059,.052]),np.array([.249,.233,.20]),rnd()**1.8)
                if rnd()<.29:
                    pebble *= [.84,.93,1.14]
                tint = pebble*(1.+.13*grain-.49*pore+.16*crumb)[...,None]
                mask = smooth(-.59,.59,.5*width*(1.-rim))*smooth(0.,.65,raised)
                self.deposit("stone",ij,mask,raised,tint,rnd(.51,.80)+.11*pore,.4)

    def twig(self, root=False):
        rnd = self.random
        length = rnd(125.,375.) if root else rnd(41.,223.)
        width = rnd(8.,21.) if root else rnd(2.5,9.)
        ij,u,v = self.patch(length,1.5*width,rnd(-.092,.092)*length)
        x = u/length+.5
        grain,crumb = self.grit[ij], self.crumb[ij]
        y = 2.*v/(width*(1.13-.53*sat(x)))
        d = np.minimum(np.minimum(x,1.-x)*length+1.2*crumb,.5*width*(1.-np.abs(y))+.4*grain)
        split = smooth(.39,.92,np.sin(3.3*v+.04*u+crumb)*.83-.19*grain)
        roll = np.sqrt(sat(1.-y*y))
        h = (.53+.53*roll-.16*split)*min(6.2,.69*width)
        bark = [.132,.086,.060] if root else mix(np.array(ROT),np.array(UMBER),rnd())
        cut = smooth(2.2,.42,(1.-x)*length+.91*crumb)
        hue = colour(bark,STRAW,cut)
        hue *= np.clip(.95+.25*crumb-.27*split+.13*grain,.43,1.56)[...,None]
        mask = smooth(-.52,.55,d)
        if root:
            # Taper into the substrate at both ends, with dirt in the grooves.
            mask *= smooth(.06,.21,x)*smooth(.96,.64,x)*smooth(-.1,1.,roll+.53*self.mass[ij])
        self.deposit("root" if root else "twig",ij,mask,h,hue,.74+.07*crumb+.055*grain,.26)

    def bark(self):
        rnd = self.random
        length = rnd(10.,80.)
        width = length*rnd(.11,.46)
        ij,u,v = self.patch(length,width*1.4,rnd(-.09,.09)*length)
        x,y = 2.*u/length,2.*v/width
        grain,crumb = self.grit[ij],self.crumb[ij]
        dry = rnd()<(.18 if self.kind=="Hardwood" else .07)
        wedge = np.abs(y+.28*np.sin(3.*x)+.14*crumb)+.57*x*x
        tear = np.abs(x+rnd(-.31,.31)*y)+.23*crumb+.13*grain
        d = np.maximum(wedge,tear)+.21*crumb+.076*grain
        curl = sat(y*y)
        # Short transverse lenticels on birch. Fissures in decomposed
        # conifer bark run with the grain and split near the broken tips.
        if dry:
            line = np.sin(rnd(.39,1.12)*u+.087*v+.23*grain+.32*crumb)
            stripe = smooth(.48,.91,line*(.37+.88*crumb))
        else:
            line = np.sin(rnd(1.,2.9)*v+.13*u+.81*crumb)
            stripe = smooth(.13,.81,line*(.57+.59*grain))
            d += .33*stripe*np.abs(x)
        hue = colour(ROT,BIRCH if dry else UMBER,sat(rnd(.13,.91)-.76*stripe+.31*crumb))
        hue *= np.clip(.94+.38*crumb+.23*grain-.37*stripe,.29,1.44)[...,None]
        h = .61+.088*width*curl+.21*grain-.53*stripe
        self.deposit("bark",ij,smooth(1.04,.73,d),h,hue,.71+.094*crumb+.093*grain)

    def leaf(self, maple, old):
        # Midrib along u. Side lobes radiate from the petiole of the maple
        # and run in opposing pairs up the paper birch central rib.
        rnd = self.random
        length = rnd(70.,130.) if maple else rnd(50.,90.)
        ij,u,v = self.patch(1.68*length,1.86*length,rnd(-.056,.056)*length,spread=127.)
        x = u/length+.31
        y = v/length*rnd(.97,1.23)
        y += rnd(-.064,.064)*x*x
        a = np.abs(y)
        grain,crumb = self.grit[ij],self.crumb[ij]
        radius = np.hypot(x,y)
        # Distinct lobe lengths, a pair of short lower leaflets, recurved
        # tips and a wing of coarse teeth either side of each major rib.
        if maple:
            angle = np.abs(np.arctan2(y,x)+.028*np.sin(7.*x+3.*y))
            rays = [0.,.14,.29,.34,.50,.66,.79,.92,1.05,1.12,1.26,1.45,1.59,1.68,1.91,2.13]
            outline = [1.,.68,.72,.46,.51,.63,.89,.55,.61,.37,.42,.56,.32,.20,.235,.08]
            scale = np.array(outline)*rnd(.93,1.05,len(outline))
            scale[0] = 1.
            blade = (np.interp(angle,rays,scale,right=0.)-radius)*length
            blade += .95*np.sin(angle*59.+.33*grain)+.68*crumb
            branch = np.minimum.reduce((a,np.abs(.71*x-.70*a),np.abs(.99*x-.12*a)))*length
            vein = smooth(1.04,.15,branch)*sat(1.27-radius)
            fold = np.maximum(0.,1.-branch/(length*.18))**2
            side = radius-.51*branch/length
        else:
            t = sat(x)
            edge = .80*t**.51*(1.-t)**.89
            blade = np.minimum((edge-a)*length,np.minimum(x,1.-x)*length)
            blade += .76*np.sin(97.*x+3.*y+.25*grain)+.77*crumb
            vein = smooth(1.17,.23,a*length)*sat(1.3-x)
            fold = np.maximum(0.,1.-a*4.2)**2
            side = x-a*(.63+.32*t)-.17*a*a
        rib = np.abs(np.sin((side+.006*crumb)*np.pi*rnd(7.3,10.6)))
        minor = smooth(.39,.055,rib)*smooth(1.9,5.,blade)*(1.-vein)
        skeleton = sat(vein+.66*minor)
        stalk = smooth(.79,.18,a*length)*smooth(-.21,-.18,x)*smooth(.022,.0,x)
        # Fungal spots, translucent rot through the blade and a frayed edge.
        decay = rnd(.49,.92) if old else rnd(.04,.24)
        stain = .58*crumb+.21*grain+.63*self.clods[ij]
        damage = smooth(.045,.28,decay-.57-.64*stain-.47*skeleton)
        freckles = smooth(.51,.87,stain)
        opacity = smooth(-.58,.72,blade-2.33*decay*damage)
        mask = np.maximum(stalk,opacity*(1.-damage))
        dry = mix(np.array(UMBER),np.array(OCHRE),rnd()) if old else mix(np.array(OCHRE),np.array(STRAW),rnd(.0,.71))
        if not old and rnd()<.21:
            dry *= [.53,.81,.69]
        hue = colour(ROT,dry,sat(1.-decay+.31*stain-.29*freckles))
        hue *= np.clip(.89+.43*skeleton+.18*grain+.17*crumb-.28*damage+.14*stalk,.32,1.83)[...,None]
        curl = (1.-smooth(0.,length*.23,blade))*(.68+.54*np.sin(14.*x+8.*y))
        crinkle = .28*np.sin(26.*x+19.*y+.38*crumb)
        raised = .28+.72*skeleton+.34*fold+(.39+1.64*curl+crinkle)*(1.-.80*decay)
        self.deposit(("old " if old else "young ")+("maple" if maple else "birch"),
                     ij,mask,raised,hue,.63+.19*decay+.055*grain+.07*freckles,.28)

    def ribbon(self, kind, centre=None, angle=None):
        rnd = self.random
        if kind=="spruce":
            length,width,bow = rnd(10.,17.),rnd(.72,1.42),.068
        elif kind=="pine":
            length,width,bow = rnd(24.,50.),rnd(.86,1.4),.096
        else:
            length,width,bow = rnd(28.,149.),rnd(1.37,4.24),.146
        ij,u,v = self.patch(length,width,rnd(-bow,bow)*length,centre,angle,53.)
        x = 2.*u/length
        blade = kind=="thatch"
        edge = .5*width*(1.-.53*sat(x)-.16*x*x)
        d = np.minimum(edge-np.abs(v),.5*length-np.abs(u))
        layer = smooth(-.5*MM,.5*MM,d)
        grain,crumb = self.grit[ij],self.crumb[ij]
        rib = smooth(.66,.12,np.abs(v))
        tint = mix(np.array(ROT),np.array(STRAW if blade else NEEDLE),rnd(.14,.94))
        if not blade and rnd()<.19:
            tint = mix(tint,np.array(OCHRE),rnd(.12,.69))
        if blade and rnd()<.24:
            tint *= [.49,.78,.53]
        hue = tint*np.clip(1.+.17*grain+.18*crumb+.15*rib,.52,1.51)[...,None]
        raised = .33+.33*rib+.19*sat(crumb) if blade else .51+.34*sat(1.-v*v)
        self.deposit(kind,ij,layer,raised,hue,.72+.09*grain,.09)

    def sprays(self):
        # Detached tips. Each needle has its own brown pigment and relief.
        rnd = self.random
        for _ in range(13):
            self.group()
            length = rnd(70.,160.)
            axis = np.array([np.cos(self.angle),np.sin(self.angle)])
            ij,u,v = self.patch(length,2.55,centre=self.q,angle=self.angle)
            m = smooth(1.64,.67,np.abs(v))*smooth(length*.5,length*.5-2.,np.abs(u))
            self.deposit("spray",ij,m,.91,UMBER,.73)
            for off in np.arange(1.,length-1.,2.43):
                for side in [-1,1]:
                    if rnd()>.76:
                        continue
                    a = self.angle+side*rnd(.47,1.45)
                    pt = self.q+axis*(off-length*.5)+6.*np.array([np.cos(a),np.sin(a)])
                    self.ribbon("spruce",pt,a)

    def moss(self, count):
        rnd = self.random
        for _ in range(count):
            self.group()
            # Growth clusters spread on the damp side of individual clods.
            for _ in range(int(rnd(4,13))):
                span = rnd(8.,55.)
                ij,u,v = self.patch(1.48*span,1.32*span,spread=25.)
                crumb,grain = self.crumb[ij],self.grit[ij]
                d = np.hypot(u,1.29*v)*2./span+.27*crumb
                bud = smooth(-.32,.47,grain+.24*crumb)
                mask = smooth(1.01,.37,d+.23-.38*bud)
                rgb = colour([.026,.036,.012],[.129,.146,.045],sat(.41*bud+.23+.32*crumb+.14*grain))
                self.deposit("moss",ij,mask,.8+1.22*bud+.51*sat(1.-d),rgb,.895+.062*grain,.1)

    def scatter(self, n, method, *args, group=9):
        for i in range(n):
            if not i%group:
                self.group()
            method(*args)

    def build(self):
        k = TYPES.index(self.kind)
        self.stones()
        self.scatter((5,11,7,14)[k],self.twig,True,group=2)
        self.moss((10,31,22,79)[k])
        self.scatter((54,167,176,191)[k],self.bark)
        self.scatter((32,52,48,73)[k],self.twig,group=4)
        self.scatter((1640,153,193,105)[k],self.ribbon,"thatch",group=26)
        if self.kind=="Spruce":
            self.scatter(13780,self.ribbon,"spruce",group=125)
            self.scatter(508,self.ribbon,"pine",group=33)
            self.sprays()
            self.scatter(2650,self.ribbon,"spruce",group=62)
        if self.kind=="Hardwood":
            for old,n in ((True,137),(False,54)):
                self.scatter(n,self.leaf,False,old,group=14)
                self.scatter(n//2,self.leaf,True,old,group=7)
                self.scatter(32,self.bark)
        self.scatter((8,17,15,18)[k],self.twig,group=3)
        return self


def pack(tile):
    # Integrated material. AO is from a local horizon, never painted shadows.
    # Keep pigment and height coupled through mip filtering. Explicit sqrt
    # encoding gives additional precision to the dark end of the dry soil.
    z = tile.z
    du,dv = [(np.roll(z,-1,k)-np.roll(z,1,k))/(2*MM) for k in (1,0)]
    inv = 1./np.sqrt(1.+du*du+dv*dv)
    lost = np.zeros_like(z)
    for x,y in ((1,0),(-1,0),(0,1),(0,-1),(1,1),(1,-1),(-1,1),(-1,-1)):
        h = 0.
        for r in (1,3,8,24):
            dz = (np.roll(z,(-y*r,-x*r),(0,1))-z)/(MM*r)
            h = np.maximum(h,(dz-du*x-dv*y)*inv/np.hypot(x,y))
        lost += h/np.sqrt(1.+h*h)
    rgba = np.stack((np.sqrt(sat(tile.rgb[:,:,0])),np.sqrt(sat(tile.rgb[:,:,1])),
                     np.sqrt(sat(tile.rgb[:,:,2])),sat(.5+z/48.)),axis=-1)
    field = np.stack((.5-.5*du*inv,.5-.5*dv*inv,np.clip(tile.rough,.38,.97),
                      np.maximum(.45,1.-.108*lost)),axis=-1)
    for pixels in (rgba,field):
        if not np.isfinite(pixels).all() or pixels.min()<0. or pixels.max()>1.:
            raise ValueError("Invalid surface values")
        image = np.rint(pixels*255).astype(np.uint8)
        yield np.pad(image,((BORDER,BORDER),(BORDER,BORDER),(0,0)),mode="wrap")


def bake(edition="Litter"):
    if not edition.isalnum():
        raise ValueError("Edition must be a simple folder name")
    folder = Bake.DEST/edition
    folder.mkdir(parents=True,exist_ok=False)
    info = dict(origin="The Unwritten Lands original V4 organics and soil, procedural from metric profiles",
                size_px=2*CELL, patch_px=N, apron_px=BORDER, span_mm=WIDTH, seed=SEED,
                numpy=np.__version__, patches={}, files={},
                sources={p.name:sha256(p.read_bytes().replace(b"\r",b"")).hexdigest()
                         for p in (Path(__file__),Path(Bake.__file__))})
    atlas = {name:np.empty((CELL*2,CELL*2,4),np.uint8) for name in ("Pigment","Field")}
    for k,kind in enumerate(TYPES):
        tile = Forest(kind).build()
        y,x = (k//2)*CELL,(k%2)*CELL
        for dest,layer in zip(atlas.values(),pack(tile),strict=True):
            dest[y:y+CELL,x:x+CELL] = layer
        info["patches"][kind] = dict(x=x,y=y,profiles=tile.features)
        print(kind,tile.features,"height mm",np.percentile(tile.z,[0,.5,50,99.5,100]).round(2),
              "mean linear",tile.rgb.mean(axis=(0,1),dtype=np.float64).round(4),flush=True)
        del tile
    for k,image in atlas.items():
        payload = struct.pack("<BBB9xHHBB",0,0,2,CELL*2,CELL*2,32,40)+image[:,:,[2,1,0,3]].tobytes()
        name = f"T_Litter_{k}.tga"
        with (folder/name).open("xb") as f:
            f.write(payload)
        info["files"][name] = dict(bytes=len(payload),sha256=sha256(payload).hexdigest())
    with (folder/"bake.json").open("x",encoding="utf-8") as f:
        f.write(json.dumps(info,indent=2)+"\n")
    print(info["files"])


if __name__=="__main__":
    import sys
    bake(*sys.argv[1:])
