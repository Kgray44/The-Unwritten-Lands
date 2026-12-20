"""Drive the solo terrain survey through the same menu and held keys as the player."""
import argparse
import math
from pathlib import Path
import re


def route(seeds, cancel=False, photos=False, portrait=False, bookmark=False, body=False, burst=False):
    commands = []
    def cmd(t, key):
        commands.append((t, key))
    def walk(t):
        if cancel:
            for i in range(4):
                cmd(t+i*5, 'Down')
            cmd(t+30,'Enter')
            cmd(t+39,'Frame')
            cmd(t+45,'Escape')
            cmd(t+54,'Frame')
            t+=70
        for i in range(4):
            cmd(t + i*5, 'Down')
        actions = [
            (22, 'Frame'), (30, 'Enter'), (70, 'Frame'),
            (78, 'HoldW'), (100, 'Frame'), (113, 'Frame'), (116, 'LiftW'),
            (164, 'HoldRight'), (178, 'Frame'), (184, 'LiftRight'),
            (216, 'HoldUp'), (239, 'Frame'), (230, 'LiftUp'),
            (254, 'HoldSpaceBar'), (257, 'LiftSpaceBar'), (280, 'Frame'),
            (284, 'HoldLeft'), (313, 'Frame'), (299, 'LiftLeft'),
            (322, 'HoldSpaceBar'), (324, 'LiftSpaceBar'), (338, 'Frame'),
            (345, 'HoldF'), (347, 'LiftF'), (360, 'Frame'),
            (366, 'HoldW'), (379, 'Frame'), (393, 'Frame'), (403, 'Frame'), (405, 'LiftW'),
            (485, 'HoldLeft'), (506, 'Frame'), (502, 'LiftLeft'), (528, 'Frame'),
            (534, 'HoldRight'), (559, 'LiftRight'), (597, 'Frame'),
            (604, 'HoldF'), (606, 'LiftF'), (614, 'Frame'),
            (620, 'Escape'), (630, 'Frame')]
        if body:
            # Approach on the existing controller, switch cameras, restore the
            # survey, then close a second visit directly from the grove.
            actions.extend([(410,'HoldE'),(411,'LiftE'),(420,'HoldW'),(433,'Frame'),
                            (437,'LiftW'),(444,'HoldV'),(445,'LiftV'),(454,'Frame'),
                            (466,'HoldE'),(467,'LiftE'),(608,'HoldE'),(609,'LiftE')])
        if portrait:
            actions.extend([(510,'HoldT'),(511,'LiftT'),(516,'Frame'),(531,'HoldT'),(532,'LiftT')])
        if bookmark:
            actions.extend([(525,"HoldK"),(526,"LiftK")])
        if burst:
            # Repeated stills through the held view, without changing
            # movement, shutter inputs or the subsequent pan.
            actions.extend((tick,'Frame') for tick in (470,473,476,482,484))
        if photos:
            for shutter in ((74,270,479,520) if portrait else (74,270,479)):
                actions.extend([(shutter,'HoldO'),(shutter+1,'LiftO')])
        for delta, key in sorted(actions):
            cmd(t + delta + (160 if delta>30 else 0), key)
    cmd(197, 'Frame')
    for i in range(6):
        cmd(205 + 6*i, 'Down')
    cmd(265, 'Enter')
    cmd(282, 'Frame')
    start = 1160
    for seed in seeds:
        if not 0 <= seed <= 4294967295:
            raise ValueError('seed out of range')
        for offset, key in [(0, 'Frame'), (6, 'Down'), (12, 'Down'), (18, 'Down'),
                            (25, 'Enter'), (35, f'TypeSeed{seed}'), (48, 'Frame'), (60, 'Enter')]:
            cmd(start + offset, key)
        walk(start + 900)
        start += 1760 + 70*cancel
    cmd(start, 'Escape')
    cmd(start + 22, 'Frame')
    return ','.join(f'{t}:Genesis.BookRoute {k}' for t,k in commands)


