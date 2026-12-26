"""Black-box checks on exported files. No score-builder imports."""
from collections import Counter
from pathlib import Path
import numpy as np, mido,csv,sys,json,pymupdf as pdf
from xml.etree import ElementTree as ET
D=Path(sys.argv[1])
bars=list(csv.DictReader(open(D/'bars.csv')))
t=np.array([float(b['start']) for b in bars])
ticks=np.cumsum([0]+[int(b['eighths'])*480 for b in bars[:-1]])
cc=[]
if (D/'expression.csv').exists():
    for r in csv.DictReader(open(D/'expression.csv')):
        cc.append((round(np.interp(float(r['second']),t,ticks)),int(r['cc11'])))
def midi(path):
    f=mido.MidiFile(path)
    assert f.ticks_per_beat==960 and f.type==1
    assert abs(f.length-t[-1])<.0002
    result={}
    pos=0;tempos=[]
    for e in f.tracks[0]:
        pos+=e.time
        if e.type=='set_tempo':tempos.append((pos,e.tempo))
    assert np.array_equal([p for p,v in tempos],ticks[:-1])
    assert max(abs(np.cumsum(np.diff(ticks)*np.array([v for p,v in tempos])/960e6)-t[1:]))<.0002
    for tr in f.tracks[1:]:
        k=int(tr.name[:2]);pos=0;playing={};a=[];controls=[]
        for e in tr:
            pos+=e.time
            if e.type=='control_change' and e.control==11:
                controls.append((pos,e.value))
            if e.type=='note_on' and e.velocity:
                assert e.note not in playing
                playing[e.note]=(pos,e.velocity)
            elif e.type in ('note_on','note_off'):
                start,v=playing.pop(e.note)
                assert start<pos
                a.append((start,pos,e.note,v))
        assert pos==ticks[-1] and not playing and k not in result
        assert controls==cc,(path,k,'expression')
        result[k]=sorted(a)
    return result
def parse(path):
    tree=ET.parse(path)
    out={}
    drum={x.attrib['id']:int(x.findtext('midi-unpitched'))-1 for x in tree.findall('.//midi-instrument') if x.find('midi-unpitched') is not None}
    for part in tree.findall('part'):
        k=int(part.attrib['id'][1:])
        notes=[];open_ties={}
        shift=int(part.findtext('.//transpose/chromatic','0'))+12*int(part.findtext('.//transpose/octave-change','0'))
        assert len(part.findall('measure'))==len(t)-1
        for i,m in enumerate(part.findall('measure')):
            clock=ticks[i];start=None
            for n in m.findall('note'):
                if n.find('chord') is None:start=clock
                end=start+240*int(n.findtext('duration'))
                if n.find('chord') is None:clock=end
                if n.find('rest') is not None:continue
                pitch=n.find('pitch')
                if pitch is not None:
                    p=12*(int(pitch.findtext('octave'))+1)+{'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}[pitch.findtext('step')]+int(pitch.findtext('alter','0'))+shift
                else:p=drum[n.find('instrument').attrib['id']]
                ties=[x.attrib['type'] for x in n.findall('tie')]
                assert ties==[x.attrib['type'] for x in n.findall('notations/tied')]
                a=start
                if 'stop' in ties:
                    a,b=open_ties.pop(p)
                    assert start==b
                if 'start' in ties:
                    assert p not in open_ties
                    open_ties[p]=(a,end)
                else:notes.append((a,end,p))
            assert clock==ticks[i+1],(k,i,clock)
        assert not open_ties
        out[k]=sorted(notes)
    return out
def check_pdf(path):
    with pdf.open(path) as book:
        for page in book:
            p=page.get_pixmap(matrix=pdf.Matrix(.7,.7),colorspace=pdf.csGRAY)
            ink=np.frombuffer(p.samples,np.uint8).reshape(p.height,p.width)[52:-66]
            assert (ink<218).sum()>700,(path,page.number)
        return len(book)
perf=midi(D/'Performance.mid')
notation=midi(D/'Notation.mid')
xml=parse(D/'Conductor.musicxml')
assert set(perf)==set(notation)==set(xml)
events=list(csv.DictReader(open(D/'events.csv')))
expected=Counter((int(e['part']),round(np.interp(float(e['start']),t,ticks)),int(e['midi']),int(e['velocity'])) for e in events)
assert expected==Counter((k,a,p,v) for k,g in perf.items() for a,b,p,v in g)
pages=check_pdf(D/'Conductor.pdf')
pp=0
for k in perf:
    assert xml[k]==sorted(e[:3] for e in notation[k])
    assert Counter(e[2:] for e in notation[k])==Counter(e[2:] for e in perf[k])
    path,=(D/'Parts').glob(f'{k:02}-*.musicxml')
    assert parse(path)=={k:xml[k]}
    pp+=check_pdf(path.with_suffix('.pdf'))
    for name,source in [('Performance',perf),('Notation',notation)]:
        assert midi(path.with_name(path.stem+'-'+name+'.mid'))=={k:source[k]}
keys=json.loads((D/'song.json').read_text(encoding='utf-8-sig')).get('piano')
piano=0
if keys:
    assert parse(D/'Parts/Piano.musicxml')=={k:xml[k] for k in keys}
    piano=check_pdf(D/'Parts/Piano.pdf')
print(len(cc),'expression points checked on each MIDI part')
print(f'PASS | {len(events)} attacks, {len(perf)} tracks, {len(bars)-1} bars, {t[-1]:.6f} seconds')
print('No pitch, onset or release differences between tied MusicXML and notation MIDI.')
print('Performance and notation have equal per-track pitch and velocity counts.')
print('All individual files match their parent. PDF ink checks passed on',pages,'score +',pp,'part +',piano,'piano pages.')
