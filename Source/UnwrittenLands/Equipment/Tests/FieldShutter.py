"""Original mechanical leaf shutter. Run directly for a local PCM audition.
Import once through a dedicated editor with -AuthorFieldShutter.
"""
import io
import math
from pathlib import Path
import random
import struct
import wave

ROOT = "/Game/UnwrittenLands/Equipment"
NAME = "SW_FieldShutter"
RATE = 48000
WAV = Path(__file__).resolve().parents[4]/"Local"/"Audio"/(NAME+".wav")


def design():
    # Small release lever, blade stop, spring return, quieter catch.
    # Distinct contact times excite the same damped metal and body modes.
    rng = random.Random(517)
    signal = [0.]*(RATE*19//100)
    for start,gain,rate in ((.002,.23,1.17),(.011,1.,1.),(.014,.18,1.22),
                            (.058,.63,.9),(.063,.29,1.1),(.079,.12,.87)):
        prev = 0.
        offset = round(start*RATE)
        for i in range(len(signal)-offset):
            t = i/RATE
            n = rng.uniform(-1.,1.)
            scrape = (n-prev)*math.exp(-t*665)*.44
            prev = n
            ring = sum(amp*math.sin(math.tau*hz*rate*t)*math.exp(-t*decay)
                       for hz,amp,decay in ((302,.4,119),(713,.32,161),(1463,.23,245),
                                            (2464,.24,373),(4810,.14,270)))
            attack = 1.-math.exp(-t*11500)
            signal[offset+i] += gain*attack*(scrape+ring)
    # High-pass the impacts and soften the final 10 ms.
    low = 0.
    for i,x in enumerate(signal):
        low += .007*(x-low)
        signal[i] = (x-low)*min(1.,(len(signal)-1-i)/480.)
    peak = max(map(abs,signal))
    pcm = [round(20500*x/peak) for x in signal]
    assert pcm[0]==pcm[-1]==0 and abs(sum(pcm)/len(pcm))<24
    out = io.BytesIO()
    with wave.open(out,"wb") as audio:
        audio.setparams((1,2,RATE,0,"NONE",""))
        audio.writeframes(struct.pack(f"<{len(pcm)}h",*pcm))
    return out.getvalue()


def audition():
    content = design()
    WAV.parent.mkdir(parents=True,exist_ok=True)
    if not WAV.exists():
        with WAV.open("xb") as target:
            target.write(content)
    if WAV.read_bytes()!=content:
        raise FileExistsError("Existing source differs. Preserve it.")
    with wave.open(str(WAV),"rb") as sample:
        n = sample.getnframes()
        pcm = struct.unpack(f"<{n}h",sample.readframes(n))
        assert sample.getparams()[:4]==(1,2,RATE,9120)
        rms = math.sqrt(sum(v*v for v in pcm)/n)
        assert 400<rms<3200 and max(map(abs,pcm))==20500
        print(f"FIELD_SOUND PCM {n} samples, {n/RATE:.3f} s, RMS {20*math.log10(rms/32768):.2f} dBFS")


def author(u):
    from GenesisPlayer import player_launched
    assert {"-unattended","-AuthorFieldShutter"} <= set(u.SystemLibrary.get_command_line().split())
    assert not player_launched()
    audition()
    assets = u.EditorAssetLibrary
    path = ROOT+"/"+NAME
    if assets.does_asset_exist(path):
        raise FileExistsError(path)
    task = u.AssetImportTask()
    factory = u.SoundFactory()
    factory.set_editor_property("auto_create_cue",False)
    for key,value in dict(factory=factory,filename=WAV.as_posix(),destination_path=ROOT,replace_existing=False,
                          automated=True,save=False).items():
        task.set_editor_property(key,value)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    imported = task.get_objects()
    assert len(imported)==1 and isinstance(imported[0],u.SoundWave)
    clip = imported[0]
    assert clip.get_path_name()==path+"."+NAME
    clip.set_editor_property("looping",False)
    assert assets.save_loaded_asset(clip,False)
    u.log("FIELD_SOUND PASS native one-shot")


if __name__=="__main__":
    try:
        import unreal
    except ImportError:
        audition()
    else:
        try:
            author(unreal)
        finally:
            unreal.SystemLibrary.quit_editor()
