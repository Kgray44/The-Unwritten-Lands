"""Match a Windows Development survey to the corresponding editor walk.

Use the same three-seed --cancel --photos route, on separate clean profiles.
Per-trunk, camera tick and GPU readbacks are editor-only.
"""
import argparse
from pathlib import Path
import re
from SurveyWalk import check


def compare(editor, windows, folder, portrait=False, repeat=False):
    if not repeat:
        check(editor,[232,204,17437],True,True,portrait=portrait)
    source=editor.read_text(encoding='utf8',errors='replace')
    text=windows.read_text(encoding='utf8',errors='replace')
    assert editor.resolve()!=windows.resolve()
    assert 'LogExit: Exiting.' in text and 'UnrealEditor.exe' not in text
    assert 'LogExit: Exiting.' in source
    if repeat:
        assert 'UnrealEditor.exe' not in source
        assert not re.search(r'Fatal error|Ensure condition failed|Log.*: Error:|PROVINCE_LOWER ',source)
    assert not re.search(r'Fatal error|Ensure condition failed|Log.*: Error:|PROVINCE_LOWER |PROVINCE_TRUNK refused',text)
    for tag,n in [('GRID',3),('FIELD',6),('GROVE',6),('UNDERSTORY',6),
                  ('SITE',6),('WALK',6),('FALL',3),('FOAM',3),('STONE',3)]:
        pattern=r'PROVINCE_'+tag+r' ([^\r\n]+)'
        a,b=(re.findall(pattern,t) for t in (source,text))
        assert len(a)==n and a==b,(tag,a,b)
    # A cancelled draft may also have prepared a candidate jet. Compare
    # just the three requested seeds and the actual registered brink rows.
    if 'PROVINCE_BRINK ' in source or 'PROVINCE_BRINK ' in text:
        for pattern in (r'PROVINCE_JET (seed=(?:232|204|17437) [^\r\n]+)',
                        r'PROVINCE_BRINK (upper=[1-9]\d* lower=[1-9]\d*)'):
            a,b=(re.findall(pattern,t) for t in (source,text))
            assert len(a)==3 and a==b,(pattern,a,b)
    for tag in ('CRAG','SHINGLE','TALUS'):
        a,b=(re.findall(r'PROVINCE_'+tag+r' ([^\r\n]+)',t) for t in (source,text))
        assert a==b and len(a) in (0,3),(tag,a,b)
    assert text.count("PROVINCE_ABORT ")==3==len(re.findall(r'PROVINCE_ABORT pieces=[1-9]\d* frames=\d+ restored=1 clear=1',text))
    shots=r'GENESIS_PHOTO position=([^\r\n]+)'
    # R=-0.000000 and R=0.000000 denote the same roll.
    def photos(s):
        return [p.replace(' R=-0.000000 ', ' R=0.000000 ') for p in re.findall(shots,s)]
    assert photos(text)==photos(source)
    for tag,n in [('PORTRAIT',6),('BOOKMARK',3)]:
        pattern=r'PROVINCE_'+tag+r' ([^\r\n]+)'
        a,b=(re.findall(pattern,t) for t in (source,text))
        assert a==b and len(a)==(n if portrait else 0),tag
    files=re.findall(r'PROVINCE_PHOTO saved=1 file=(ScreenShot\d+\.png)',text)
    assert len(files)==len(set(files))==text.count("PROVINCE_PHOTO ")==len(re.findall(shots,text))==(12 if portrait else 9)
    for name in files:
        frame=folder/name
        assert frame.stat().st_size>4096
        with frame.open('rb') as png:
            assert png.read(8)==b'\x89PNG\r\n\x1a\n'
            png.seek(16)
            assert (int.from_bytes(png.read(4),'big'),int.from_bytes(png.read(4),'big'))==(1280,720)
            png.seek(-12,2)
            assert png.read()==b'\x00\x00\x00\x00IEND\xaeB\x60\x82'
    print('Windows matched', 'previous package run' if repeat else 'editor', 'ground, vegetation counts and stamps, return, drops and',len(files),'shutters',*files)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for k in ('editor','windows','folder'):
        parser.add_argument(k,type=Path)
    parser.add_argument('--portrait',action='store_true',help='require three spruce visits and their saved views')
    parser.add_argument('--repeat',action='store_true',help='compare two independent runs of the Windows game')
    parser.add_argument('--body',action='store_true',help='check actual camera separation and grounded walking on both runs')
    args=vars(parser.parse_args())
    if args.pop('body'):
        from SurveyBody import inspect
        for key in ('editor','windows'):
            inspect(args[key].read_text(encoding='utf8',errors='replace'),[232,204,17437])
    compare(**args)
