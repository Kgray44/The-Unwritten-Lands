"""Exercise contact receipt failures on a closed standalone review."""
from pathlib import Path
import re
import sys
import PineScene as scene


def run(log):
    rate=60 if '-PineGladeDetail' in log else 24
    generation,=re.findall(r'PINE_READY generation=(\d+)',log)
    poses=[s for s in log.splitlines() if 'PINE_PREVIEW ' in s]
    samples=scene.path_samples(rate)
    scene.require(len(poses)==len(samples),'wrong length')

    def verify(s):
        scene.inspect_return(s,poses,samples,rate,generation)

    verify(log)
    edits=[]
    for field in ('PINE_GRIP','PINE_TREE','PINE_SKIN','PINE_BANK','PINE_DRAFT_BIND'):
        row=next(s for s in log.splitlines() if field+' ' in s)
        edits.extend([(row,''),(row,row+'\n'+row),(row,row.replace('generation=','generation=99'))])
    for label,change in [('count','2149'),('floor_mm','-1'),('floor_mm','nan'),
                         ('paw_mm','0.5,0.6,3.79,1.8'),('paw_mm','0.2,0.2,0.2,0.2'),
                         ('paw_mm','0.7,0.8,0.9'),('near','0'),('item','254'),
                         ('frame','999'),('frame','9 frame=9')]:
        row=next(s for s in log.splitlines() if ('PINE_SKIN ' in s or 'PINE_GRIP ' in s)
                 and ' '+label+'=' in s)
        edits.append((row,re.sub(' '+label+'=[^ ]+',' '+label+'='+change,row)))
    edits.extend([('display=SM_Canopy_Saddle','display=SM_RedSpruceLeader_Spire'),
                  (scene.pine.RETURN_PIN[1],scene.pine.PIN[1])])
    for old,new in edits:
        scene.require(old in log and old!=new,'missing test input')
        try:
            verify(log.replace(old,new))
        except ValueError:
            continue
        raise AssertionError('accepted damaged record '+new[:140])
    print('PASS refused',len(edits),'bad records')


if __name__=='__main__':
    run(Path(sys.argv[1]).read_text(encoding='utf-8-sig',errors='replace'))
