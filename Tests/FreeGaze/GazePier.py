"""Check the continuous release, step and landing ReelWalk --edge shots. Use alongside Core's route verifier."""
import argparse
import math
from pathlib import Path
import re

FRAMES = (*range(1394,1415),1426)
PREFIX = re.compile(r"^\[[^\]]+\]\[\s*(\d+)\]")
SHOT = re.compile(r'CsvExecCommand : Shot ShowUI" \[Frame (\d+)\]')
IMAGE = re.compile(r'Tracing Screenshot "([^"]+)" taken with size: (\d+) x (\d+)')
KEYS = set("frame ok first rect cut blocked probe home pawn start eye ray tl tr bl br gap".split())


def require(value, why):
    if not value:
        raise ValueError(why)


def stock():
    # FGrapplePier::Stock on a944fa21, in cm relative to Pier.Base.
    yield "deck", (161,0,155), (90,105,10)
    yield "beam", (16,0,450), (21,101,10)
    for y in (-91,91):
        for x in (85,237):
            yield "foot", (x,y,50.5), (10,10,94.5)
        yield "post", (16,y,198), (8,8,242)
        yield "brace", (51,y,143), (48,8,10)
        for z in (26,141,425):
            yield "iron", (16,y,z), (9,9,4.5)
        yield "band", (161,y,137), (90,9.5,8)


BOXES = tuple(stock())
AXES = ((1,0,0),(0,1,0),(0,0,1))


def sub(a,b):
    return tuple(x-y for x,y in zip(a,b))


def dot(a,b):
    return sum(x*y for x,y in zip(a,b))


def cross(a,b):
    return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])


def norm(a):
    return math.sqrt(dot(a,a))


def distance(point,centre,half):
    return norm(tuple(max(0.,abs(x-y)-z) for x,y,z in zip(point,centre,half)))


def pyramid(points):
    # Test the entire solid from eye to near rectangle. Five clear samples
    # alone can straddle a thin feature. Use face normals and edge crosses.
    eye,*corners = points
    rays = [sub(c,eye) for c in corners]
    edges = [sub(corners[(i+1)%4],c) for i,c in enumerate(corners)]
    axes = list(AXES) + [cross(edges[0],edges[1])]
    axes.extend(cross(d,rays[(i+1)%4]) for i,d in enumerate(rays))
    axes.extend(cross(v,a) for v in edges+rays for a in AXES)
    return [a for a in axes if norm(a)>1.e-9]


def separate(points,axes,centre,half):
    for axis in axes:
        r = sum(abs(a)*h for a,h in zip(axis,half)) + .0001*norm(axis)
        p = [dot(axis,sub(q,centre)) for q in points]
        if max(p)<-r or min(p)>r:
            return True
    return False


def vector(text,n=3):
    v = tuple(float(x) for x in text.split(","))
    require(len(v)==n and all(math.isfinite(x) and abs(x)<100000 for x in v),"invalid vector")
    return v


def sample(line,third,dimensions):
    pairs = [pair.split("=",1) for pair in line.split("GAZE_PIER ",1)[1].split()]
    require(all(len(p)==2 for p in pairs),"invalid camera fields")
    fields = dict(pairs)
    require(fields.get("ok")=="1","camera rejected "+fields.get("why","unknown"))
    require(set(fields)==KEYS and len(fields)==len(pairs),"missing or duplicate fields")
    require(fields["first"]==("0" if third else "1"),"wrong perspective")
    require(fields["rect"]==dimensions,"constrained rectangle differs from capture")
    require(fields["blocked"] in ("0","1") and fields["cut"] in ("0","1"),"invalid flags")
    probe,home = float(fields["probe"]),float(fields["home"])
    require(12<=probe<=24 and -55<=home<=55,"invalid camera settings")
    xyz = {k:vector(fields[k]) for k in ("pawn","start","eye","ray","tl","tr","bl","br")}
    ray,eye = xyz["ray"],xyz["eye"]
    require(abs(norm(ray)-1.)<.00001,"invalid centre ray")
    logged = vector(fields["gap"],5)
    native = [xyz[k] for k in ("eye","tl","tr","bl","br")]
    actual = [min(distance(p,c,h) for _,c,h in BOXES) for p in native]
    require(all(abs(a-b)<.02 for a,b in zip(logged,actual)),"live and reconstructed pier disagree")
    require(min(actual)>.0001 and min(logged)>0.,"eye or corner inside pier")
    # The following checks allow an off-axis crop. Opposite corners and
    # the true centre ray are coplanar even with perspective foreshortening.
    points = [xyz[k] for k in ("eye","tl","tr","br","bl")]
    rays = [sub(p,eye) for p in points[1:]]
    for i,d in enumerate(rays):
        require(dot(d,ray)>0 and dot(cross(d,rays[(i+1)%4]),ray)<-1.e-8,"invalid near winding")
        normal = cross(d,rays[(i+2)%4])
        require(abs(dot(normal,ray))<.0001*norm(d)*norm(rays[(i+2)%4]),"off-centre ray")
    face = cross(sub(points[2],points[1]),sub(points[4],points[1]))
    require(norm(face)>1.e-8 and abs(dot(face,sub(points[3],points[1])))<.001*norm(face),"nonplanar near")
    axes = pyramid(points)
    for name,c,h in BOXES:
        require(separate(points,axes,c,h),"near volume crosses "+name)
    require(actual[0]+.1>=probe,"camera centre lacks sphere clearance")
    return dict(xyz,frame=int(fields["frame"]),gap=actual,probe=probe,home=home,
                cut=int(fields["cut"]),blocked=int(fields["blocked"]),rect=dimensions)


