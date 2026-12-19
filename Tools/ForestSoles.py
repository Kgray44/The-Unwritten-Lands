"""Original dry forest contact layers. Generate WAVs outside Unreal, then
import the four new SoundWaves with -ForestSoles in an exclusive editor.
"""
import os
from pathlib import Path

NAMES = ("SW_Curl", "SW_LeafFold", "SW_NeedleScuff", "SW_Twig")
RATE = 32000


def sound(index):
    import numpy as np
    rng = np.random.default_rng(73237 + index)
    # A soft initial slide, then several overlapping buckles under load.
    # No synthesized boot impact here. TreadAt owns the sole and heel.
    t = np.arange(round(RATE*.365))/RATE
    needle = index == 2
    snap = index == 3
    def packet(onset, decay, center, width):
        n = len(t)
        hz = np.fft.rfftfreq(n,1/RATE)
        bands = np.exp(-.5*(np.log2(np.maximum(hz,1)/center)/width)**2)
        bands[(hz < 200) | (hz > 12400)] = 0
        v = np.fft.irfft(np.fft.rfft(rng.normal(size=n))*bands, n=n)
        d = np.maximum(t-onset,0)
        return v/v.std()*(1-np.exp(-d*4900))*np.exp(-d/decay)
    y = packet(.004, .088, 1960 if needle else 1320, .94)*.125
    for onset in (.019,.048,.093,.119,.192) if index==1 else (.013,.034,.079,.148):
        cluster = onset+rng.uniform(-.009,.012)
        y += packet(cluster,rng.uniform(.015,.043),rng.uniform(800,1710),.84)*rng.uniform(.13,.3)
        for _ in range(13 if needle else 7):
            at = cluster+rng.uniform(.0,.029)
            hz = rng.uniform(2650,7100) if needle else rng.uniform(1600,5200)
            y += packet(at,rng.uniform(.0013,.008),hz,rng.uniform(.37,.92))*rng.uniform(.09,.72)
    if snap:
        y *= .5
        # Fibres fracture in sequence, followed by two short woody modes.
        for at,amp in ((.042,.24),(.054,1.),(.059,.63),(.09,.22)):
            d = np.maximum(t-at,0.)
            y += amp*(packet(at,.0046,3010,1.2)+.64*packet(at,.010,915,.6))
            for hz in (482,1273):
                y += amp*.76*np.sin(d*hz*2*np.pi)*(1-np.exp(-d*7400))*np.exp(-d/.009)
    y *= np.clip((.36-t)*14,0,1)
    y = np.tanh(y*.83)
    y *= (.74 if snap else .63)/max(abs(y))
    assert abs(float(y.mean()))<.003 and np.max(abs(y[-128:]))==0
    assert .024<np.std(y)<.16 and np.isfinite(y).all()
    return np.rint(y*32767).astype("<i2")


def write():
    import wave
    root = Path(__file__).resolve().parents[1]/"Local"/"Audio"
    root.mkdir(parents=True,exist_ok=True)
    for i,name in enumerate(NAMES):
        y = sound(i)
        path = root/(name+".wav")
        if not path.exists():
            with path.open("xb") as f, wave.open(f,"wb") as out:
                out.setparams((1,2,RATE,len(y),"NONE",""))
                out.writeframes(y.tobytes())
        with wave.open(str(path),"rb") as check:
            assert check.getparams()[:4]==(1,2,RATE,len(y))
            assert check.readframes(len(y))==y.tobytes()
        print(name, len(y), round(y.std()/32767,4))


def author(u):
    signal=os.environ.get("UNWRITTEN_REVIEW_YIELD")
    if not signal or "-ForestSoles" not in u.SystemLibrary.get_command_line():
        raise RuntimeError("Expected isolated ForestSoles run")
    root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
    folder="/Game/UnwrittenLands/Audio"
    tools=u.AssetToolsHelpers.get_asset_tools()
    for name in NAMES:
        path=root/"Local"/"Audio"/(name+".wav")
        dest=folder+"/"+name
        if Path(signal).exists() or not path.is_file() or u.EditorAssetLibrary.does_asset_exist(dest) or (
                root/"Content"/"UnwrittenLands"/"Audio"/(name+".uasset")).exists():
            raise RuntimeError("Refused "+name)
        factory=u.SoundFactory()
        factory.set_editor_property("auto_create_cue",False)
        task=u.AssetImportTask()
        for key,value in dict(factory=factory,filename=path.as_posix(),destination_path=folder,
                              automated=True,replace_existing=False,save=False).items():
            task.set_editor_property(key,value)
        tools.import_asset_tasks([task])
        clip,=task.get_objects()
        assert isinstance(clip,u.SoundWave) and clip.get_path_name()==dest+"."+name
        clip.set_editor_property("looping",False)
        if Path(signal).exists():
            raise InterruptedError("Yield before save")
        assert u.EditorAssetLibrary.save_loaded_asset(clip,False)
        u.log("FOREST_SOLE saved="+name)
    u.log("FOREST_SOLE complete=4")


if __name__ == "__main__":
    try:
        import unreal
    except ImportError:
        write()
    else:
        author(unreal)
