"""Compare two independent V10 builds after the ordinary interrupt proofs.

Core only, extra -WarrenSight -WarrenCover -WarrenRib on both. The
3303 build needs the separately approved Relics 32fe219a selector,
prepared derivatives and matching community. No cross-build save or
asset swaps. The L2 control gap is required on the old mesh.
"""
import argparse
from pathlib import Path
import re
import SightProof as sight

require = sight.require
DEPTH = {3302:(43.9300,44.0134,None,45.3385), 3303:(36.183,36.383,36.872,36.614)}


def sample(text,key,generation,event,instance,revision,bark=False):
    result = sight.observe(text,key,generation,event,instance)
    stem = 'SM_Blowdown_Undercut'+('Rib' if revision==3303 else '')+'_Physical'
    if bark:
        require(revision==3303,'7901 needs the 3303 rib')
        stem='SM_Blowdown_UndercutBark_Physical'
    asset = '/Game/UnwrittenLands/Verdant/Relics/'+stem+'.'+stem
    expected = f'key={key} generation={generation} event={event} instance={instance} revision={revision} asset={asset}'
    labels = ('approach','roof','return')
    rows = re.findall(r'WILDS_RIB view=([^\r\n]+)',text)
    require(rows==[label+' '+expected for label in labels],'missing or mismatched installed derivative')
    stamps = re.findall(r'WILDS_(RIB|OPTICS) view=(\w+)',text)
    require(stamps==[(kind,label) for label in labels for kind in ('RIB',)+('OPTICS',)*4],
            'asset must precede its own optical reads')
    faces = tuple(map(int,re.findall(r'WILDS_OPTICS .*?faces=(\d+)',text)))
    require(faces==(2888,1832,1224,820)*3,'wrong 454 triangle counts')
    measurements = re.findall(r'WILDS_OPTICS .*?rib_cm=([-\d.]+) mesh_cm=([-\d.]+)',text)
    require(len(measurements)==12,'missing rib probes')
    for (_,tier,*_), (body,front) in zip(result,measurements):
        # The separate +Y line is inside the level local instance, not
        # from a player eye. Allow 1 mm on the independent physics hit.
        require(abs(float(body)-33.839)<.1,'changed rigid body or different hit')
        wanted = DEPTH[revision][tier]
        require(float(front)==-1. if wanted is None else abs(float(front)-wanted)<.01,
                'wrong first surface for LOD '+str(tier))
    return result


def both(text,place,key,revision,bark=False):
    sight.verify(text,place,key)
    reports = []
    for area in text.split('VALLEY_GENESIS recipe=8')[1:]:
        generation = sight.walk.only(rf'WILDS_WALK start={key} mode=\w+ generation=(\d+) ',area)
        event,instance = sight.walk.only(rf'WILDS_CHAMBER key={key} event=(\d+) generation={generation} instance=(\d+)',area)
        trace = area.split(f'WILDS_WALK start={key} ')[1].split('WILDS_WALK event=guarded ')[0]
        reports.append((event,sample(trace,key,generation,event,instance,revision,bark)))
    require(len(reports)==2 and reports[0][0]==reports[1][0],'habitat event changed across visits')
    return reports


if __name__=='__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('place',choices=sight.walk.KEYS)
    p.add_argument('old',type=Path)
    p.add_argument('revised',type=Path)
    p.add_argument('--key',type=int)
    opts = p.parse_args()
    key = opts.key if opts.key is not None else sight.walk.KEYS[opts.place][0]
    require(key in sight.walk.KEYS[opts.place],'unsigned resident')
    a = both(opts.old.read_text(errors='replace'),opts.place,key,3302)
    b = both(opts.revised.read_text(errors='replace'),opts.place,key,3303)
    require(a[0][0]==b[0][0],'different site events')
    for i,(_,frames) in enumerate(b):
        print('revised visit',i+1,'view, tier, collision-only, mesh-only, side delta cm')
        for row in frames:
            print(*row)
    print('PASS paired 454 history and side rib geometry. Review actual eye frames separately.')