def verify(text,third=True):
    """Return samples by CSV frame. Never substitute a nearby update or image."""
    require(text.count("LogExit: Exiting")==1 and not re.search(
        r"Ensure condition failed|Fatal error|: Error:",text),"runtime failure or incomplete log")
    require(text.count("REEL_SITE base=")==1,"expected one Pier session")
    rows = []
    for index,line in enumerate(text.splitlines()):
        m = PREFIX.match(line)
        if m:
            rows.append((index,int(m[1]),line))
    shots = [(i,k,int(m[1])) for i,k,line in rows if (m:=SHOT.search(line)) and int(m[1]) in FRAMES]
    require(tuple(f for _,_,f in shots)==FRAMES,"expected shots 1394-1414,1426 once in order")
    result = []
    images = set()
    for start,tick,f in shots:
        lines = [(i,line) for i,k,line in rows if k==tick]
        proof = [(i,line) for i,line in lines if "GAZE_PIER " in line]
        frames = [(i,m) for i,line in lines if (m:=IMAGE.search(line))]
        require(len(proof)==len(frames)==1,f"f{f} expected one camera cache and capture at tick {tick}")
        i,line = proof[0]
        j,match = frames[0]
        require(start<i<j and match[1] not in images,f"f{f} stale or repeated capture")
        images.add(match[1])
        width,height = int(match[2]),int(match[3])
        require(width>0 and height>0,"empty image")
        try:
            row = sample(line,third,f"{width}x{height}")
        except ValueError as e:
            raise ValueError(f"f{f} {e}") from e
        row.update(csv=f,tick=tick,image=match[1])
        if result:
            previous = result[-1]
            require(row["frame"]-previous["frame"]==f-previous["csv"],"cache frame discontinuity")
            require(all(row[key]==previous[key] for key in ("rect","home","probe")),"changing setup")
        result.append(row)
    finish = [(i,t) for i,t,line in rows if "REEL_STEP finished=1" in line]
    require(len(finish)==1 and shots[0][0]<finish[0][0]<shots[-1][0] and
            finish[0][1] in [r["tick"] for r in result if 1409<=r["csv"]<=1414],"missing raised step endpoint")
    require(any(t==result[-1]["tick"] and "REEL_READ grounded=1 deck=1 claimed=0" in line
                for _,t,line in rows),"missing grounded deck read at 1426")
    for r in result:
        r["finished"] = r["tick"]==finish[0][1]
    return result


if __name__=="__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("log",type=Path)
    parser.add_argument("--first",action="store_true",help="Require first person. Default is third person.")
    args = parser.parse_args()
    for r in verify(args.log.read_text(encoding="utf-8-sig",errors="replace"),not args.first):
        print(r["csv"],r["image"],r["rect"],"eye / closest corner cm",
              round(r["gap"][0],3),round(min(r["gap"][1:]),3),"blocked",r["blocked"],
              "cut",r["cut"],"step end",int(r["finished"]))
    print("PASS complete pier camera sequence. Inspect the original images and the separate ReelWalk result.")