def check(log, seeds, cancel=False, foam=False, folder=None, portrait=False, *, erosion=None):
    text = Path(log).read_text(encoding='utf8', errors='replace')
    if 'LogExit: Exiting.' not in text or re.search('Fatal error|Ensure condition failed|Log.*: Error:', text):
        raise ValueError('unclosed or failing run')
    rows = re.findall(r'PROVINCE_GRID (.*?)PROVINCE_WALK exit=1 ([^\n]+)', text, re.S)
    assert rows and len(rows)==text.count('PROVINCE_WALK open=1')==len(seeds)
    assert 'PROVINCE_TRUNK refused' not in text
    aborts = re.findall(r'PROVINCE_ABORT pieces=(\d+) frames=(\d+) restored=(\d) clear=(\d)',text)
    assert len(aborts)==text.count('PROVINCE_ABORT')==len(seeds)*int(cancel)
    assert all(int(n)>0 and int(f)>0 and ok==clear=='1' for n,f,ok,clear in aborts)
    batches = re.findall(r'PROVINCE_BATCH frames=(\d+) peak_ms=([\d.]+) work_ms=([\d.]+) pieces=(\d+)',text)
    if batches or cancel:
        assert len(batches)==len(seeds)
        tiles=re.findall(r'PROVINCE_TILES groups=(\d+) ground=(\d+) water=(\d+)',text)
        assert len(tiles)>=len(seeds)
        assert all(int(n)==256 and int(g)>int(w)>0 for n,g,w in tiles)
        assert all(int(f)>1 and float(work)>=float(peak)>0 and int(p)>0 for f,peak,work,p in batches)
        print('batches',batches,'cancelled',aborts)
    trees = re.findall(r'PROVINCE_TREE id=(\d+) model=(\w+) form=(\d+)', text)
    totals = re.findall(r'PROVINCE_GROVE spruce=(\d+) maple=(\d+) birch=(\d+)', text)
    assert trees and sum(sum(map(int,t)) for t in totals)==len(trees)
    if len(set(seeds))>=3:
        assert all(sum(map(int,v)) for v in zip(*totals))
    print('stems',len(trees),'models',len({t[1] for t in trees}), 'groves',totals)
    builds = re.findall(r'PROVINCE_GROVE [^\n]*?stamp=(\w+)', text)
    # Captured independently by SurveyGrid.cpp on the same generator.
    expected = {
        232: ('9fd5b4e0eb90aebe','38ba531f3b93862a'),
        204: ('26af11fa0fe41b8b','2bfa824293309d0b'),
        17437: ('7be1abe75f1a6b5c','e984271bb80a38c9'),
    }
    if erosion is not None:
        assert set(erosion)==set(seeds)
        expected={k:entry[1] for k,entry in erosion.items()}
    else:
        assert 'PROVINCE_PLUCK ' not in text
    if all(seed in expected for seed in seeds):
        assert builds == [stamp for seed in seeds for stamp in expected[seed]]
    falls=re.findall(r'PROVINCE_FALL terrain=(\w+) reach=(\d) paths=(\d+) head_m=([\d.]+)',text)
    assert len(falls)==text.count("PROVINCE_FOAM paths=")==text.count("PROVINCE_FROTH vertices=")==(len(seeds) if foam else 0)
    seen=set()
    for i,(seed,(visit,result)) in enumerate(zip(seeds,rows)):
        head = dict(p.split('=',1) for p in visit.splitlines()[0].split())
        assert int(head['seed'])==seed and head['falls']==head['open']
        if erosion is not None:
            assert head['open']=='1' and 'ground='+erosion[seed][0]+' ' in visit
        elif seed==232:
            assert head['open']=='1' and 'ground=99a651677a7bd471' in visit
        assert re.findall(r'PROVINCE_SITE falls=(\d)', visit)==(['1','0'] if head['open']=='1' else [])
        if head['open']=='1':
            legs = visit.split('PROVINCE_SITE falls=')
            if foam:
                terrain,reach,paths,drop=falls[i]
                assert f'ground={terrain} ' in visit and f'reach={reach} ' in legs[1]
                assert abs(float(drop)-float(re.search(r'drop_m=([\d.]+)',legs[1])[1]))<.001
                count,n=re.findall(r'PROVINCE_FOAM paths=(\d+) vertices=(\d+) registered=1',legs[1])[0]
                total,alpha=re.findall(r'PROVINCE_FROTH vertices=(\d+) visible_alpha=(\d+) collision=0',legs[1])[0]
                assert count==paths and n==total and 0<int(count)<=56
                assert 80*int(count)<=int(n)<=136*int(count) and 0<int(alpha)<=int(n)
            first = re.findall(r'PROVINCE_EYE .*?distance_m=([\d.]+)',legs[0])
            bank = re.findall(r'PROVINCE_EYE .*?distance_m=([\d.]+)',legs[1])
            assert first and bank and float(first[-1])>1. and float(bank[-1])-float(first[-1])>1.
        if portrait:
            assert head['open']=='1'
            assert len(re.findall(r'PROVINCE_PORTRAIT ',visit))==2
            segment=legs[1].split('PROVINCE_PORTRAIT ')
            assert len(segment)==3
            pick,back=[dict(p.split('=',1) for p in x.splitlines()[0].split()) for x in segment[1:]]
            assert back.pop('back')=='1' and [back[k] for k in 'xyz']==pick['from'].split(',')
            assert 0<int(pick['arms']) and 0<=int(pick['view'])<4 and 510<float(pick['hit_cm'])<650
            grove=text.split('PROVINCE_GRID ')[i].rsplit('PROVINCE_GROVE ',2)[-2]
            stem=re.findall(r"PROVINCE_TREE id="+pick['id']+" model="+pick['model']+r" form=101 age=\S+ x=(\S+) y=(\S+) z=\S+ lod=0 ",grove)
            assert len(stem)==1
            x,y=[float(pick[k]) for k in 'xy']
            assert abs(math.hypot(100*float(stem[0][0])-x,100*float(stem[0][1])-y)-550)<.02
            if folder is not None:
                pose=re.findall(r'GENESIS_PHOTO position=X=([\d.-]+) Y=([\d.-]+) Z=([\d.-]+)',segment[1])
                assert len(pose)==1 and segment[1].count('PROVINCE_PHOTO saved=1 ')==1
                assert math.dist(list(map(float,pose[0])),[x+500000,y,float(pick['z'])+161])<.02
            print('spruce',seed,pick['id'],'reach',pick['reach'],'arms',pick['arms'])
        if folder is not None:
            assert head['open']=='1'
            assert [leg.count('PROVINCE_PHOTO ') for leg in legs]==[2,1+int(portrait),0]
            files=re.findall(r'PROVINCE_PHOTO saved=1 file=(ScreenShot\d+\.png)',visit)
            assert len(files)==visit.count('GENESIS_PHOTO position=')==3+int(portrait)
            for file in files:
                assert file not in seen
                seen.add(file)
                path=folder/file
                assert path.stat().st_size>4096
                with path.open('rb') as f:
                    assert f.read(8)==b'\x89PNG\r\n\x1a\n'
                    f.seek(16)
                    assert int.from_bytes(f.read(4),'big')==1280 and int.from_bytes(f.read(4),'big')==720
                    f.seek(-12,2)
                    assert f.read()==b'\x00\x00\x00\x00IEND\xaeB\x60\x82'
            print('photos',seed,*files)
        fields = dict(p.split('=',1) for p in result.split())
        assert fields['restored']=='1' and float(fields['distance_m'])>1.
        eye = re.findall(r'PROVINCE_EYE frame=\d+ high=(\d) distance_m=([\d.]+) feet=(\S+) eye=(\S+)', visit)
        assert {h for h,*_ in eye}=={'0','1'}
        for high,d,foot,cam in eye:
            x,y,z = map(float,foot.split(','))
            a,b,c = map(float,cam.split(','))
            assert math.hypot(x-a,y-b)<.1 and abs(c-z-(4900 if int(high) else 161))<.1
        print(visit.splitlines()[0], result)


