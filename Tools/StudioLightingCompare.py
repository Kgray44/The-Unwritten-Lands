"""Matched native key/sky A/B evidence. No screenshot alteration/automation of
visual acceptance. Encoded RGB metrics are not calibrated physical luminance.
"""
from __future__ import annotations
import argparse,json,math,re
from pathlib import Path
from PIL import Image
from StudioProject import ROOT,regular,sha

def require(ok,msg):
    if not ok:raise ValueError(msg)
def read(path):
    return json.loads(regular(ROOT,path).read_text(encoding="utf-8-sig"))
def fields(text):
    return dict(re.findall(r"([a-z_]+)=([^ ]+)",text))
def vec(s):
    return tuple(map(float,s.split(",")))
def angular_distance(a,b):
    return max(abs((x-y+180.)%360.-180.) for x,y in zip(a,b))
def metrics(path):
    # Leave HUD and framing edges out, compare same exact rendered pixels.
    with Image.open(path) as f:
        img=f.convert("RGB");w,h=img.size
        require((w,h)==(1280,720),"Actual same-resolution PNG required")
        values=list(img.crop((64,96,w-64,h-35)).getdata())
    luma=[];sat=[]
    for red,green,blue in values:
        r,g,b=red/255.,green/255.,blue/255.
        luma.append(.2126*r+.7152*g+.0722*b)
        hi=max(r,g,b);lo=min(r,g,b);sat.append((hi-lo)/hi if hi else 0.)
    luma.sort();sat.sort()
    def q(x,f):return x[int((len(x)-1)*f)]
    return {"encoded_luma_p10":q(luma,.1),"encoded_luma_p50":q(luma,.5),"encoded_luma_p90":q(luma,.9),"encoded_sat_p50":q(sat,.5),"near_white_fraction":sum(x>.98 for x in luma)/len(luma),"near_black_fraction":sum(x<.025 for x in luma)/len(luma)}
def compare(a,b,profile="key"):
    require(a["source"]==b["source"] and a["copy_receipt_sha256"]==b["copy_receipt_sha256"] and a["editor_dll_sha256"]==b["editor_dll_sha256"],"Exact same native source, input and DLL required")
    require(a["editor_exit"]==b["editor_exit"]==a["game_exit"]==b["game_exit"]==0 and a["status"]==b["status"]=="LOCAL_EDITOR_ROUTE_PASS_PENDING_VISUAL_REVIEW","Two actual technical route passes required")
    first=a["actual_lighting"];second=b["actual_lighting"]
    if profile=="key":
        require(first["profile"]=="baseline" and second["profile"]=="reference_key" and not first.get("reference_grade") and not second.get("reference_grade"),"Actual opposed key/sky-only states required")
    elif profile=="grade":
        require(first["profile"]==second["profile"]=="baseline" and first.get("reference_grade") is False and second.get("reference_grade") is True and second.get("preserved_incoming"),"Actual opposed grade-only states required")
    else:raise ValueError("Unknown comparison profile")
    result={}
    for stage,capture in (("ArrivalSettled","StudioArrival"),("ReentrySettled","StudioReentered")):
        x=first["stages"][stage];y=second["stages"][stage]
        require(x["native_settings"]==y["native_settings"],"Native GI/RT/shadow/fog settings differ")
        cx=fields(x["actual"]["camera"][0]);cy=fields(y["actual"]["camera"][0]);fx=fields(x["actual"]["fog"][0]);fy=fields(y["actual"]["fog"][0])
        delta=math.dist(vec(cx["eye"]),vec(cy["eye"]));angle=angular_distance(vec(cx["aim"]),vec(cy["aim"]))
        require(delta<=25. and angle<=.2 and abs(float(cx["fov"])-float(cy["fov"]))<=.05,"Actual camera mismatch")
        if profile=="key":
            require(all(abs(float(cx[k])-float(cy[k]))<=.005 for k in ("fov","blend","bias","min","max","highlight","shadow","indirect","leak")),"Camera-cache grade/exposure changed")
        else:
            require(x["actual"]["key"]==y["actual"]["key"] and x["actual"]["sky"]==y["actual"]["sky"],"Key/sky changed during grade-only A/B")
            require(x["grade"][0]=="0" and y["grade"][0]=="1","Actual stage grade readback missing")
        require(all(abs(float(fx[k])-float(fy[k]))<=.01 for k in fx if k in fy),"Fog owner changed during key/sky A/B")
        require(abs(float(x["climate"][1])-float(y["climate"][1]))<=.02 and abs(float(x["climate"][2])-float(y["climate"][2]))<=.02,"Actual local rain or wetness differs")
        frame=[]
        for source in (a,b):
            image=source["images"][capture];p=regular(ROOT,Path(image["file"]));require(sha(p)==image["sha256"],"Actual rendered frame changed");frame.append(metrics(p))
        result[stage]={"camera_distance_cm":delta,"camera_angle_degrees":angle,"baseline":frame[0],"reference_key":frame[1] if profile=="key" else None,"reference_grade":frame[1] if profile=="grade" else None,"baseline_camera":cx,"reference_camera":cy,"baseline_climate":x["climate"],"reference_climate":y["climate"],"baseline_key_light":x["actual"]["key"],"reference_key_light":y["actual"]["key"],"baseline_sky":x["actual"]["sky"],"reference_sky":y["actual"]["sky"]}
    return {"source":a["source"],"same_actual_dll":True,"comparison_profile":profile,"status":"MATCHED_NATIVE_RGB_MEASUREMENT_PENDING_VISUAL_REVIEW","scenes":result,"physical_luminance_claim":False,"art_accepted":False}
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--baseline",type=Path,required=True);p.add_argument("--reference",type=Path,required=True);p.add_argument("--result",type=Path,required=True);p.add_argument("--profile",choices=("key","grade"),default="key");a=p.parse_args()
    result=compare(read(a.baseline),read(a.reference),a.profile);result.update(baseline_receipt_sha256=sha(a.baseline),reference_receipt_sha256=sha(a.reference))
    require(a.result.parent==ROOT/"Evidence","Private local Evidence output only")
    with a.result.open("x",encoding="utf8",newline="\n") as dst:json.dump(result,dst,indent=2)
    print(json.dumps(result,indent=2))
if __name__=="__main__":main()
