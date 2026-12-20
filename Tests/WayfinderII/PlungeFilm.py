"""Append three seconds of ordinary 24 Hz shutter captures to the last bank hold."""
from pathlib import Path
import argparse
import re

from SurveyWalk import route
from CrestFrames import AREAS
from CragWalk import SEEDS

COUNT=72


def events():
    base=route(list(SEEDS),True,True,True,True,True,True)
    commands=[(int(t),key) for t,key in (item.split(':',1) for item in base.split(','))]
    pan=max(t for t,key in commands if key=='Genesis.BookRoute HoldLeft')
    assert (pan-1,'Genesis.BookRoute Frame') in commands
    hold=[(pan+i,'Shot') for i in range(COUNT)]
    trial=[(t+(COUNT if t>=pan else 0),key) for t,key in commands]+hold
    assert len(set(t for t,_ in trial))==len(commands)+COUNT
    return sorted(trial)


def frames(text):
    csv=re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]',text)
    assert [(int(t),cmd) for cmd,t in csv]==events()
    chunks=text.split('CsvExecCommand : Shot" [Frame ')[1:]
    assert len(chunks)==COUNT
    files=[]
    for part in chunks:
        interval=part.split('CsvExecCommand : ',1)[0]
        hit,=re.findall(r'Tracing Screenshot "(ScreenShot\d+)" taken with size: 1280 x 720',interval)
        files.append(hit+'.png')
    serials=[int(n[10:-4]) for n in files]
    assert serials==list(range(serials[0],serials[0]+COUNT))
    photos=re.findall(r'PROVINCE_PHOTO saved=1 file=ScreenShot(\d+)\.png',text)
    assert len(photos)==12 and int(photos[-2])+3==serials[0]
    return files


def check(log,folder):
    import numpy as np
    from PIL import Image
    text=log.read_text(encoding='utf8',errors='replace')
    assert 'LogExit: Exiting.' in text and not re.search('Ensure condition failed|Fatal error|: Error:',text)
    assert re.search(r'LogInit: Command Line: .* -Deterministic -fps=24 ',text)
    assert re.findall(r'PROVINCE_GRID seed=(\d+)',text)==list(map(str,SEEDS))
    assert text.count('PROVINCE_WALK exit=1')==3
    names=frames(text)
    # Work with just the unscaled, fixed 17437 measurement windows.
    windows=[[] for _ in AREAS[17437]]
    for name in names:
        with Image.open(folder/name) as im:
            assert im.size==(1280,720) and im.format=='PNG'
            rgb=np.asarray(im.convert('RGB'))
            for out,(x,y,r,b) in zip(windows,AREAS[17437]):
                out.append(rgb[y:b,x:r].astype(float) @ [.2126,.7152,.0722])
    for region,window in zip(('lip','sheet','pool'),windows):
        diff=abs(np.diff(np.stack(window),axis=0)).mean(axis=(1,2))
        assert np.isfinite(diff).all() and min(diff)>0
        print(region,'frame-to-frame mean absolute luma difference, median %.3f maximum %.3f ending at'%(
            np.median(diff),max(diff)),names[int(np.argmax(diff))+1])
    print('Continuous capture',names[0],names[-1],COUNT,'frames, no inferred intermediate frames')
    return names


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--check',nargs=2,type=Path,metavar=('LOG','SCREENSHOTS'))
    args=p.parse_args()
    if args.check:
        check(*args.check)
    else:
        print(','.join(f'{t}:{cmd}' for t,cmd in events()))
