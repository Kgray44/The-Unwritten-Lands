"""Package the checked parts as one download and fingerprint the release."""
from pathlib import Path
import zipfile,hashlib,sys
D=Path(sys.argv[1])
with zipfile.ZipFile(D/'Parts.zip','w',compression=zipfile.ZIP_DEFLATED,compresslevel=9) as out:
    import json
    song=json.loads((D/'song.json').read_text(encoding='utf-8-sig'))
    for p in sorted((D/'Parts').iterdir()):
        if p.stem=='Piano' and not song.get('piano'):continue
        if p.stem!='Piano' and p.name[:2] not in {f'{k:02}' for k in song['order']}:continue
        if p.suffix in ('.mid','.musicxml','.pdf'):
            out.writestr(p.name,p.read_bytes())
with zipfile.ZipFile(D/'Parts.zip') as z:
    assert z.testzip() is None
    print(len(z.namelist()),'files')
with (D/'SHA256SUMS').open('w',newline='') as f:
    for p in sorted(D.rglob('*')):
        if p.is_file() and 'Parts' not in p.parts and p.name!='SHA256SUMS':
            f.write(hashlib.sha256(p.read_bytes()).hexdigest()+'  '+p.relative_to(D).as_posix()+'\n')
