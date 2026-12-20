"""Private single-resident original skin and full motion review."""
from pathlib import Path
import runpy

here=Path(__file__).resolve().parent
motion=runpy.run_path(str(here/'BrushPass.py'))
apron=runpy.run_path(str(here/'BrushApronImport.py'))
review,require=apron['review'],apron['require']
LABEL,ROLES,RATE=(motion[k] for k in ('LABEL','ROLES','RATE'))
PIN=(1508444,'8f1af6358c389cad7760cd8c078e8fb69765124dae4ab0ee3b039be75497b29b',
     RATE,27,ROLES)
review['STUDIES'][LABEL]=PIN


def export():
    review['checkpoint']()
    raw=motion['study']()
    review['checked'](LABEL,raw)
    review['checkpoint']()
    runpy.run_path(str(here/'ExportStudies.py'))['save'](LABEL+'-147.glb',[raw])
    review['source'](LABEL)


class Passage(apron['Apron']):
    label,roles=LABEL,ROLES
    joins=apron['Apron'].joins+(
        ('Bound','Duck'),('Duck','LowIn'),('LowIn','LowHold'),
        ('Retreat','LowHold'),('LowOut','Recover'),
        ('LowHold','PivotLeft'),('LowHold','PivotRight'),
        ('PivotLeft','Retreat'),('PivotRight','Retreat'),
        ('PivotLeft','LowOut'),('PivotRight','LowOut'))


def audit():
    import unreal as ue
    require('-OriginalStudy147' in ue.SystemLibrary.get_command_line().split()
            and ue.SystemLibrary.get_engine_version().startswith('5.9.'),'private study only')
    return Passage(review['source'](LABEL)[0].read_bytes())


def trial():
    return review['trial'](LABEL,audit())


def inspect(mesh,clips):
    return review['review'](LABEL,mesh,clips,audit())
