"""Private-source medium sward assembly, no native or game mutation.

Exact original Bermuda blades only. Native scale/UV/normals; no texture
replacement. Compare true masked projected union under the existing near
triangle allowance, not root count or bounding-ellipse area.
"""
import argparse
import json
import math
from pathlib import Path
import numpy as np
import BermudaPatchAssembly as B

WIDTH_M, HEIGHT_M = 1.10, .80
PITCH_M = .014
CELL_CAP = 30000
NEAR_CAP = 120000
GUARD_M = .080
ROOT_SEPARATION_M = .008
ROOT_ORDINAL_DENOMINATOR = 4096
# Existing authenticated photographic forms; medium B & small D are cheaper
# area contributors, but original A/E remain for leaf-angle diversity.
ROSTER = ("medium_a", "medium_b", "medium_e", "small_d")
NAMES = tuple("grass_bermuda_01_" + x for x in ROSTER)
# Integer raster cells, all roots exactly compatible with the source exporter.
STEP = B.STEP_M


def field(x, y, seed):
    """Irregular elongated, overlapping lobes with coherent thin margins."""
    t = (2 * B.unit(seed ^ 23) - 1) * .06
    q = (2 * B.unit(seed ^ 41) - 1) * .035
    lobes = (
        1. - ((x + .19) / .36)**2 - ((y - t) / .31)**2,
        1. - ((x - .16) / .37)**2 - ((y + t + q) / .30)**2,
        .66 - ((x - .32) / .25)**2 - ((y - .18 + q) / .21)**2,
    )
    s = max(lobes)
    # Perturb the edge coherently; not an independent coin flip per blade.
    s += .075 * math.sin(15 * x + 8 * y + 6 * B.unit(seed ^ 7))
    return s


def make_candidates(seed):
    nx, ny = round(WIDTH_M / PITCH_M), round(HEIGHT_M / PITCH_M)
    out = []
    for j in range(ny):
        for i in range(nx):
            k = B.mix(seed ^ B.mix(i+557) ^ B.mix(j+34601))
            x = (i+.5-nx/2)*PITCH_M + .18*PITCH_M*(2*B.unit(k^1)-1)
            y = (j+.5-ny/2)*PITCH_M + .18*PITCH_M*(2*B.unit(k^2)-1)
            X, Y = round(x/STEP), round(y/STEP)
            x, y = X*STEP, Y*STEP
            s = field(x, y, seed)
            if s <= 0 or abs(x) >= WIDTH_M/2 or abs(y) >= HEIGHT_M/2:
                continue
            # Sparse coherent edge, central patch remains dense. Never a lawn.
            if B.unit(k^3) > min(.98, .40 + 1.25*s):
                continue
            out.append((-(.65*min(s, 1.) + .35*B.unit(k^4)), k, X, Y))
    return sorted(out)


class PhysicalRoots:
    """8mm exclusion across distinct authored roots, BOTH nominal & real heel."""
    def __init__(self):
        self.grid = {}
    def key(self, p):
        return tuple(math.floor(float(v)/ROOT_SEPARATION_M) for v in p)
    def clears(self, points):
        for p in points:
            x,y=self.key(p)
            for dx in (-1,0,1):
                for dy in (-1,0,1):
                    for q in self.grid.get((x+dx,y+dy),()):
                        if math.dist(p,q)<ROOT_SEPARATION_M:
                            return False
        return True
    def add(self, points):
        for p in points:
            self.grid.setdefault(self.key(p),[]).append(tuple(map(float,p)))


def actual_points(blade, X, Y, yaw):
    V=blade.vertices
    bottom=V[V[:,2]<=V[:,2].min()+1.e-9,:2]
    B.require(len(bottom)>0,'actual source bottom unavailable')
    nominal=np.array([X*STEP,Y*STEP]);actual=B.rotate(bottom,yaw)+nominal
    return [tuple(nominal),*map(tuple,actual)]


