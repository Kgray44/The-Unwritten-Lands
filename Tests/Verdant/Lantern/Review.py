"""Prepare private matched visual contact sheets from a native gate receipt.

Uses exact verified screenshot hashes and original images, not thumbnails from
an unrelated revision. The generated sheets stay on D: and do not publish to
Git. Pixel statistics are screening evidence, not an aesthetic or geometry pass.
"""
from pathlib import Path
import argparse,hashlib,json
from PIL import Image,ImageDraw,ImageStat,ImageChops

SITES=('Spawn','Ground','Dense','Edge','Clearing','Bend','Bank','Rock','RockLow','RockHigh','High','Offtrail','Walk/Run/Look')

def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def inputs(receipt,name,count):
    row=receipt['outputs'][name];profile=Path(row['profile']).resolve()
    if profile.drive.upper()!='D:' or not profile.name.startswith(f'BookRoute-Lantern{name}'):
        raise ValueError('Private native profile required')
    paths=[]
    for cap in row['captures']:
        path=(profile/cap['path']).resolve()
        if not path.is_relative_to(profile) or not path.is_file() or digest(path)!=cap['sha256']:
            raise ValueError('Screenshot receipt mismatch')
        paths.append(path)
    if len(paths)!=count:raise ValueError(f'Unexpected {name} screenshot order/count')
    return paths

def review(source,out):
    raw=json.loads(source.read_text());out=out.resolve()
    if out.drive.upper()!='D:' or not out.is_relative_to(Path(r'D:\UnwrittenLands\Evidence')):
        raise ValueError('Private evidence directory required')
    if raw['status']!='PASS' or len(raw['evidence']['sites'])!=12:
        raise ValueError('Exact native identity gate required')
    control,twin=inputs(raw,'Control',13),inputs(raw,'Twin',14)
    out.mkdir(parents=True,exist_ok=True);rows=[]
    for i,name in enumerate(SITES):
        with Image.open(control[i]) as c,Image.open(twin[i]) as t:
            c,t=c.convert('RGB'),t.convert('RGB')
            if c.size!=(1280,720) or t.size!=c.size:raise ValueError('Unmatched native image dimensions')
            diff=ImageStat.Stat(ImageChops.difference(c,t)).mean
            luminance=[ImageStat.Stat(x.convert('L')).mean[0] for x in (c,t)]
            if any(v<1. or v>254. for v in luminance):raise ValueError(f'Blank or saturated screen at {name}')
            pair=Image.new('RGB',(1280,410),(27,28,29));draw=ImageDraw.Draw(pair)
            draw.text((12,10),f'{name} / Windows {raw["id"]} / original Wildwood',fill='white')
            draw.text((650,10),'Wildwood - Lantern Hollow',fill='white')
            pair.paste(c.resize((640,360),Image.Resampling.LANCZOS),(0,40));pair.paste(t.resize((640,360),Image.Resampling.LANCZOS),(640,40))
            filename=f'{i+1:02d}-{name.replace("/","-")}.png';pair.save(out/filename)
            rows.append({'site':name,'pair':filename,'source':str(control[i]),'twin':str(twin[i]),'mean_luminance':luminance,'mean_absolute_rgb_difference':diff})
    result={'build':raw['id'],'source_revision':raw['sha'],'receipt_sha256':digest(source),'pairs':rows,'reentry':str(twin[-1]),'status':'VISUAL REVIEW REQUIRED: inspect individual matched originals and actual gameplay motion.'}
    (out/'index.json').write_text(json.dumps(result,indent=2));return result

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('receipt',type=Path);p.add_argument('out',type=Path);a=p.parse_args();print(json.dumps(review(a.receipt,a.out),indent=2))
