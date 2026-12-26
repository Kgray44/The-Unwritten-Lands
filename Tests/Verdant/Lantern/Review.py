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

def review(source,out,*,failed_attempt=False):
    raw=json.loads(source.read_text());out=out.resolve()
    if out.drive.upper()!='D:' or not out.is_relative_to(Path(r'D:\UnwrittenLands\Evidence')):
        raise ValueError('Private evidence directory required')
    if failed_attempt:
        if raw['status']!='FAIL' or not raw.get('reason'):raise ValueError('Explicit failed native attempt receipt required')
    elif raw['status']!='PASS' or len(raw['evidence']['sites'])!=12:
        raise ValueError('Exact native identity gate required')
    prefix='FAILED DIAGNOSTIC / ' if failed_attempt else ''
    # The two explicit Wayfinder Frame commands produce menu screenshots.
    # Retain their exact receipt entries and exclude only those two from scene pairs.
    control_all,twin_all=inputs(raw,'Control',15),inputs(raw,'Twin',20)
    control,twin=control_all[2:],twin_all[2:]
    out.mkdir(parents=True,exist_ok=True);rows=[];menus=[]
    for i,name in enumerate(('Verdant destination chooser','Selected destination before resume')):
        with Image.open(control_all[i]) as c,Image.open(twin_all[i]) as t:
            c,t=c.convert('RGB'),t.convert('RGB')
            if c.size!=(1280,720) or t.size!=c.size:raise ValueError('Unmatched native menu dimensions')
            pair=Image.new('RGB',(1280,410),(27,28,29));d=ImageDraw.Draw(pair)
            d.text((12,10),prefix+name+' / original Wildwood',fill='white');d.text((650,10),'Wildwood - Lantern Hollow',fill='white')
            pair.paste(c.resize((640,360),Image.Resampling.LANCZOS),(0,40));pair.paste(t.resize((640,360),Image.Resampling.LANCZOS),(640,40))
            filename=f'Menu-{i+1}.png';pair.save(out/filename)
            menus.append({'name':name,'pair':filename,'control':str(control_all[i]),'twin':str(twin_all[i])})
    for i,name in enumerate(SITES):
        with Image.open(control[i]) as c,Image.open(twin[i]) as t:
            c,t=c.convert('RGB'),t.convert('RGB')
            if c.size!=(1280,720) or t.size!=c.size:raise ValueError('Unmatched native image dimensions')
            diff=ImageStat.Stat(ImageChops.difference(c,t)).mean
            luminance=[ImageStat.Stat(x.convert('L')).mean[0] for x in (c,t)]
            if any(v<1. or v>254. for v in luminance):raise ValueError(f'Blank or saturated screen at {name}')
            pair=Image.new('RGB',(1280,410),(27,28,29));draw=ImageDraw.Draw(pair)
            draw.text((12,10),prefix+f'{name} / Windows {raw["id"]} / original Wildwood',fill='white')
            draw.text((650,10),'Wildwood - Lantern Hollow',fill='white')
            pair.paste(c.resize((640,360),Image.Resampling.LANCZOS),(0,40));pair.paste(t.resize((640,360),Image.Resampling.LANCZOS),(640,40))
            filename=f'{i+1:02d}-{name.replace("/","-")}.png';pair.save(out/filename)
            rows.append({'site':name,'pair':filename,'source':str(control[i]),'twin':str(twin[i]),'mean_luminance':luminance,'mean_absolute_rgb_difference':diff})
    # Four actual authored-model views at the stationary camera. Pixel
    # changes are an observable scene-level witness, not a claim of isolated
    # GPU bone motion; inspect crown previews and wind provider data together.
    with Image.open(twin[13]) as c0,Image.open(twin[14]) as c1,Image.open(twin[15]) as b0,Image.open(twin[16]) as b1:
        a,b,c,d=[x.convert('RGB') for x in (c0,c1,b0,b1)]
        wind={'calm_mean_abs_rgb':ImageStat.Stat(ImageChops.difference(a,b)).mean,'breeze_mean_abs_rgb':ImageStat.Stat(ImageChops.difference(c,d)).mean,'calm_to_breeze_mean_abs_rgb':ImageStat.Stat(ImageChops.difference(a,c)).mean,'captures':[str(p) for p in twin[13:17]]}
        if digest(twin[15])==digest(twin[16]):raise ValueError('Breeze frames identical; no observable scene motion')
        sheet=Image.new('RGB',(1280,760),(27,28,29));draw=ImageDraw.Draw(sheet)
        for i,(img,label) in enumerate(zip((a,b,c,d),('Calm A','Calm B','Breeze A','Breeze B'))):
            x=(i%2)*640;y=(i//2)*380;draw.text((x+10,y+3),prefix+label,fill='white');sheet.paste(img.resize((640,360),Image.Resampling.LANCZOS),(x,y+20))
        sheet.save(out/'Wind-witness.png');wind['sheet']='Wind-witness.png'
    result={'wind_motion_screening':wind,'build':raw['id'],'source_revision':raw['sha'],'receipt_sha256':digest(source),'pairs':rows,'reentry':str(twin[-1]),'menu_frames':menus,'status':prefix+'VISUAL REVIEW REQUIRED: inspect individual matched originals and actual gameplay motion.','failed_reason':raw.get('reason') if failed_attempt else None}
    (out/'index.json').write_text(json.dumps(result,indent=2));return result

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('receipt',type=Path);p.add_argument('out',type=Path);p.add_argument('--failed-attempt',action='store_true');a=p.parse_args();print(json.dumps(review(a.receipt,a.out,failed_attempt=a.failed_attempt),indent=2))
