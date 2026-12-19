"""Export the editor's private 30 Hz master mix alongside its 96 successive frames."""
import re
import subprocess
import sys
import wave
from pathlib import Path

from BrushWalk import read, FRAMES, PREFIX


def verify(root, place, label, active):
    name = "118-"+place+"Walk"+label
    data = (root/"Evidence"/(name+".log")).read_text(errors="replace")
    window = data.split("CsvExecCommand : Genesis.BookRoute ListenStart")[1].split(
        "CsvExecCommand : Genesis.BookRoute ListenEnd")[0]
    layers = re.findall(r"WOODLAND_SOLE foot=(\d+) clip=([0-3]) level=([\d.]+) pitch=([\d.]+)",window)
    assert all(0<float(gain)<1 and .70<float(pitch)<1.25 for _,_,gain,pitch in layers)
    assert len(layers)==len({row[0] for row in layers})
    assert bool(layers)==active
    saved = root/"Tests"/("BookRoute-"+name)/"Saved"
    track = saved/"BouncedWavFiles"/"ForestWalk.wav"
    with wave.open(str(track),"rb") as mixer:
        rate = mixer.getframerate()
        assert rate>=32000 and mixer.getsampwidth()==2
        seconds = mixer.getnframes()/rate
        assert abs(seconds-(FRAMES+1)/30)<.05, seconds
        assert mixer.readframes(mixer.getnframes()).strip(b"\x00")
    print(name,"game mix",round(seconds,4),"seconds, contact clips", layers)
    return saved/"Screenshots"/"WindowsEditor"/"ScreenShot%05d.png", track


def export(root,place,control,trial,exe,video,base_active=False):
    assert read(root,place,control,base_active)==read(root,place,trial,True)
    assert not video.exists() and video.suffix==".mp4"
    inputs = []
    for label,active in ((control,base_active),(trial,True)):
        photos,track = verify(root,place,label,active)
        inputs += ["-threads","1","-framerate","30","-start_number",str(PREFIX),"-i",str(photos),"-i",str(track)]
    # Audio begins one tick before the photographed interval. No gain change.
    chain = ";".join(f"[{i}:a]atrim=start=0.0333333333:duration=3.2,asetpts=PTS-STARTPTS[a{i}]" for i in (1,3))
    base = [exe,"-hide_banner","-nostats","-loglevel","error","-xerror","-filter_complex_threads","1"]
    subprocess.run(base+["-n",*inputs,"-filter_complex",chain+
        ";[0:v][a1][2:v][a3]concat=n=2:v=1:a=1[v][a]","-map","[v]","-map","[a]",
        "-c:v","libx264","-threads","2","-preset","veryfast","-crf","16","-pix_fmt","yuv420p",
        "-c:a","aac","-b:a","192k","-movflags","+faststart",str(video)],check=True)
    result = subprocess.run(base+["-threads","1","-i",str(video),"-progress","pipe:1","-f","null","-"],
                            check=True,capture_output=True,text=True)
    assert int(re.findall(r"frame=(\d+)",result.stdout)[-1])==2*FRAMES


if __name__=="__main__":
    assert sys.argv[7:] in ([],["--both-active"])
    export(Path(sys.argv[1]),*sys.argv[2:6],Path(sys.argv[6]),base_active=len(sys.argv)>7)
