"""MusicXML, transposed player parts and conductor score, using the Notation.mid event model."""
from build import *
from xml.etree import ElementTree as ET
from collections import Counter
import verovio, pymupdf as pdf
from bisect import bisect_right
title=song['title']
order=song['order']
drum={36:'F4',43:'A4',45:'B4',47:'C5',48:'D5',50:'E5',70:'C5',49:'E5'}
types={1:'16th',2:'eighth',3:'eighth',4:'quarter',6:'quarter',8:'half',12:'half'}
def sub(el,tag,value=None,**attrs):
    a=ET.SubElement(el,tag,attrs)
    if value is not None:a.text=str(value)
    return a
def split(a,b):
    while a<b:
        stop=U[bisect_right(U,a)]
        pos=a-U[bisect_right(U,a)-1]
        length=min(stop,b)-a
        if pos%6 or length<12:length=min(length,6-pos%6)
        if pos%2 and length not in (1,3):length=1
        d=max(x for x in types if x<=length)
        yield a,d
        a+=d
def direction(m,what,value,place='above'):
    d=sub(m,'direction',placement=place)
    x=sub(d,'direction-type')
    if what=='dynamic':
        sub(sub(x,'dynamics'),value)
    elif what=='pulse':
        mt=sub(x,'metronome')
        sub(mt,'beat-unit','quarter');sub(mt,'beat-unit-dot');sub(mt,'per-minute',value)
        sub(d,'sound',tempo=str(round(60000000/tempo[int(m.attrib['number'])-1],4)))
    else:sub(x,what,value)
