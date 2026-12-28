"""Parse bounded actual UE5.9 GPU profiles, with no engine/lease side effects."""
import math
import re
from statistics import median

MARKER=re.compile(r"RADIANCE_PROFILE phase=(\w+) boundary=(begin|end) frame=(\d+) xyz=([-\d.,]+) aim=([-\d.,]+) fov=([-\d.]+) luminance=([-\d.]+) fixed_exposure=1")
VIEW=re.compile(r"RAD_VIEW f=(\d+) .*?evBias=([-\d.]+) exposure=([-\d.]+) luminance=([-\d.]+)")
GPU_HEADER=re.compile(r"LogRHI: Display: GPU Profile for Frame (\d+)")
GI="LumenScreenProbeGatherHardwareRayTracing"
REFLECTION="ReflectionHardwareRayTracing"


def events(text):
    result={}
    for line in text.splitlines():
        if "LogRHI: Display:" not in line or " ms " not in line:
            continue
        # UE's GPU tree contains separate self and inclusive time columns.
        cols=line.split("\u2503")
        times=re.findall(r"([\d.]+) ms",line)
        if len(cols)>=5 and times:
            label=cols[-2].strip()
            result[label]=max(result.get(label,0),float(times[-1]))
    return result


def audit_gpu(text, expected):
    headers=GPU_HEADER.findall(text)
    if not headers or len(set(headers))!=1:
        raise ValueError("Expected one actual GPU frame in the labeled segment")
    paths=events(text)
    # A missing or truncated profile must never qualify hardware-off.
    for prefix in ("BasePass","LumenScreenProbeGather","LumenReflections"):
        if not any(k.startswith(prefix) and v>0 for k,v in paths.items()):
            raise ValueError("Missing rendered scene path "+prefix)
    gi=any(k.startswith(GI) for k in paths)
    reflections=any(k.startswith(REFLECTION) for k in paths)
    if gi!=expected or reflections!=expected:
        raise ValueError(f"Unexpected HW paths: diffuse={gi}, reflections={reflections}, expected={expected}")
    if expected:
        if not any(k.startswith(REFLECTION) and v>0 for k,v in paths.items()):
            raise ValueError("No timed HW reflection dispatch")
        if paths.get("RayTracingScene",0)<=0:
            raise ValueError("No timed HW ray scene")
    # OFF deliberately does not prohibit shared scene, shadows or other RT events.
    return dict(frame=int(headers[0]),gi=gi,reflections=reflections)


def compare_view(a,b):
    if any(abs(x-y)>0.5 for x,y in zip(a["xyz"],b["xyz"])) or any(abs(x-y)>.05 for x,y in zip(a["aim"],b["aim"])) or abs(a["fov"]-b["fov"])>.01:
        raise ValueError("View drifted; not a matched stationary comparison")
    if abs(a["exposure"]-b["exposure"])>max(1.e-5,.01*abs(a["exposure"])) or abs(a["bias"]-b["bias"])>1.e-4:
        raise ValueError("Exposure differed; not a fixed exposure comparison")


def inspect(text, expected):
    markers=list(MARKER.finditer(text))
    if [(m[1],m[2]) for m in markers]!=[(phase,boundary) for phase in expected for boundary in ("begin","end")]:
        raise ValueError("Missing, repeated or disordered native profile boundaries")
    out={}
    for a,b in zip(markers[::2],markers[1::2]):
        phase=a[1]
        start,end=int(a[3]),int(b[3])
        if end-start<30:
            raise ValueError("Profile interval too short")
        chunk=text[a.end():b.start()]
        state=audit_gpu(chunk,expected[phase])
        # These samples are from the renderer itself, not the UI's saved flags.
        samples=[(int(frame),float(bias),float(exposure),float(light)) for frame,bias,exposure,light in VIEW.findall(chunk) if start<=int(frame)<=end]
        if len(samples)<10 or any(not all(math.isfinite(v) for v in x[1:]) or x[2]<=0 for x in samples):
            raise ValueError("Missing actual rendered exposure samples")
        def view(m):
            return dict(xyz=tuple(map(float,m[4].split(","))),aim=tuple(map(float,m[5].split(","))),fov=float(m[6]),exposure=median(x[2] for x in samples),bias=median(x[1] for x in samples))
        va,vb=view(a),view(b)
        compare_view(va,vb)
        if max(x[2] for x in samples)-min(x[2] for x in samples)>max(1.e-5,.01*abs(va["exposure"])):
            raise ValueError("Exposure did not settle inside "+phase)
        out[phase]={**state,**va,"samples":len(samples)}
    # Only the no-sun-change pair is a direct lighting comparison.
    if "On" in out and "LiveOff" in out:
        compare_view(out["On"],out["LiveOff"])
    return out
