"""Drive the solo terrain survey through the same menu and held keys as the player."""
import argparse
import math
from pathlib import Path
import re


def route(seeds):
    commands = []
    def cmd(t, key):
        commands.append((t, key))
    def walk(t):
        for i in range(4):
            cmd(t + i*5, 'Down')
        for delta, key in [
            (22, 'Frame'), (30, 'Enter'), (70, 'Frame'),
            (78, 'HoldW'), (114, 'Frame'), (149, 'Frame'), (162, 'LiftW'),
            (164, 'HoldRight'), (196, 'Frame'), (212, 'LiftRight'),
            (216, 'HoldUp'), (239, 'Frame'), (249, 'LiftUp'),
            (254, 'HoldSpaceBar'), (257, 'LiftSpaceBar'), (280, 'Frame'),
            (284, 'HoldLeft'), (313, 'Frame'), (316, 'LiftLeft'),
            (322, 'HoldSpaceBar'), (324, 'LiftSpaceBar'), (338, 'Frame'),
            (345, 'HoldF'), (347, 'LiftF'), (360, 'Frame'),
            (366, 'HoldW'), (399, 'Frame'), (441, 'Frame'), (473, 'Frame'), (484, 'LiftW'),
            (485, 'HoldLeft'), (506, 'Frame'), (527, 'LiftLeft'), (528, 'Frame'),
            (534, 'HoldRight'), (596, 'LiftRight'), (597, 'Frame'),
            (604, 'HoldF'), (606, 'LiftF'), (614, 'Frame'),
            (620, 'Escape'), (630, 'Frame')]:
            cmd(t + delta, key)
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
        start += 1600
    cmd(start, 'Escape')
    cmd(start + 22, 'Frame')
    return ','.join(f'{t}:Genesis.BookRoute {k}' for t,k in commands)


def check(log, seeds):
    text = Path(log).read_text(encoding='utf8', errors='replace')
    if 'LogExit: Exiting.' not in text or re.search('Fatal error|Ensure condition failed|Log.*: Error:', text):
        raise ValueError('unclosed or failing run')
    rows = re.findall(r'PROVINCE_GRID (.*?)PROVINCE_WALK exit=1 ([^\n]+)', text, re.S)
    assert rows and len(rows)==text.count('PROVINCE_WALK open=1')==len(seeds)
    assert 'PROVINCE_TRUNK refused' not in text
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
    if all(seed in expected for seed in seeds):
        assert builds == [stamp for seed in seeds for stamp in expected[seed]]
    for seed, (visit, result) in zip(seeds, rows):
        head = dict(p.split('=',1) for p in visit.splitlines()[0].split())
        assert int(head['seed'])==seed and head['falls']==head['open']
        if seed==232:
            assert head['open']=='1' and 'ground=99a651677a7bd471' in visit
        assert re.findall(r'PROVINCE_SITE falls=(\d)', visit)==(['1','0'] if head['open']=='1' else [])
        if head['open']=='1':
            legs = visit.split('PROVINCE_SITE falls=')
            first = re.findall(r'PROVINCE_EYE .*?distance_m=([\d.]+)',legs[0])
            bank = re.findall(r'PROVINCE_EYE .*?distance_m=([\d.]+)',legs[1])
            assert first and bank and float(first[-1])>1. and float(bank[-1])-float(first[-1])>1.
        fields = dict(p.split('=',1) for p in result.split())
        assert fields['restored']=='1' and float(fields['distance_m'])>1.
        eye = re.findall(r'PROVINCE_EYE frame=\d+ high=(\d) distance_m=([\d.]+) feet=(\S+) eye=(\S+)', visit)
        assert {h for h,*_ in eye}=={'0','1'}
        for high,d,foot,cam in eye:
            x,y,z = map(float,foot.split(','))
            a,b,c = map(float,cam.split(','))
            assert math.hypot(x-a,y-b)<.1 and abs(c-z-(4900 if int(high) else 161))<.1
        print(visit.splitlines()[0], result)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('seeds',type=int,nargs='*')
    parser.add_argument('--check', type=Path)
    args=parser.parse_args()
    if args.check:
        check(args.check,args.seeds or [232])
    else:
        print(route(args.seeds or [232]))
