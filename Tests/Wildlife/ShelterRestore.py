"""Core's private 24 Hz, two-process warren walk. No launcher or save writes.

Use the ordinary ShelterWalk.py Interrupt route with --cover and --signs
in a new BookRoute-* private profile. Require -WaymarkTest -CoveMenuReview
-WarrenWalk -WildsAudit -WarrenSigns -WildTravel -WarrenCover and the fresh
physical flags from ShelterWalk. After clean exit, record the SHA printed
by --snapshot PROFILE. Reuse this exact directory with -WayfinderSkipFront
and the load CSV printed by this file, same site and physical flags, 1920
frames. After exit run --snapshot PROFILE --check FIRST_LOG LOAD_LOG SHA.
Review the photographs from both runs. This verifies renewed habitat
identity, not persistence of a live pose or a multiplayer session.
"""
import argparse
import re
import sys
from pathlib import Path

import ShelterWalk as walk


def cove():
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'Verdant'))
    import Cove
    return Cove


def restart(place, key):
    before,rest = cove().book_route('load',place).split('1330:Input.+key W')
    walk.require(rest and before.endswith('1320:Shot,'), 'changed load timing')
    return (before+'1322:Input.+key V,1323:Input.-key V,'
            f'1330:Genesis.WarrenWalk {key} Withdraw,1360:Genesis.BookRoute ReadEye,'
            '1361:Shot,1860:Shot')


def actions(text):
    rows = re.findall(r'VALLEY_RETURN action=(\w+) version=(\d+) id=([A-Fa-f0-9]{32}) '
                      r'digest=([a-f0-9]{8}) x=([-\d.]+) y=([-\d.]+)',text)
    walk.require(len(rows)==text.count('VALLEY_RETURN action='),'incomplete waymark')
    return rows


def saved_world(first, load, digest):
    a,b = actions(first),actions(load)
    walk.require(len(a)==6 and len(b)==2, 'unexpected save or restore count')
    other,home = b
    walk.require(other[:2]==('visited','7') and home[:2]==('visited','8') and
                 other[2]!=home[2] and home[2]!='0'*32 and home[3]==digest and
                 a[:2]==[('saved',*a[0][1:]),('visited',*a[0][1:])] and
                 a[0][1:4]==home[1:4] and a[2:]==[('saved',*home[1:]),('saved',*other[1:]),*b],
                 'different world, mark or position')
    return home[2]


def link(visits, world, key):
    previous = []
    for text,generation,sign in visits:
        app,world_id,actual,member,site,parent,admission = walk.only(
            r'WILDS_VISIT app=([A-Fa-f0-9]{32}) world=([A-Fa-f0-9]{32}) key=(\d+) '
            r'member=(\d+) site=(\d+) parent=(\d+) generation=(\d+)',text)
        walk.require(app!='0'*32 and world_id==world and int(actual)==key and
                     int(admission)==generation and generation>0 and
                     (member,site,parent)==sign[:3],'stale chamber or unrelated resident')
        walk.require(text.index('WILDS_COVER begin=')<text.index('WILDS_VISIT app=')<
                     text.index('WILDS_WALK start='),'unbound walk')
        previous.append((app,sign))
    walk.require(len(previous)==3 and previous[0]==previous[1] and
                 previous[0][0]!=previous[2][0] and previous[0][1]==previous[2][1],
                 'same process, different rabbit, changed site or missing sign')


def verify(first,load,place,key,before,after):
    walk.require(re.fullmatch('[a-f0-9]{64}',before) and before==after,'changed save bytes')
    walk.verify(first,place,key,'Interrupt',True,True)
    walk.verify(load,place,key,'Withdraw')
    world = saved_world(first,load,walk.PROOF[place][0])
    pieces = (first.split('VALLEY_GENESIS recipe=8')[1:]+load.split('VALLEY_GENESIS recipe=8')[1:])
    visits = []
    for i,data in enumerate(pieces):
        generation = int(walk.only(r'WILDS_WALK start=\d+ mode=\w+ generation=(\d+)',data))
        sign = walk.sign(data,key,place,generation)
        walk.require(sign[1]==walk.cover(data,key,generation,0. if not i else 1.8,place),
                     'sign and entrance disagree')
        visits.append((data,generation,sign))
    link(visits,world,key)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('place',choices=walk.KEYS)
    p.add_argument('--key',type=int)
    p.add_argument('--snapshot',type=Path)
    p.add_argument('--check',nargs=3,metavar=('FIRST_LOG','LOAD_LOG','SHA'))
    a=p.parse_args()
    key=a.key if a.key is not None else walk.KEYS[a.place][0]
    if key not in walk.KEYS[a.place] or (a.check and not a.snapshot):
        p.error('invalid resident or missing profile')
    if a.snapshot:
        profile=a.snapshot.resolve(strict=True)
        walk.require(profile.name.startswith('BookRoute-') and profile.parent.name=='Tests',
                     'only an isolated BookRoute profile')
        walk.require(__debug__,'Cove snapshot requires Python assertions')
        digest=cove().snapshot(profile)
        if a.check:
            first,load,before=a.check
            verify(Path(first).read_text(errors='replace'),Path(load).read_text(errors='replace'),
                   a.place,key,before,digest)
            print('PASS',a.place,key,'two processes, three visits, same physical habitat and save bytes')
        else:
            print(digest)
    else:
        print(restart(a.place,key))
