"""Independent dimensional short-wave calibration evaluator; never native admission.
Only physically measured slope variance and stress can support observational review.
Synthetic examples validate math, not an inland calibration.
"""
import argparse,hashlib,json,math
from pathlib import Path
G=9.80665;RHOW=998.;RHOA=1.2;SIGMA=.072;NUW=1.04e-6
WAVELENGTH=(.078,.155,.29,.46,.68);DIRECTIONS=8;BINS=40
def finite(x):return isinstance(x,(int,float)) and math.isfinite(x)
def require(x,why):
 if not x:raise ValueError(why)
def sha(p):
 with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def k(index):return 2*math.pi/WAVELENGTH[index//DIRECTIONS]
def omega(index):
 q=k(index);return math.sqrt(G*q+SIGMA/RHOW*q**3)
def angle(index):return 2*math.pi*((index%DIRECTIONS)+.5)/DIRECTIONS
def scale(index):
 q=k(index);return (RHOW*G+SIGMA*q*q)/(q*q)
def growth(index,u,wx,wy):
 speed=math.hypot(wx,wy)
 if speed<.01:return 0.
 along=(wx*math.cos(angle(index))+wy*math.sin(angle(index)))/speed
 return .25*RHOA/RHOW*max(0.,28*u*along/(omega(index)/k(index))-1)*omega(index)
def friction_prior(speed):
 if speed<.01:return 0.
 lo,hi=1e-5,1.
 for _ in range(60):
  u=(lo+hi)/2;z=.0185*u*u/G+.11*1.5e-5/u
  if u/.4*math.log(.5/z)<speed:lo=u
  else:hi=u
 return (lo+hi)/2
def width(b):
 l=[math.log(2*math.pi/v) for v in WAVELENGTH]
 hi=l[0]+.5*(l[0]-l[1]) if b==0 else .5*(l[b-1]+l[b])
 lo=l[-1]-.5*(l[-2]-l[-1]) if b==4 else .5*(l[b]+l[b+1])
 return hi-lo
def evaluate(data,allow_synthetic=False):
 require(data['kind'] in ('physical_observation','synthetic_math_fixture'),'Explicit measurement type')
 require(data['kind']!='synthetic_math_fixture' or allow_synthetic,'Synthetic fixture cannot act as observation')
 require(data['measurement_quantity']=='directional_surface_slope_variance_SI' and data['friction_quantity']=='measured_friction_velocity_ms','Physical slope variance/stress, never encoded image')
 ss=data['source_records'];require(isinstance(ss,list) and len(ss)>=2,'Independent source records required')
 require(all(isinstance(x.get('id'),str) and x['id'] and isinstance(x.get('sha256'),str) and len(x['sha256'])==64 and all(c in '0123456789abcdef' for c in x['sha256']) for x in ss),'Exact external provenance required')
 source_ids={x['id'] for x in ss};require(len(source_ids)==len(ss),'Distinct provenance records')
 require(len({x['sha256'] for x in ss})==len(ss),'Holdout cannot duplicate raw source')
 if data['kind']=='physical_observation':
  for rec in ss:
   p=Path(rec['local_raw_file']);require(p.is_file() and p.resolve()==p and sha(p)==rec['sha256'],'Unverified physical raw source')
   require(rec.get('reference','').startswith('https://') and rec.get('instrument_method') in ('laser_surface_profiling','stereo_surface_elevation','wave_slope_sensor'),'Traceable physical instrument method and publication/experiment reference')
 cap=data['research_B'];require(finite(cap) and .006<=cap<=.010,'Explicit literature prior, not arbitrary adjusted cap')
 groups={};samples=[]
 for row in data['intervals']:
  require(row['source_id'] in source_ids and row['split'] in ('train','holdout'),'Source/split identity')
  key=(row['source_id'],row['interval_id'])
  identity=(row['split'],row['duration_s'],row['wind_x_ms'],row['wind_y_ms'],row['measured_ustar_ms'],row['height_m'],row['depth_m'],row['fetch_m'])
  require(all(finite(v) for v in identity[1:]),'Physical scalar input')
  split,dt,wx,wy,u,z,depth,fetch=identity;speed=math.hypot(wx,wy)
  require(.05<=dt<=.25 and 0.<=speed<=10. and 0.<=u<=1. and abs(z-.5)<1.e-6 and .5<=fetch<=24. and depth>0.,'Same physical model regime')
  idx=row['bin'];require(isinstance(idx,int) and 0<=idx<BINS and k(idx)*depth>=3.,'Deep support in represented bin')
  q0,q1,div,unc=(row[k0] for k0 in ('slope_variance_start','slope_variance_end','measured_energy_flux_divergence_Wm2','rate_uncertainty_Wm2'))
  require(all(finite(v) for v in (q0,q1,div,unc)) and q0>=0 and q1>=0 and unc>0,'Measured directional variance and uncertainty')
  group=groups.setdefault(key,{'identity':identity,'rows':{}});require(group['identity']==identity and idx not in group['rows'],'One immutable synchronized interval')
  group['rows'][idx]=(q0,q1)
  beta=growth(idx,u,wx,wy);loss=4*NUW*k(idx)**2;E0=scale(idx)*q0;E1=scale(idx)*q1
  # For measured unsaturated, constant forcing intervals: independently
  # measured transport divergence removes (positive) outgoing energy.
  observed=(E1-E0)/dt+div
  model=(beta-loss)*.5*(E0+E1)
  basis=RHOA*u*u*speed if beta>0. and fetch>=.5 else 0.
  samples.append({'source':row['source_id'],'split':split,'bin':idx,'observed':observed,'growth_loss':model,'basis':basis,'uncertainty':unc,'friction_prior_error':friction_prior(speed)-u})
 require(groups,'No observation intervals')
 for key,g in groups.items():
  require(set(g['rows'])==set(range(BINS)),'All directional bins, no favorable-only omission')
  for band in range(5):
   for j in (0,1):
    variance=sum(g['rows'][i][j] for i in range(band*8,(band+1)*8))
    require(variance<=.5*cap*width(band),'Stay below half the research spectral cap for linear calibration')
 train={x['source'] for x in samples if x['split']=='train'};hold={x['source'] for x in samples if x['split']=='holdout'}
 require(train and hold and not train&hold,'Independent raw train and holdout campaigns')
 train_conditions={g['identity'][2:] for g in groups.values() if g['identity'][0]=='train'}
 hold_conditions={g['identity'][2:] for g in groups.values() if g['identity'][0]=='holdout'}
 require(hold_conditions-train_conditions,'Holdout must include new physical condition')
 fits=[];all_good=True
 for i in range(BINS):
  tr=[x for x in samples if x['bin']==i and x['split']=='train'];te=[x for x in samples if x['bin']==i and x['split']=='holdout']
  require(tr and te,'Complete training/holdout bands')
  # A nonnegative seed-work fraction, learned only from observed source
  # residual after measured transport and source/sink physics.
  num=sum(x['basis']*(x['observed']-x['growth_loss'])/x['uncertainty']**2 for x in tr)
  den=sum(x['basis']**2/x['uncertainty']**2 for x in tr)
  frac=max(0.,num/den) if den>0. else 0.
  def error(x):return (x['observed']-x['growth_loss']-frac*x['basis'])/x['uncertainty']
  train_z=math.sqrt(sum(error(x)**2 for x in tr)/len(tr));hold_z=math.sqrt(sum(error(x)**2 for x in te)/len(te))
  # Non-identifiable opposing-wave seed fraction stays zero and is reported.
  # No clipping data or selecting favorable samples to manufacture acceptance.
  good=frac<=1. and train_z<=2. and hold_z<=2.
  all_good &= good
  fits.append({'bin':i,'seed_work_fraction':frac,'seed_identified':den>0.,'train_normalized_rmse':train_z,'holdout_normalized_rmse':hold_z,'train_n':len(tr),'holdout_n':len(te),'within_research_review':good})
 budget=sum(x['seed_work_fraction'] for x in fits)
 # This conservative sum bounds all simultaneously favorable directional bins,
 # rather than each claiming the entire surface stress power independently.
 all_good &= budget<=1.
 uerr=[x['friction_prior_error'] for x in samples]
 return {'status':'SYNTHETIC_MATH_ONLY' if data['kind']=='synthetic_math_fixture' else 'PHYSICAL_OBSERVATION_REVIEW_PENDING','all_rate_checks_within_supplied_uncertainty':bool(all_good),'sum_seed_work_fraction':budget,'friction_prior_bias_ms':sum(uerr)/len(uerr),'friction_prior_rmse_ms':math.sqrt(sum(x*x for x in uerr)/len(uerr)),'fits':fits,'source_records':ss,'seed_source_ready_for_runtime':False,'inland_calibrated':False,'visual_advance_cue_qualified':False,'sail_load_qualified':False,'release_eligible':False}
def main():
 p=argparse.ArgumentParser();p.add_argument('--input',type=Path,required=True);p.add_argument('--input-sha',required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--allow-synthetic',action='store_true');a=p.parse_args()
 require(a.input.resolve()==a.input and sha(a.input)==a.input_sha and a.output.resolve()==a.output and not a.output.exists(),'Immutable input, fresh research result only')
 data=json.loads(a.input.read_bytes());out=evaluate(data,a.allow_synthetic);out['input_sha256']=a.input_sha
 with a.output.open('x',encoding='utf8') as f:json.dump(out,f,indent=2)
if __name__=='__main__':main()
