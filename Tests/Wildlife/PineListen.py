"""Match observer and animal decisions with and without the listening pose."""
import math
from pathlib import Path
import re
import sys
import PineChoice as pc

require=pc.glade.require


def verify(original,trial,support,returning=False):
    before=pc.read(original)
    after=pc.read(trial,returning)
    def enabled(log):
        commands=re.findall(r'^LogInit: Command Line: (.+)$',log,re.M)
        require(len(commands)==1,'expected a single game process')
        return '-PineListen' in commands[0].split()
    require(not enabled(original) and enabled(trial),'different listening flags')
    if returning:
        first=after[-1][:len(before[-1])]
        require(len(after[-1])==len(first)+39 and after[:2]==before[:2] and first==before[-1],
                'different crossing before the bank turn')
    else:
        require(before==after,'different decisions')
    frames=after[-1]
    expected=[(frame,row) for frame,row in frames if row['wait']=='1' and
              (row['cue']!='0' or float(row['time'])<float(row['until']))]
    measured=re.findall(r'\]\[\s*(\d+)\]LogTemp: Display: PINE_LISTEN ([^\r\n]+)',trial)
    require(len(measured)==len(expected)>24,'incomplete held reaction')
    peaks=[0.]*4
    for (stamp,sample),(f,raw) in zip(expected,measured,strict=True):
        pos=dict(token.split('=',1) for token in raw.split())
        require(stamp==int(f) and pos['time']==sample['time'] and pos['ticket']==sample['ticket']
                and pos['cursor']==sample['cursor']==str(support),'stale or unsupported pose')
        signal=[float(pos[k]) for k in ['amount','nose_cm','tail_cm','drift_cm']]
        a,n,t,d=signal
        require(all(math.isfinite(v) for v in signal) and 0<=a<=1 and 0<=n<=7 and 0<=t<=10 and
                0<=d<.001 and abs(float(pos['yaw']))<=35.001,'bone bounds')
        peaks=list(map(max,peaks,signal))
    require(peaks[0]>.99 and peaks[1]>.5 and peaks[2]>.5 and a<.02 and n<.1 and t<.1,
            'missing response or abrupt release')
    print('PASS matched decisions and',len(measured),'held poses, peaks',peaks)


if __name__=='__main__':
    verify(*(Path(p).read_text(encoding='utf-8-sig',errors='replace') for p in sys.argv[1:3]),
           int(sys.argv[3]),'--returning' in sys.argv[4:])
