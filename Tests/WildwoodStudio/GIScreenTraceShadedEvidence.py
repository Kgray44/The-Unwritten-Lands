"""Actual shaded first-person GI diagnostic, fixed 120-sample arms; preserve original bright-edge evidence."""
import re,math,argparse,json
from pathlib import Path
from LightTransportSequence import A,S,C as C12,CAL,FIELDS,require,med,close,image_stats,digest
C=re.compile(C12.pattern.replace("samples=12","samples=120"))
NAMES=('Baseline','ExplicitOn','Off','RepeatOn','RestoredBaseline')
GI=re.compile(r'STUDIO_GI_SCREEN_SAMPLE arm=(\d+) epoch=(\d+) seq=(\d+) eye_frame=(\d+) scene_frame=(\d+) gather=([01]) reflection=([01]) global=(\d+) show=(\d+) hwgi=(\d+) vsm=(\d+) mode=(\d+) rt=(\d+) ism=(\d+) method=(\d+) bias=(\S+) min=(\S+) max=(\S+) highlight=(\S+) shadow=(\S+) bloom=(\S+)')
def inspect(log,profile,commit,attempt,exit_code):
 data=log.read_text(encoding='utf8',errors='replace');profile=profile.resolve()
 require(exit_code==0 and 'LogExit: Exiting.' in data and not re.search(r'STUDIO_TRANSPORT_SEQUENCE_FAIL|Fatal error|STUDIO_ART failed|STUDIO_WORLD refused',data),'Actual native failure')
 require(re.findall(r'GENESIS_BUILD ([^\r\n]*)',data)==[f'Studio {attempt} revision={commit}'],'Exact source')
 require(data.count('STUDIO_TRANSPORT_SEQUENCE_CAMERA ')==1 and data.count('STUDIO_TRANSPORT_SEQUENCE_COMPLETE arms=5 samples_per_arm=120 restored_auto=1')==1,'Actual camera/terminal')
 require('STUDIO_TRANSPORT_REGION name=Forest ' in data and 'STUDIO_TRANSPORT_SEAT_RESIDENCY region=Forest ' in data and re.search(r'STUDIO_REFERENCE_VOLUME admitted=1 changed=[01] before=[01] after=1',data),'Actual ordinary forest physical seat/volume')
 require(re.search(r'RADIANCE_DEVICE allowed=1 requested=1 enabled=1 sun=0 lumen=1 lighting=0 fog=0',data),'Actual HWGI mode0 and VSM sun policy')
 arms=A.findall(data);samples=S.findall(data);caps=C.findall(data);g=GI.findall(data)
 require(len(arms)==len(caps)==5 and len(samples)==len(g)==600 and not CAL.findall(data),'Actual five auto arms / no fixed exposure calibration')
 def records(marker):return [dict(re.findall(r'(\w+)=([^\s]+)',v))for v in re.findall(marker+r' ([^\r\n]+)',data)]
 physical=records('STUDIO_GI_SHADE_PHYSICAL');baseline=records('STUDIO_GI_SHADE_BASELINE');admitted=records('STUDIO_GI_SHADE_ADMITTED')
 require(len(admitted)==1 and admitted[0]['first_person']=='1' and admitted[0]['frozen_pose']==admitted[0]['before_arms']=='1' and 0<=int(admitted[0]['candidate'])<4 and 0<=int(admitted[0]['heading'])<4,'Actual first-person selected physical candidate before arms')
 chosen=admitted[0];shade_physical=[v for v in physical if v['candidate']==chosen['candidate'] and v['heading']==chosen['heading']];shade_baseline=[v for v in baseline if v['candidate']==chosen['candidate'] and v['heading']==chosen['heading']]
 require(len(shade_physical)==len(shade_baseline)==1 and shade_physical[0]['admit']==shade_baseline[0]['admit']=='1' and sum(v['admit']=='1'for v in baseline)==1,'Single pre-treatment admitted dark view')
 require(all(float(shade_physical[0][k])<=.25 for k in ('eye_sky','ground_sky')) and all(float(shade_physical[0][k])>=.60 for k in ('eye_blocked30','ground_blocked30')) and int(shade_physical[0]['rays_eye'])>0 and int(shade_physical[0]['rays_ground'])>0,'Actual raster depth physical canopy/receiver admission')
 require(0<float(shade_baseline[0]['scene_p50'])<=.0025 and float(shade_baseline[0]['scene_p90'])<=.06 and float(shade_baseline[0]['ground75'])<=.012 and shade_baseline[0]['first_person']=='1','Actual pre-treatment scene-linear dark view')
 camera=records('STUDIO_TRANSPORT_SEQUENCE_CAMERA');require(len(camera)==1 and math.dist(tuple(map(float,camera[0]['eye'].split(','))),tuple(map(float,shade_physical[0]['eye_cm'].split(','))))<=1.,'Actual selected first-person eye position matches physical sky witness')
 times=records('STUDIO_GI_SHADED_SAMPLE_TIME');require(len(times)==600,'Actual fixed sample timing records')
 light_owners={};light_stable=True
 for marker in ('STUDIO_LIGHT_STAGE','STUDIO_LIGHT_KEY','STUDIO_LIGHT_SKY','STUDIO_LIGHT_FOG'):
  v=[x for x in records(marker)if x.get('stage','').startswith('GIShadeArm')]
  require(len(v)==10 and {q['stage']for q in v}=={f'GIShadeArm{i}{phase}'for i in range(5) for phase in ('Start','End')},'Exact actual light owner at every arm endpoint '+marker)
  values=[{k:x for k,x in q.items()if k not in ('stage','frame')}for q in v]
  light_stable=light_stable and all(x==values[0]for x in values)
  light_owners[marker]=v
 rows=[];previous_eye=previous_scene=previous_start=previous_epoch=0;dimensions=None;initial=None;policy=None
 for i,name in enumerate(NAMES):
  arm,epoch,start=map(int,arms[i][:3])
  require(arm==i and epoch>previous_epoch and start>previous_start and arms[i][3]=='baseline' and arms[i][4]=='0','Actual auto full flags epoch')
  require(tuple(map(int,caps[i][:2]))==(i,epoch) and caps[i][2]==name and caps[i][3]=='31' and caps[i][6]=='0','Exact capture/flags')
  values=[];elapsed=[];wind=[]
  for seq,(sample,proof,tm) in enumerate(zip(samples[i*120:(i+1)*120],g[i*120:(i+1)*120],times[i*120:(i+1)*120])):
   a,b,c,eye,scene,mask,fixed=map(int,sample[:7]);v=dict(zip(FIELDS,map(float,sample[7:])))
   require((a,b,c,mask,fixed)==(i,epoch,seq,31,0) and eye>previous_eye and scene>previous_scene and eye>=scene>=start and eye-scene<=10,'Actual increasing same-epoch scene and eye')
   require(tuple(map(int,proof[:5]))==(a,b,c,eye,scene),'Renderer per-view proof must match sample')
   require((int(tm['arm']),int(tm['seq']),int(tm['scene_frame']))==(a,c,scene),'Actual timing belongs to exact renderer sample')
   time=float(tm['elapsed']);w=tuple(map(float,tm['wind_mps'].split(',')))
   require(math.isfinite(time) and 12<=time<90 and len(w)==2 and all(map(math.isfinite,w)) and scene>=start+719,'Actual minimum frame/wall settle, 90s maximum, real wind')
   if elapsed:require(time-elapsed[-1]>=.204999 and scene-previous_scene>=12,'Fixed minimum real sample interval')
   elapsed.append(time);wind.append(w)
   gather,reflection,glob,show,hw,vsm,mode,rt,ism,method=map(int,proof[5:15]);lens=tuple(map(float,proof[15:]))
   if initial is None:initial=gather;policy=(reflection,method,lens)
   require(gather==(initial if i in (0,4) else int(i!=2)) and (glob,show,hw,vsm,mode,rt,ism)==(1,1,1,1,0,1,1),'Final-gather screen gate/actual hardware policy')
   require((reflection,method,lens)==policy and all(map(math.isfinite,lens)),'Unchanged reflection/lens configuration')
   require(all(map(math.isfinite,v.values())) and min(v['scene_pre'],v['eye_pre'],v['previous_exposure'])>0 and 0<=v['p10']<=v['p50']<=v['p90'],'Actual finite pre-exposure corrected scene sample')
   previous_eye=eye;previous_scene=scene;values.append(v)
  require(elapsed[-1]-elapsed[0]>=24.,'Actual minimum full sample span')
  require(tuple(map(int,caps[i][4:6]))==(previous_eye,previous_scene),'Capture exact final sample')
  m={k:med([v[k]for v in values])for k in FIELDS}
  require(all(close(m[k],float(caps[i][j]))for k,j in (('previous_exposure',8),('scene_pre',9),('p50',10))),'Exact capture median')
  file=f'StudioGIScreen{i:02}_{name}.png';require(caps[i][11]==file,'Exact capture name')
  matches=list((profile/'Saved/Screenshots').rglob(file));require(len(matches)==1,'Actual capture missing/duplicate')
  path=matches[0].resolve();require(path.is_relative_to(profile),'Private capture escaped');stats=image_stats(path)
  if dimensions is None:dimensions=stats['dimensions']
  require(dimensions==stats['dimensions'],'Actual output dimensions')
  bs=[{k:med([v[k]for v in values[j*30:(j+1)*30]])for k in ('p10','p50','p90','ground75','centre75')}for j in range(4)]
  block_ratios=[{k:val/m[k] if m[k]>0 else None for k,val in block.items()}for block in bs]
  block_stable=all(q is not None and .85<=q<=1.15 for block in block_ratios for q in block.values())
  rows.append(dict(arm=i,name=name,gather=(initial if i in (0,4) else int(i!=2)),scene_medians=m,block_medians=bs,block_ratios=block_ratios,block_stable=block_stable,actual_span_seconds=elapsed[-1]-elapsed[0],actual_first_elapsed=elapsed[0],actual_last_elapsed=elapsed[-1],median_wind_mps=[med([v[k]for v in wind])for k in range(2)],screenshot=dict(path=str(path),sha256=digest(path),**stats)))
  previous_start=start;previous_epoch=epoch
 def ratio(a,b):
  return {k:rows[a]['scene_medians'][k]/rows[b]['scene_medians'][k] if rows[b]['scene_medians'][k]>0 else None for k in ('p10','p50','p90','ground75','centre75')}
 restore=ratio(4,0);repeat=ratio(3,1);stable=all(v is not None and .85<=v<=1.15 for v in list(restore.values())+list(repeat.values()))
 wind0=rows[0]['median_wind_mps'];wind_stable=all(math.dist(wind0,r['median_wind_mps'])<=.5 for r in rows)
 stable=stable and all(r['block_stable']for r in rows) and light_stable and wind_stable
 return dict(status='MEASURED_FINAL_GATHER_SCREEN_GATE_DIAGNOSTIC_ONLY' if stable else 'HOLD_RESTORATION_OR_REPEAT_UNSETTLED',source=commit,attempt=attempt,log_sha256=digest(log),initial_gather=initial,policy=policy,actual_shaded_admission=chosen,physical_shade=shade_physical[0],baseline_dark_readback=shade_baseline[0],light_owners=light_owners,light_endpoint_stable=light_stable,wind_median_stable=wind_stable,arms=rows,restore_ratio=restore,repeat_on_ratio=repeat,off_vs_on_ratio=ratio(2,1),publication_authority=False,release_eligible=False,limitations='Actual final renderer per-view gate, not independent GPU pass dispatch; auto exposure was unchanged in configuration but may naturally respond; scene-linear samples already pre-exposure corrected. Screen tracing cannot by itself prove a missing asset, Surface Cache validity or GI fix.')
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--log',type=Path,required=True);p.add_argument('--profile',type=Path,required=True);p.add_argument('--commit',required=True);p.add_argument('--attempt',required=True);p.add_argument('--exit-code',type=int,required=True);x=p.parse_args();print(json.dumps(inspect(x.log,x.profile,x.commit,x.attempt,x.exit_code),indent=2))