def compare(control, trial):
    def records(path):
        data=path.read_text(encoding="utf8", errors="replace")
        return re.findall(r'PROVINCE_(?:TREE|FIELD|GROVE|GRID|WALK|SITE) [^\r\n]+',data)
    a,b=records(control),records(trial)
    if len(a)!=len(b) or not a:
        raise ValueError(f'coverage changed from {len(a)} to {len(b)}')
    for i,(first,second) in enumerate(zip(a,b)):
        if first!=second:
            raise ValueError(f'record {i} changed from {first} to {second}')
    print('matched',len(a),'ordered tree, grass, terrain, bank and walking records')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('seeds',type=int,nargs='*')
    parser.add_argument('--check', type=Path)
    parser.add_argument('--cancel', action='store_true')
    parser.add_argument('--foam', action='store_true')
    parser.add_argument('--portrait',action='store_true')
    parser.add_argument('--body',action='store_true')
    parser.add_argument('--blocked-home',action='store_true')
    parser.add_argument('--bookmark',action='store_true')
    parser.add_argument('--burst',action='store_true')
    parser.add_argument('--compare', type=Path)
    parser.add_argument('--photos',type=Path,help='absolute profile screenshots directory')
    args=parser.parse_args()
    if args.blocked_home and not args.body:
        parser.error('blocked return needs --body')
    if args.bookmark and not args.portrait:
        parser.error('bookmark route needs --portrait')
    if args.compare and not args.check:
        parser.error('--compare requires --check')
    if args.check:
        seeds=args.seeds or [232]
        check(args.check,seeds,args.cancel,args.foam,args.photos,args.portrait)
        if args.body:
            from SurveyBody import inspect
            inspect(args.check.read_text(encoding='utf8',errors='replace'),seeds,args.blocked_home)
        if args.bookmark:
            data=args.check.read_text(encoding='utf8',errors='replace')
            assert data.count('PROVINCE_BOOKMARK site=2')==len(seeds)==data.count('PROVINCE_BOOKMARK ')
        if args.compare:
            baseline=args.compare.read_text(encoding="utf8",errors="replace")
            check(args.compare,seeds,'PROVINCE_ABORT' in baseline,'PROVINCE_FOAM paths=' in baseline)
            compare(args.compare,args.check)
    else:
        print(route(args.seeds or [232],args.cancel,args.photos is not None,args.portrait,args.bookmark,args.body,args.burst))
