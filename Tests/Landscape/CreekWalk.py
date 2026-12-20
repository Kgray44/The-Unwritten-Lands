"""Wildwood Riverbank on foot. Same BankReturn --menu route, 2225 frames at 30 Hz.
Use -DeterministicAudio -CreekWalk -CoastAudio without -NoSound. Add
-CreekNearOnly on the first visit only, two fresh profiles. Captures the
game master. It does not isolate a stem or measure human audibility.
"""
import argparse
import array
import math
from pathlib import Path
import re
import wave

from BankReturn import commands, need, read, vector


def route():
    # UE 5.9 non-realtime output takes its tick delta at initialization.
    # Match the 30 Hz mixer clock, keeping the 24 Hz route in real time.
    events=commands(True).split(",")+["1090:Genesis.BookRoute ListenStart",
                                     "1690:Genesis.BookRoute ListenEnd"]
    return ",".join(f"{tick(n)}:{s}" for n,s in sorted(
        (int(n),s) for n,s in (x.split(":",1) for x in events)))


def tick(n):
    return (5*n+2)//4


def audio(path):
    with wave.open(str(path),"rb") as f:
        hz=f.getframerate()
        need(hz>=32000 and f.getnchannels()==2 and f.getsampwidth()==2 and
             abs(f.getnframes()/hz-25)<.075, "need the 25 second stereo master")
        pcm=array.array("h",f.readframes(f.getnframes()))
        need(len(pcm)==2*f.getnframes() and max(pcm)<32767 and min(pcm)>-32768, "truncated or clipped")
    left,right=pcm[::2],pcm[1::2]
    need(left!=right,"dual mono")
    def level(samples):
        rms=math.sqrt(sum(x*x for x in samples)/len(samples))/32768
        need(rms>.00001,"silent")
        return round(20*math.log10(rms),2)
    return level(left),level(right)


def listen(log,trial):
    eyes,walk=read(log,True)
    lines=re.findall(r"LogInit: Command Line: (.+)",log)
    need(len(lines)==1,"need one engine invocation")
    flags=set(lines[0].lower().split())
    need({"-deterministicaudio","-creekwalk","-coastaudio"}<=flags and "-nosound" not in flags and
         ("-creeknearonly" in flags)!=trial and "GENESIS_NOTICE Wildwood Riverbank" in log,
         "wrong visit")
    steps=re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]',log)
    need([f"{n}:{s}" for s,n in steps if tick(1090)<=int(n)<=tick(1690)]==[
        s for s in route().split(",") if tick(1090)<=int(s.split(":")[0])<=tick(1690)], "unmatched keys")
    span=log.split("CsvExecCommand : Genesis.BookRoute ListenStart")[1].split(
        "CsvExecCommand : Genesis.BookRoute ListenEnd")[0]
    rows=[]
    tones=[]
    pending=None
    for tag,raw in re.findall(r"LogTemp: Display: (CREEK_BANK|GENESIS_CREEK_AUDIO) (.+)",span):
        d=dict(s.split("=",1) for s in raw.split() if "=" in s)
        if tag=="CREEK_BANK":
            need(pending is None and d["id"]==walk["world"] and d["carry"]==str(int(trial)),
                 "wrong bank or duplicate")
            pending=d
            continue
        b=pending
        pending=None
        need(b and b["t"]==d["t"] and b["wet"] in ("0","1"),"stale source")
        t=float(b["t"])
        need(math.isfinite(t) and (not rows or .249<=t-rows[-1][0]<=.34),"clock gap")
        eye=vector(b["ear_cm"],3)
        volume=vector(",".join(d[k] for k in ("current","rough","run","fast")),4)
        cover=vector(b["barrier"]+","+b["foam"],2)
        need(all(0<=v<=1.05 for v in volume) and all(0<=c<=int(trial) for c in cover),"gain or screen")
        voices=d["voices"].split("/")
        need(len(voices)==2 and all(v in ("0","1") for v in voices),"voice state")
        if "run_hz" in b or "fast_hz" in b:
            hz=vector(b["run_hz"]+","+b["fast_hz"],2)
            need(all(v==0 or 1800<=v<=18000 for v in hz) and
                 (trial or hz==(0.,0.)), "invalid low pass")
            tones.append((eye[1],voices,hz))
        wet=b["wet"]=="1"
        radius=float(d["range"])
        need(0<=radius<=(3600 if trial else 2200) and
             (radius>0 if wet else radius==0 and volume[0]==volume[1]==0),"wrong reach")
        playing=any(v=="1" and gain>=.002 for v,gain in zip(voices,volume[2:]))
        rows.append((t,eye,radius,wet and playing,max(cover)))
    need(pending is None and len(rows)>=74 and rows[-1][0]-rows[0][0]>24,"short mix")
    if tones:
        need(len(tones)==len(rows),"missing component readback")
        if trial:
            # The same two live loops pass from the hidden slope into
            # the open channel and back. Never count stopped voices as open.
            turn=min(range(len(tones)),key=lambda i:tones[i][0])
            for section in (tones[:turn],tones[turn:]):
                need(any(y>-1800 and v==["1","1"] and 0<min(h) and max(h)<4000
                         for y,v,h in section),"unscreened hillside")
                need(any(y<-3100 and v==["1","1"] and h==(0.,0.)
                         for y,v,h in section),"muffled open bank")
    return eyes,walk,rows


def compare(root,control,trial):
    both=[]
    for label,extended in ((control,False),(trial,True)):
        log=(root/"Evidence"/(label+".log")).read_text(encoding="utf-8-sig",errors="replace")
        eyes,walk,rows=listen(log,extended)
        master=audio(root/"Tests"/("BookRoute-"+label)/"Saved/BouncedWavFiles/ForestWalk.wav")
        both.append((eyes,walk,rows,master))
    (a,l,x,am),(b,r,y,bm)=both
    need(l["world"]!=r["world"] and l["gpu"][0]["snapshot"]==r["gpu"][0]["snapshot"],"changed stand")
    for p,q in zip(a,b,strict=True):
        need(math.dist(p[:3],q[:3])<=3 and p[3:]==q[3:],"changed camera or weather")
    def approach(rows):
        i=min(range(len(rows)),key=lambda i:rows[i][1][1])
        need(rows[i][1][1]<-3600 and rows[0][1][1]>-300 and rows[-1][1][1]>-300,"short walk")
        need(any(s[3] and s[2]<1100 for s in rows[:i]),"silent bend")
        return rows[:i]
    old,new=approach(x),approach(y)
    early=[s for s in new if s[3] and s[2]>2250 and s[1][1]>=-1850]
    need(len(early)>=3,"no sustained distant source")
    for s in early:
        closest=min(old,key=lambda v:math.dist(v[1],s[1]))
        need(math.dist(closest[1],s[1])<85 and not closest[3],"control already playing or unmatched")
    need(any(s[4]>0 and s[3] for s in new),"no terrain screening observed")
    return dict(first_wet_voice_m=[round(next(s[2] for s in series if s[3])/100,2) for series in (old,new)],
                early=len(early),peak_screen=max(s[4] for s in new),master_dbfs=[am,bm])


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check",nargs=3,metavar=("ROOT","CONTROL","TRIAL"))
    args=parser.parse_args()
    print(compare(Path(args.check[0]),*args.check[1:]) if args.check else route())