def assemble(seed, source, silhouettes, cap=CELL_CAP):
    B.require(0 < cap <= CELL_CAP and all(n in source for n in NAMES),
              "bounded actual source cell required")
    hx, hy = round(WIDTH_M/(2*STEP)), round(HEIGHT_M/(2*STEP))
    g = round(GUARD_M/STEP)
    union = np.zeros((2*(hy+g), 2*(hx+g)), dtype=bool)
    solid = np.zeros_like(union)
    rows, used, summed = [], 0, 0
    seen = set()
    root_index=PhysicalRoots()
    root_rejected=0
    variants = {n: 0 for n in NAMES}
    for _, key, X, Y in make_candidates(seed):
        if (X, Y) in seen:
            continue
        choices = []
        # Reserve actual contrasting A/E source shapes; greedy area alone
        # collapses to two cheap forms (observed first offline pilot).
        variant_ticket = B.unit(key ^ 0xA812)
        allowed = (NAMES[0],) if variant_ticket < .12 else (NAMES[2],) if variant_ticket < .24 else (NAMES[1], NAMES[3])
        for idx, name in enumerate(NAMES):
            if name not in allowed:
                continue
            cost = len(source[name].tri)
            if used + cost > cap:
                continue
            # Deterministic real silhouette orientation candidates; favor
            # marginal alpha coverage/cost while retaining all actual forms.
            for offset in range(3):
                yaw = int(B.mix(key ^ (idx*32+offset+1000)) % B.YAW_COUNT)
                points=actual_points(source[name],X,Y,yaw)
                if not root_index.clears(points):
                    root_rejected+=1
                    continue
                (lx, ly), S, M = silhouettes[name, yaw]
                x, y = X+lx+hx+g, Y+ly+hy+g
                h, w = M.shape
                B.require(x >= 0 and y >= 0 and x+w <= union.shape[1]
                          and y+h <= union.shape[0], "physical blade exceeds guard")
                view = union[y:y+h, x:x+w]
                gain = int(np.count_nonzero(M & ~view))
                # Soft diversity penalty; no claim that synthetic target
                # percentages equal botanical prevalence. Raw geometry remains.
                fraction = variants[name] / max(1, len(rows))
                score = gain / cost / (1. + 1.8*max(0., fraction-.24))
                choices.append((score, gain, -cost, name, yaw, x, y, S, M, points))
        if not choices:
            if min(len(source[n].tri) for n in NAMES)>cap-used:break
            continue
        score, gain, negcost, name, yaw, x, y, S, M, points = max(
            choices, key=lambda r:r[:5])
        if gain < 8:
            continue
        h, w = M.shape
        union[y:y+h, x:x+w] |= M
        solid[y:y+h, x:x+w] |= S
        used -= negcost
        summed += int(M.sum())
        seen.add((X,Y))
        root_index.add(points)
        variants[name] += 1
        rows.append(dict(id=f"{key:016x}",x_px=X,y_px=Y,yaw=yaw,source=name))
    rows.sort(key=lambda r:r["id"])
    # Nominal and actual lowest authored vertex XY are distinct. Native
    # later proves CPU buffer/source correspondence and traces BOTH,
    # plus native terrain/collision/heel/patch/rim independently.
    for r in rows:
        blade=source[r["source"]]
        V=blade.vertices
        minimum=V[:,2].min()
        indices=np.flatnonzero(V[:,2] <= minimum + 1.e-9)
        B.require(len(indices)>0,"missing actual blade bottom")
        bottoms=B.rotate(V[indices,:2],r["yaw"])+[r["x_px"]*STEP,r["y_px"]*STEP]
        r["nominal_root_m"]=[r["x_px"]*STEP,r["y_px"]*STEP]
        r["actual_bottom_vertices_m"]=bottoms.tolist()
    B.require(len({r["id"] for r in rows}) == len(rows) < ROOT_ORDINAL_DENOMINATOR, "duplicate or excess stable source root")
    verify=PhysicalRoots()
    for r in rows:
        points=[r['nominal_root_m'],*r['actual_bottom_vertices_m']]
        B.require(verify.clears(points),'cross-root nominal/bottom spacing')
        verify.add(points)
    # Evaluate both whole nominal rectangle and inside genuine irregular field.
    x = (np.arange(2*hx)+.5-hx)*STEP
    y = (np.arange(2*hy)+.5-hy)*STEP
    X,Y = np.meshgrid(x,y)
    # The field's geometric support is a planning denominator, not actual terrain.
    F = (np.maximum.reduce([
        1.-((X+.19)/.36)**2-((Y-(2*B.unit(seed^23)-1)*.06)/.31)**2,
        1.-((X-.16)/.37)**2-((Y+(2*B.unit(seed^23)-1)*.06+(2*B.unit(seed^41)-1)*.035)/.30)**2,
        .66-((X-.32)/.25)**2-((Y-.18+(2*B.unit(seed^41)-1)*.035)/.21)**2,
    ]) + .075*np.sin(15*X+8*Y+6*B.unit(seed^7))) > 0
    core = union[g:g+2*hy,g:g+2*hx]
    stats = dict(roots=len(rows),triangles=used,
          true_masked_top_union_m2=float(union.sum()*STEP**2),
          masked_nominal_core_m2=float(core.sum()*STEP**2),
          masked_nominal_fraction=float(core.mean()),
          irregular_support_m2=float(F.sum()*STEP**2),
          masked_inside_support_fraction=float((core&F).sum()/F.sum()),
          opaque_union_m2=float(solid.sum()*STEP**2),
          overlap_fraction=float(1-union.sum()/summed) if summed else 0.,
          source_variants=variants,root_pair_separation_m=ROOT_SEPARATION_M, root_pair_conflicts=0, orientation_root_rejected=root_rejected)
    return rows,stats


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--fbx",type=Path,required=True)
    ap.add_argument("--alpha",type=Path,required=True)
    ap.add_argument("--out",type=Path,required=True)
    ap.add_argument("--export-candidate",action="store_true")
    a=ap.parse_args()
    B.require(not a.out.exists(),"fresh isolated output only")
    source,alpha=B.blades(a.fbx,a.alpha)
    silhouettes={(n,y):B.silhouette(source[n],alpha,y) for n in NAMES for y in range(B.YAW_COUNT)}
    results=[]
    for seed in (318505603, 0x5ad3341):
        rows, stats=assemble(seed,source,silhouettes)
        results.append(dict(seed=seed,stats=stats,rows=rows))
        print(json.dumps(stats),flush=True)
    best=max(results,key=lambda r:r["stats"]["true_masked_top_union_m2"])
    a.out.mkdir(parents=True)
    result=dict(status="ACTUAL_RAW_ROOT_SEATED_MASKED_MEDIUM_CELL_NATIVE_NOT_RUN",fbx_sha256=B.FBX_PIN,
        alpha_sha256=B.ALPHA_PIN,scale=1.,width_m=WIDTH_M,height_m=HEIGHT_M,
        cell_triangle_cap=CELL_CAP,near_triangle_cap=NEAR_CAP,max_near_cells=NEAR_CAP//CELL_CAP,
        native_terrain_fit="NOT_RUN",native_optical="NOT_RUN",release_eligible=False,
        results=results)
    if a.export_candidate:
        path=a.out/"BermudaMediumSward_candidate.obj"
        B.write_obj(path,best["rows"],source,best["stats"]["triangles"])
        result["private_candidate_sha256"]=B.digest(path.read_bytes())
    (a.out/"report.json").write_text(json.dumps(result,indent=2),encoding="utf8")

if __name__=="__main__":
    main()
