"""Private native-bake witness; exact binary texel geometry, no public assets.

A quadtree of the real opacity mask merges all-solid/all-clear rectangles.
Clip source triangles in UV0 while interpolating their original local XYZ.
Source bark is not processed here. Mixed cells are only subdivided until
texel resolution: this measures a sampled mask, not continuous shader truth.
"""
import base64
import math


def clip(poly, axis, boundary, greater):
    out = []
    if not poly:
        return out
    prev = poly[-1]
    for cur in poly:
        a = prev[axis] >= boundary if greater else prev[axis] <= boundary
        b = cur[axis] >= boundary if greater else cur[axis] <= boundary
        if a != b:
            t = (boundary-prev[axis])/(cur[axis]-prev[axis])
            out.append(tuple(x+t*(y-x) for x,y in zip(prev,cur)))
        if b:
            out.append(cur)
        prev = cur
    return out


def box_clip(poly, x0,y0,x1,y1):
    for axis, bound, greater in ((0,x0,True),(0,x1,False),(1,y0,True),(1,y1,False)):
        poly = clip(poly,axis,bound,greater)
    return poly


def area(tri):
    a,b,c = (p[2:] for p in tri)
    u = tuple(y-x for x,y in zip(a,b)); v = tuple(y-x for x,y in zip(a,c))
    return .5*math.sqrt(sum((u[i]*v[j]-u[j]*v[i])**2 for i,j in ((0,1),(1,2),(2,0))))


class Mask:
    def __init__(self,pixels,n,threshold):
        if n<1 or n&(n-1) or len(pixels)!=n*n or not 0<threshold<1:
            raise ValueError("invalid binary bake")
        self.n=n
        # Integral image permits strict classification over every texel.
        self.sums=[[0]*(n+1)]
        for y in range(n):
            row=[0]; s=0
            for x in range(n):
                s+=pixels[y*n+x]/255>=threshold
                row.append(s+self.sums[-1][x+1])
            self.sums.append(row)
    def count(self,x,y,w):
        s=self.sums
        return s[y+w][x+w]-s[y+w][x]-s[y][x+w]+s[y][x]
    def pieces(self, tri, budget=20000):
        if len(tri)!=3 or any(len(v)!=5 or any(not math.isfinite(k) for k in v) or
                not 0<=v[0]<=1 or not 0<=v[1]<=1 for v in tri):
            raise ValueError("invalid source triangle")
        out=[]; work=0
        def visit(poly,x,y,w):
            nonlocal work
            work+=1
            if work>budget:
                raise ValueError("bounded fragmentation work exceeded")
            if len(poly)<3:
                return
            c=self.count(x,y,w)
            if not c:
                return
            if c==w*w:
                for i in range(1,len(poly)-1):
                    t=(poly[0],poly[i],poly[i+1])
                    if area(t)>1e-10:
                        out.append(t)
                return
            k=w//2
            for dx,dy in ((0,0),(k,0),(0,k),(k,k)):
                a,b=x+dx,y+dy
                q=box_clip(poly,a/self.n,b/self.n,(a+k)/self.n,(b+k)/self.n)
                visit(q,a,b,k)
        # UV-degenerate source triangles cannot be clipped reliably at cell seams.
        det=(tri[1][0]-tri[0][0])*(tri[2][1]-tri[0][1])-(tri[2][0]-tri[0][0])*(tri[1][1]-tri[0][1])
        if abs(det)<1e-15:
            raise ValueError("degenerate UV triangle")
        visit(tri,0,0,self.n)
        return out


def proof(row):
    n=row["resolution"]
    pixels=base64.b64decode(row["mask_u8_base64"],validate=True)
    mask=Mask(pixels,n,row["clip"])
    if mask.count(0,0,n)!=row["opaque_pixels"]:
        raise ValueError("native bake opacity count mismatch")
    original=kept=0.; fragments=0; refused=0
    for raw in row["triangles_uv0_xyz"]:
        tri=[tuple(raw[i:i+5]) for i in range(0,len(raw),5)]
        if len(tri)!=3:
            raise ValueError("malformed native triangle")
        a=area(tri)
        try:
            pieces=mask.pieces(tri)
        except ValueError:
            refused+=1
            continue
        original+=a
        b=sum(area(t) for t in pieces)
        if b>a*(1+1e-8)+1e-8:
            raise ValueError("clipping increases physical area")
        kept+=b; fragments+=len(pieces)
    return {"resolution":n,"sampled":len(row["triangles_uv0_xyz"]),"refused":refused,
            "source_area_cm2":original,"retained_area_cm2":kept,
            "retained_fraction":kept/original if original else None,"fragment_count":fragments,
            "source_foliage_triangles":row["foliage_triangles"],
            "exact_bark_triangles":row["exact_bark_triangles"],
            "scope":"SAMPLED_MASK_GEOMETRY_ONLY_NOT_RENDERED_OR_RELEASE"}
