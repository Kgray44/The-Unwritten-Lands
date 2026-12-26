"""Adjust only velocities from a completed audio comparison, preserving all note times."""
import sys, csv
import numpy as np

from pathlib import Path
D=Path(sys.argv[1])
t,ratio=np.loadtxt(D/'Source/Gain.csv',delimiter=',',skiprows=1).T
events=list(csv.DictReader(open(D/'events.csv')))
for row in events:
    start=float(row['start']); end=float(row['stop'])
    g=np.interp(start+min(.24,(end-start)*.45),t,ratio)
    if row['source']=='score':g=1+(g-1)*.62
    if 190.6<start<195.35:
        g*=np.interp(start,[190.6,190.78,191.37,191.9,192.6,193.3,193.6,194.5,195.2],
                    [1,.74,.79,1.07,1.14,1.04,.81,.87,1])
    row['velocity']=min(124,max(3,round(int(row['velocity'])*g)))
# Restore the final performed velocities and stereo scene revisions after the first six passes.
# Abort if the source score changes, so a later run cannot silently misapply the edits.
if (D/'Source/Performance-edits.csv').exists():
    changes=list(csv.DictReader(open(D/'Source/Performance-edits.csv')))
    original=[e for e in events if int(e['part'])<20]
    assert len(original)==len(changes)
    for e,c in zip(original,changes,strict=True):
        assert (e['part'],e['start'],e['midi'])==(c['part'],c['start'],c['midi'])
        e['velocity']=c['velocity']
    scenes=list(csv.DictReader(open(D/'Source/Scene-edits.csv')))
    assert all(int(e['part'])>=20 for e in scenes)
    events=original+scenes
with (D/'events.csv').open('w',newline='') as f:
    w=csv.DictWriter(f,fieldnames=list(events[0]),lineterminator='\n')
    w.writeheader();w.writerows(events)
