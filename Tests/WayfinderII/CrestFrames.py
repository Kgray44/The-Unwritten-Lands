"""Compare the raw six-frame 24 Hz bursts at the three fixed waterfall views."""
from pathlib import Path
import re
import argparse

# Small fixed windows in the 164 reference, coordinates left/top inclusive.
# The crest includes a stationary angular outline behind moving water.
# The two lower windows are used to check for a frozen or washed-out sheet.
AREAS={
    232: ((237,54,351,84),(240,166,339,288),(216,349,353,385)),
    204: ((974,22,1106,54),(1000,143,1154,294),(1019,374,1200,414)),
    17437: ((131,43,285,83),(93,146,237,315),(58,397,240,432)),
}


def bursts(log,folder):
    import numpy as np
    from PIL import Image
    text=Path(log).read_text(encoding='utf-8',errors='replace')
    poses=re.findall(r'GENESIS_PHOTO position=([^\r\n]+)',text)
    ids=re.findall(r'PROVINCE_PHOTO saved=1 file=ScreenShot(\d+)\.png',text)
    assert len(ids)==len(poses)==12
    for seed,number,pose in zip(AREAS,ids[2::4],poses[2::4],strict=True):
        frames=[]
        for i in range(int(number)-3,int(number)+3):
            with Image.open(folder/f'ScreenShot{i:05d}.png') as im:
                assert im.size==(1280,720) and im.format=='PNG'
                frames.append(np.asarray(im.convert('RGB')))
        yield seed,pose,np.stack(frames)


def stats(stack,box):
    import numpy as np
    x,y,r,b=box
    rgb=stack[:,y:b,x:r].astype(float)
    luma=rgb@np.array([.2126,.7152,.0722])
    # A high common vertical contrast at a fixed row can be light leaking
    # through the crest. Keep the raw frames for checking cause and colour.
    hold=np.median(luma[:,4:]-luma[:,:-4],axis=0)
    return (np.percentile(abs(hold),98),np.mean(abs(np.diff(luma,axis=0))),
            np.percentile(luma,95)-np.percentile(luma,5),np.mean(luma))


def compare(old,new):
    import numpy as np
    for a,b in zip(old,new,strict=True):
        seed,pose,before=a
        assert b[:2]==(seed,pose)
        print(seed,pose)
        for name,box in zip(('brink','sheet','pool'),AREAS[seed],strict=True):
            left,right=stats(before,box),stats(b[2],box)
            assert np.isfinite([left,right]).all()
            print(name,' '.join(f'{x:.2f}->{y:.2f}' for x,y in zip(left,right)))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for arg in ('reference','before','trial','after'):
        p.add_argument(arg,type=Path)
    args=p.parse_args()
    print('Fixed contrast p98, motion, 90% range, mean brightness in SDR luma codes')
    compare(bursts(args.reference,args.before),bursts(args.trial,args.after))
