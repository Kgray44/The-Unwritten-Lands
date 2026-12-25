"""Actual five-arm per-view final-gather screen trace diagnostic, no optical acceptance."""
import re,math,argparse,json
from pathlib import Path
from LightTransportSequence import A,S,C,CAL,FIELDS,require,med,close,image_stats,digest
NAMES=('Baseline','ExplicitOn','Off','RepeatOn','RestoredBaseline')
GI=re.compile(r'STUDIO_GI_SCREEN_SAMPLE arm=(\d+) epoch=(\d+) seq=(\d+) eye_frame=(\d+) scene_frame=(\d+) gather=([01]) reflection=([01]) global=(\d+) show=(\d+) hwgi=(\d+) vsm=(\d+) mode=(\d+) rt=(\d+) ism=(\d+) method=(\d+) bias=(\S+) min=(\S+) max=(\S+) highlight=(\S+) shadow=(\S+) bloom=(\S+)')
def inspect(log,profile,commit,attempt,exit_code):
 data=log.read_text(encoding='utf8',errors='replace');profile=profile.resolve()
 require(exit_code==0 and 'LogExit: Exiting.' in data and not re.search(r'STUDIO_TRANSPORT_SEQUENCE_FAIL|Fatal error|STUDIO_ART failed|STUDIO_WORLD refused',data),'Actual native failure')
 require(re.findall(r'GENESIS_BUILD ([^\r\n]*)',data)==[f'Studio {attempt} revision={commit[:8]}'],'Exact source')
 require(data.count('STUDIO_TRANSPORT_SEQUENCE_CAMERA ')==1 and data.count('STUDIO_TRANSPORT_SEQUENCE_COMPLETE arms=5 samples_per_arm=12 restored_auto=1')==1,'Actual camera/terminal')
 require('STUDIO_TRANSPORT_REGION name=Forest ' in data and 'STUDIO_TRANSPORT_SEAT_RESIDENCY region=Forest ' in data and re.search(r'STUDIO_REFERENCE_VOLUME admitted=1 changed=[01] before=[01] after=1',data),'Actual ordinary forest physical seat/volume')
 require(re.search(r'RADIANCE_DEVICE allowed=1 requested=1 enabled=1 sun=0 lumen=1 lighting=0 fog=0',data),'Actual HWGI mode0 and VSM sun policy')
 arms=A.findall(data);samples=S.findall(data);caps=C.findall(data);g=GI.findall(data)
 require(len(arms)==len(caps)==5 and len(samples)==len(g)==60 and not CAL.findall(data),'Actual five auto arms / no fixed exposure calibration')
 rows=[];previous_eye=previous_scene=previous_start=previous_epoch=0;dimensions=None;initial=None;policy=None
 for i,name in enumerate(NAMES):
  arm,epoch,start=map(int,arms[i][:3])
  require(arm==i and epoch>previous_epoch and start>previous_start and arms[i][3]=='baseline' and arms[i][4]=='0','Actual auto full flags epoch')
  require(tuple(map(int,caps[i][:2]))==(i,epoch) and caps[i][2]==name and caps[i][3]=='31' and caps[i][6]=='0','Exact capture/flags')
  values=[]
  for seq,(sample,proof) in enumerate(zip(samples[i*12:(i+1)*12],g[i*12:(i+1)*12])):
   a,b,c,eye,scene,mask,fixed=map(int,sample[:7]);v=dict(zip(FIELDS,map(float,sample[7:])))
   require((a,b,c,mask,fixed)==(i,epoch,seq,31,0) and eye>previous_eye and scene>previous_scene and eye>=scene>=start and eye-scene<=10,'Actual increasing same-epoch scene and eye')
   require(tuple(map(int,proof[:5]))==(a,b,c,eye,scene),'Renderer per-view proof must match sample')
   gather,reflection,glob,show,hw,vsm,mode,rt,ism,method=map(int,proof[5:15]);lens=tuple(map(float,proof[15:]))
   if initial is None:initial=gather;policy=(reflection,method,lens)
   require(gather==(initial if i in (0,4) else int(i!=2)) and (glob,show,hw,vsm,mode,rt,ism)==(1,1,1,1,0,1,1),'Final-gather screen gate/actual hardware policy')
   require((reflection,method,lens)==policy and all(map(math.isfinite,lens)),'Unchanged reflection/lens configuration')
   require(all(map(math.isfinite,v.values())) and min(v['scene_pre'],v['eye_pre'],v['previous_exposure'])>0 and 0<=v['p10']<=v['p50']<=v['p90'],'Actual finite pre-exposure corrected scene sample')
   previous_eye=eye;previous_scene=scene;values.append(v)
  require(tuple(map(int,caps[i][4:6]))==(previous_eye,previous_scene),'Capture exact final sample')
  m={k:med([v[k]for v in values])for k in FIELDS}
  require(all(close(m[k],float(caps[i][j]))for k,j in (('previous_exposure',8),('scene_pre',9),('p50',10))),'Exact capture median')
  file=f'StudioGIScreen{i:02}_{name}.png';require(caps[i][11]==file,'Exact capture name')
  matches=list((profile/'Saved/Screenshots').rglob(file));require(len(matches)==1,'Actual capture missing/duplicate')
  path=matches[0].resolve();require(path.is_relative_to(profile),'Private capture escaped');stats=image_stats(path)
  if dimensions is None:dimensions=stats['dimensions']
  require(dimensions==stats['dimensions'],'Actual output dimensions')
  rows.append(dict(arm=i,name=name,gather=(initial if i in (0,4) else int(i!=2)),scene_medians=m,screenshot=dict(path=str(path),sha256=digest(path),**stats)))
  previous_start=start;previous_epoch=epoch
 def ratio(a,b):
  return {k:rows[a]['scene_medians'][k]/rows[b]['scene_medians'][k] if rows[b]['scene_medians'][k]>0 else None for k in ('p10','p50','p90','ground75','centre75')}
 restore=ratio(4,0);repeat=ratio(3,1);stable=all(v is not None and .85<=v<=1.15 for v in list(restore.values())+list(repeat.values()))
 return dict(status='MEASURED_FINAL_GATHER_SCREEN_GATE_DIAGNOSTIC_ONLY' if stable else 'HOLD_RESTORATION_OR_REPEAT_UNSETTLED',source=commit,attempt=attempt,log_sha256=digest(log),initial_gather=initial,policy=policy,arms=rows,restore_ratio=restore,repeat_on_ratio=repeat,off_vs_on_ratio=ratio(2,1),publication_authority=False,release_eligible=False,limitations='Actual final renderer per-view gate, not independent GPU pass dispatch; auto exposure was unchanged in configuration but may naturally respond; scene-linear samples already pre-exposure corrected. Screen tracing cannot by itself prove a missing asset, Surface Cache validity or GI fix.')
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--log',type=Path,required=True);p.add_argument('--profile',type=Path,required=True);p.add_argument('--commit',required=True);p.add_argument('--attempt',required=True);p.add_argument('--exit-code',type=int,required=True);x=p.parse_args();print(json.dumps(inspect(x.log,x.profile,x.commit,x.attempt,x.exit_code),indent=2))
