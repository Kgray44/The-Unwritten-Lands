"""Cross-section geometry of a source tree, no collision/authorization claims.

Intersect triangles with horizontal planes, join by sub-millimetre XY weld,
require a single closed containing contour. Discard ambiguous/open sections.
Separate non-containing twigs/foliage never inflate the root-connected stem.
"""
from collections import defaultdict
from bisect import bisect_left,bisect_right
from math import hypot,isfinite


def section_edges(vertices, triangles, heights, weld=.01):
    assert weld>0 and all(isfinite(h) for h in heights)
    assert sorted(set(heights))==list(heights)
    edges=[set() for _ in heights]
    positions=[{} for _ in heights]
    for ids in triangles:
        a,b,c=(vertices[i] for i in ids)
        lo,hi=min(a[2],b[2],c[2]),max(a[2],b[2],c[2])
        # Half-open edge ownership handles exact vertex heights without duplicating segments.
        for j in range(bisect_left(heights,lo),bisect_left(heights,hi)):
            h=heights[j]; q=[]
            for x,y in ((a,b),(b,c),(c,a)):
                if not min(x[2],y[2])<=h<max(x[2],y[2]): continue
                f=(h-x[2])/(y[2]-x[2]); p=(x[0]+f*(y[0]-x[0]),x[1]+f*(y[1]-x[1]))
                key=tuple(round(v/weld) for v in p)
                q.append(key);positions[j][key]=tuple(v*weld for v in key)
            if len(q)==2 and q[0]!=q[1]:edges[j].add(tuple(sorted(q)))
    return [(edge,pos) for edge,pos in zip(edges,positions)]


def closed_loops(edges,positions):
    graph=defaultdict(set)
    for a,b in edges:graph[a].add(b);graph[b].add(a)
    visited=set();loops=[];unresolved=0
    for seed in graph:
        if seed in visited:continue
        stack=[seed];component=set()
        while stack:
            p=stack.pop()
            if p in component:continue
            component.add(p);stack.extend(graph[p]-component)
        visited.update(component)
        if len(component)<3 or any(len(graph[p])!=2 for p in component):unresolved+=1;continue
        polygon=[seed];prev=seed;cur=min(graph[seed])
        while cur!=seed:
            polygon.append(cur)
            nxt=next(iter(graph[cur]-{prev}));prev,cur=cur,nxt
        if len(polygon)!=len(component):unresolved+=1;continue
        loops.append([positions[p] for p in polygon])
    return loops,unresolved


def contains(poly,point):
    x,y=point;inside=False
    for (ax,ay),(bx,by) in zip(poly,poly[1:]+poly[:1]):
        if (ay>y)!=(by>y) and x<(bx-ax)*(y-ay)/(by-ay)+ax:inside=not inside
    return inside


def ray_hits(poly,center,directions=32):
    from math import sin,cos,tau
    cx,cy=center; result=[]
    for k in range(directions):
        a=(k+.5)*tau/directions;dx,dy=cos(a),sin(a);hits=[]
        for (ax,ay),(bx,by) in zip(poly,poly[1:]+poly[:1]):
            ux,uy=bx-ax,by-ay; px,py=ax-cx,ay-cy;den=dx*uy-dy*ux
            if abs(den)<1e-12:continue
            t=(px*uy-py*ux)/den; u=(px*dy-py*dx)/den
            if t>0 and 0<=u<1:hits.append(t)
        if len(hits)!=1:return None # non-star-shaped / ambiguous section
        result.append(hits[0])
    return result


def inspect(vertices,triangles,heights,center=(0.,0.)):
    rows=[]
    for height,(edges,pos) in zip(heights,section_edges(vertices,triangles,heights)):
        loops,unresolved=closed_loops(edges,pos)
        candidates=[p for p in loops if contains(p,center)]
        status={'height_cm':height,'closed_components':len(loops),'unresolved_components':unresolved,'containing_components':len(candidates)}
        if len(candidates)!=1:
            rows.append(dict(status,state='UNVERIFIED'));continue
        radii=ray_hits(candidates[0],center)
        if radii is None:
            rows.append(dict(status,state='UNVERIFIED'));continue
        rows.append(dict(status,state='CLOSED_ROOT_CONTOUR',radius_min_cm=min(radii),radius_max_cm=max(radii),radii_cm=radii))
    return rows