def xml(ids):
    doc=ET.Element('score-partwise',version='4.0')
    sub(sub(doc,'work'),'work-title',title)
    sub(sub(doc,'identification'),'creator','Project Symphony',type='composer')
    plist=sub(doc,'part-list')
    for k in ids:
        r=parts[k];pid='P'+str(k);sp=sub(plist,'score-part',id=pid)
        sub(sp,'part-name',r['name']);sub(sp,'part-abbreviation',r['short'])
        pitches=sorted({p for _,_,p,_ in score[k]}) if r['clef']=='P' else [None]
        for p in pitches:
            sub(sub(sp,'score-instrument',id=pid+'I'+str(p)),'instrument-name',r['name'])
        for p in pitches:
            ins=sub(sp,'midi-instrument',id=pid+'I'+str(p))
            sub(ins,'midi-channel',r['channel']);sub(ins,'midi-program',int(r['program'])+1)
            if p:sub(ins,'midi-unpitched',p+1)
    for k in ids:
        r=parts[k];pid='P'+str(k);staff=sub(doc,'part',id=pid)
        shift=int(r['shift']);clef=r['clef']
        notes=defaultdict(list)
        for a,b,p,v in score[k]:notes[a//240].append((b//240,p,v))
        stream=defaultdict(list)
        pos=0
        for a,g in sorted(notes.items()):
            assert a>=pos
            for t,d in split(pos,a):stream[t].append((d,None,False,False))
            pos=g[0][0]
            for t,d in split(a,pos):stream[t].append((d,g,t!=a,t+d!=pos))
        for t,d in split(pos,U[-1]):stream[t].append((d,None,False,False))
        dyn=None;last=-9
        for i,length in enumerate(L):
            m=sub(staff,'measure',number=str(i+1))
            if i==0 or length!=L[i-1]:
                attr=sub(m,'attributes')
                if i==0:
                    sub(attr,'divisions',4)
                    sub(sub(attr,'key'),'fifths',0 if clef=='P' else song['fifths']+int(shift==7))
                time=sub(attr,'time');sub(time,'beats',length//2);sub(time,'beat-type',8)
                if i==0:
                    c=sub(attr,'clef');sub(c,'sign','percussion' if clef=='P' else clef)
                    sub(c,'line',dict(P=2,G=2,F=4,C=3)[clef])
                    if shift:
                        tr=sub(attr,'transpose')
                        sub(tr,'diatonic',-4 if shift==7 else 0)
                        sub(tr,'chromatic',-7 if shift==7 else 0)
                        if shift!=7:sub(tr,'octave-change',-shift//12)
            if k==ids[0] and bars[i]['cue']:
                direction(m,'rehearsal',bars[i]['cue'].split()[0])
                direction(m,'pulse',round(40000000/tempo[i]))
            elif k==ids[0]:
                sub(m,'sound',tempo=str(round(60000000/tempo[i],6)))
            for t in range(U[i],U[i+1]):
                for d,g,before,after in stream.get(t,[]):
                    if g and not before and i-last>=4:
                        val=np.mean([q[2] for q in g])
                        level=['pp','p','mp','mf','f','ff'][bisect_right([32,45,60,76,95],val)]
                        if dyn!=level:
                            direction(m,'dynamic',level,'below');last=i;dyn=level
                    for j,(_,p,v) in enumerate(g or [(0,None,None)]):
                        n=sub(m,'note')
                        if j:sub(n,'chord')
                        if p is None:
                            sub(n,'rest',**({'measure':'yes'} if d==length else {}))
                        elif clef=='P':
                            u=sub(n,'unpitched');sub(u,'display-step',drum[p][0]);sub(u,'display-octave',drum[p][1])
                        else:
                            name='C C# D D# E F F# G G# A Bb B'.split()[(p+shift)%12]
                            pitch=sub(n,'pitch');sub(pitch,'step',name[0])
                            if len(name)>1:sub(pitch,'alter',1 if name[1]=='#' else -1)
                            sub(pitch,'octave',(p+shift)//12-1)
                        sub(n,'duration',d)
                        ties=(['stop'] if before else [])+(['start'] if after else [])
                        for how in ties:sub(n,'tie',type=how)
                        if clef=='P' and p:sub(n,'instrument',id=pid+'I'+str(p))
                        sub(n,'voice',1)
                        if p or d!=length:
                            sub(n,'type',types[d])
                            if d in (3,6,12):sub(n,'dot')
                        if p in (49,70) and clef=='P':sub(n,'notehead','x')
                        if p and j==0 and d<=3:
                            beat=t//6
                            for beam,maxd in [(1,3),(2,1)]:
                                if d>maxd:continue
                                prev=any(q and v<=maxd and u+v==t for u in range(6*beat,t) for v,q,_,_ in stream.get(u,[]))
                                nxt=(t+d)//6==beat and any(q and v<=maxd for v,q,_,_ in stream.get(t+d,[]))
                                if prev or nxt:sub(n,'beam','continue' if prev and nxt else 'begin' if nxt else 'end',number=str(beam))
                        if ties or (g and k in (13,14) and not j):
                            signs=sub(n,'notations')
                            for how in ties:sub(signs,'tied',type=how)
                            if g and k in (13,14) and not j and not before:sub(sub(signs,'articulations'),'staccato')
            if i==len(L)-1:sub(sub(m,'barline',location='right'),'bar-style','light-heavy')
    return ET.tostring(doc,encoding='utf-8',xml_declaration=True)
def publish(ids,path):
    data=xml(ids)
    path.with_suffix('.musicxml').write_bytes(data)
    full=path.name=='Conductor'
    tk=verovio.toolkit()
    tk.setOptions(dict(pageWidth=3290 if full else 2150,pageHeight=8800 if full else 2730,
        scale=35,adjustPageHeight=True,systemMaxPerPage=1 if full else 0,
        condense='none',spacingStaff=8,spacingSystem=10,header='none',footer='none',svgTextAsPaths=True,
        pageMarginTop=25,pageMarginBottom=25,pageMarginLeft=20,pageMarginRight=20,
        breaks='auto',breaksNoWidow=True))
    assert tk.loadData(data.decode())
    print(path,tk.getPageCount(),flush=True)
    book=pdf.open()
    total_notes=0
    total_bars=0
    for j in range(1,tk.getPageCount()+1):
        svg=tk.renderToSVG(j)
        total_notes+=svg.count('class="note"')
        total_bars+=svg.count('class="measure"')
        import re
        vb=re.search(r'<svg class="definition-scale"[^>]*viewBox="([^"]+)"',svg)[1]
        svg=re.sub(r'<svg class="definition-scale"[^>]+>', '<g>',svg).replace('</svg>', '</g>',1)
        svg=svg.replace('<svg ',f'<svg viewBox="{vb}" ',1).replace('currentColor','black')
        svg=svg.replace(' stroke-width=', ' stroke="black" stroke-width=')
        svg=re.sub(r'<g [^>]*class="[^"]*placeholder[^"]*"[^>]*>.*?</g>', '',svg,flags=re.S)
        # MuPDF ignores the CSS visibility of Verovio system placeholders.
        svg=svg.replace('rx="90" ry="90"','rx="0" ry="0"')
        with pdf.open(stream=svg.encode(),filetype='svg') as sv:
            doc=pdf.open(stream=sv.convert_to_pdf(),filetype='pdf')
        w,h=(1008,1440) if full else (612,792)
        pg=book.new_page(width=w,height=h)
        rect=pdf.Rect(32,63,w-32,h-(90 if full else 40))
        box=doc[0].rect
        rect.y1=min(rect.y1,rect.y0+rect.width*box.height/box.width)
        pg.show_pdf_page(rect,doc,0)
        label='Full score   /   transposed' if full else ('Piano   /   both hands' if len(ids)==2 else parts[ids[0]]['name'])
        pg.insert_text((34,25),f"THE UNWRITTEN LANDS    /    {song['number']}                                    {song['edition'].upper()}",fontsize=8,fontname='hebo',color=(.15,.31,.33))
        pg.insert_text((33,49),title,fontsize=21,fontname='tiro')
        pg.insert_textbox((w-300,31,w-33,56),label,align=2,fontsize=13,fontname='tibo')
        pg.draw_line((33,56),(w-33,56),color=(.58,.42,.23),width=.65)
        if full:
            first=total_bars-svg.count('class="measure"')
            label=bars[first]['start']
            labels='   /   '.join(f"{bars[z]['cue']}   m. {z+1}" for z in range(first,total_bars) if bars[z]['cue'])
            pg.draw_line((33,h-76),(w-33,h-76),color=(.65,.52,.36),width=.5)
            pg.insert_text((33,h-53),f"mm. {first+1}-{total_bars}      {int(float(label)//60)}:{float(label)%60:04.1f}      {labels}",fontname='tiro',fontsize=14)
        pg.insert_text((33,h-19),'PROJECT SYMPHONY     /     STUDY EDITION                                         '+str(j)+'   of   '+str(tk.getPageCount()),fontsize=8)
    root=ET.fromstring(data)
    expected=len(root.findall('.//note/pitch'))+len(root.findall('.//note/unpitched'))
    assert (total_notes,total_bars)==(expected,len(L)),(path,total_notes,expected,total_bars)
    book.save(path.with_suffix('.pdf'),garbage=4,deflate=True)
if __name__=='__main__':
    publish(order,D/'Conductor')
    if song.get('piano'):publish(song['piano'],D/'Parts'/'Piano')
    for k in parts:publish([k],D/'Parts'/stem(k))
