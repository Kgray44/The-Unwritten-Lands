"""Compare distant tree mesh coverage from twelve azimuths and three elevations.

Orthographic sub-pixel samples of the rest shapes only. The far mask uses the
low-frequency shader cutouts. This has no wind, filtering, lighting or shading.
It is a geometry diagnostic only. It never produces a gameplay picture.
"""
import math
import Flora as art


def coverage(mesh, yaw, pitch):
    # One sample per axis per 12.5 cm. A 10 m tree spans about 40 pixels
    # at the last transition in an 800 px high view.
    dx,dy=math.cos(yaw),math.sin(yaw)
    sn,cs=math.sin(pitch),math.cos(pitch)
    vertices=[((y*dx-x*dy)*.08,(z*cs-(x*dx+y*dy)*sn)*.08) for x,y,z in mesh.points]
    samples=set()
    for i,j,k in mesh.faces:
        x,y=vertices[i]
        u,v=vertices[j]
        a,b=vertices[k]
        U,V,A,B=u-x,v-y,a-x,b-y
        det=U*B-A*V
        if abs(det)<1e-8:
            continue
        tx,ty,tz=mesh.uv[i][0],mesh.uv[j][0],mesh.uv[k][0]
        mid=8.5 if tx>7.5 else 6.5 if tx>5.5 else None
        for h in range(math.ceil(min(y,v,b)),math.floor(max(y,v,b))+1):
            for w in range(math.ceil(min(x,u,a)),math.floor(max(x,u,a))+1):
                r=((w-x)*B-(h-y)*A)/det
                t=((h-y)*U-(w-x)*V)/det
                if min(r,t)<0. or r+t>1.:
                    continue
                if mid is not None and abs(tx+r*(ty-tx)+t*(tz-tx)-mid)>(.329 if mid==8.5 else .255):
                    continue
                samples.add((w,h))
    return samples


def compare(name):
    near,far=(art.model(name,k) for k in (2,3))
    for pitch in (-.35,0.,.35):
        for j in range(12):
            a,b=(coverage(m,j*math.tau/12,pitch) for m in (near,far))
            yield len(b)/len(a),len(a&b)/len(a|b)


if __name__=="__main__":
    for name in art.TREES:
        if len(art.lod_sizes(name))<4:
            continue
        ratios,overlap=zip(*compare(name))
        print(name, "area ratio", round(min(ratios),3),round(sum(ratios)/len(ratios),3),round(max(ratios),3),
              "min and mean IoU", round(min(overlap),3),round(sum(overlap)/len(overlap),3))
