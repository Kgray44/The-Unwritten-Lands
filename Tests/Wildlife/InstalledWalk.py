"""Link the selected physical Wildwood admission to the eye and exit route.

Read only. Does not create a ticket, approve a body or alter an existing
profile. Run on the completed Interrupt log, never on stitched logs.
"""
import argparse
from pathlib import Path
import re

import RibPair
import ShelterWalk as walk

KEY = 2712963596
EVENT = 10167019767438754
TREE = 876188467258
STAMP = '935b84b7db428fe9'
require = walk.require
only = walk.only


def check_exteriors(area,generation):
    # The direct ray stays a negative control on two hillsides. No animal
    # is admitted by this reader or by the terrain measurements alone.
    expected = {9537249463940356182,9537249463941399647,9537249463942456557,
                10167019767438754,4775490795692595488,10174350292858682885}
    rows = re.findall(rf"WOODLAND_EXTERIOR event=(\d+) generation={generation} "
                      r"straight_blocked=([02]) segments=16 max_delta_cm=([\d.]+)",area)
    require(len(rows)==area.count("WOODLAND_EXTERIOR ")==6,"incomplete exterior")
    require({int(row[0]) for row in rows}==expected,"different exterior")
    for event,blocked,delta in rows:
        require(0 <= float(delta) <= 16., "outside measured height")
        require((blocked=="2")== (int(event) in (9537249463942456557,10174350292858682885)),
                "changed straight-path control")


def installation(area,revision):
    # The menu trial can advance to a fresh world in the same log. The
    # next visit must re-establish all of these links independently.
    require(revision in (3302,3303),'unknown derivative')
    for name,count in (('WOODLAND_FOOTING ',1),('WOODLAND_BODY ',1),
                       ('WILDS_SUPPORT ',3),('WOODLAND_RETIRE ',1),
                       ('WILDS_COVER begin=',1),('WILDS_COVER end=',1)):
        require(area.count(name)==count,'wrong cardinality '+name)
    generation,source=only(rf'WILDS_COVER begin=(\d+) source=(\d+) digest=845b1ddb receipt={STAMP} residents=3\b',area)
    require(int(generation)>int(source)>0,'stale ticket')
    if "WOODLAND_EXTERIOR " in area:
        check_exteriors(area, generation)
    instance=only(rf'WILDS_CHAMBER key={KEY} event={EVENT} generation={generation} instance=(\d+) ',area)
    footing=(rf'WOODLAND_FOOTING ok=1 generation={generation} event=0 tier=-?\d+ part=-?\d+ '
             r'logs=6 arches=3 sheets=24 rails=378 datums=66 pads=144 air=18 stops=66 ')
    order=[
        r'WOODLAND_FIRST preview=1 [^\r\n]*logs=6 arches=3 [^\r\n]*stamp='+STAMP+r' granted=0 ',
        r'WOODLAND_EARLY count=\d+ ids=[a-f0-9]{16} parts=477 stamp='+STAMP+' ',
        footing,rf'WILDS_CHAMBER key={KEY} event={EVENT} generation={generation} ',
        rf'WILDS_COVER begin={generation} ',
        rf'WOODLAND_BODY installed=1 version={revision} source={source} generation={generation} stamp={STAMP}\b',
        rf'WILDS_VISIT app=[a-fA-F0-9]{{32}} world=[a-fA-F0-9]{{32}} key={KEY} member=\d+ '
        rf'site={EVENT} parent={TREE} generation={generation}\b',
        rf'WILDS_WALK start={KEY} mode=(?:Interrupt|Withdraw) generation={generation} ']
    surface=None
    worst=0.
    for label in ('approach','roof','return'):
        tag=(rf'WILDS_SUPPORT view={label} key={KEY} generation={generation} event={EVENT} '
             rf'tree={TREE} instance={instance} ')
        hit=only(tag+r'surface=(\d+) face=(\d+) probes=9 mount_cm=([\d.]+) floor_cm=([\d.]+) '
                 r'collision_cm=([\d.]+) ok=1\b',area)
        require(int(hit[0])>0 and (surface is None or hit[:2]==surface),'changed support between looks')
        surface=hit[:2]
        worst=max(worst,*map(float,hit[2:]))
        require(worst<=.005,'ground or placement beyond .05 mm')
        order.extend([tag,rf'WILDS_SCREEN view={label} key={KEY} generation={generation} event={EVENT} '])
    order.extend([rf'WILDS_COVER end={generation} residents=3 ',
                  rf'WOODLAND_RETIRE generation={generation} requested=1 empty=1\b'])
    end=0
    for pattern in order:
        matches=list(re.finditer(pattern,area))
        require(len(matches)==1 and matches[0].start()>=end,'missing, repeated or out of sequence '+pattern)
        end=matches[0].end()
    return int(source),int(generation),10.*worst


def verify(text,revision,bark=False):
    walk.verify(text,'Wildwood',KEY,'Interrupt',True,True)
    RibPair.both(text,'Wildwood',KEY,revision,bark)
    visits=text.split('VALLEY_GENESIS recipe=8')[1:]
    require(len({a.count("WOODLAND_EXTERIOR ") for a in visits})==1,"changed exterior treatment")
    first,second=[installation(a,revision) for a in visits]
    require(second[0]>first[1],'recycled survey')
    return first,second


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log',type=Path)
    parser.add_argument('--revision',required=True,type=int,choices=(3302,3303))
    args=parser.parse_args()
    one,two=verify(args.log.read_text(errors='replace'),args.revision)
    print('PASS linked Wildwood visits (survey, generation, error mm)',one,two)
