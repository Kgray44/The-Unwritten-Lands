"""CPU-only native wave-action evidence checker, exact tokens and explicit HOLD."""
import math,re
def rows(raw,kind):
    # The native owner prefix is PREVIEW for begin/sample/hold, but
    # the transport witness has independent ATLAS and STATION records.
    token={'BEGIN':'PREVIEW_BEGIN','SAMPLE':'PREVIEW_SAMPLE','HOLD':'PREVIEW_HOLD','ATLAS':'ATLAS','STATION':'STATION','STATIONS_BEGIN':'STATIONS_BEGIN'}[kind]
    result=[]
    for line in raw.splitlines():
        m=re.search(r'\bSTUDIO_WAVE_ACTION_'+token+r' (.+)$',line)
        if m:
            pairs=[x.split('=',1) for x in m.group(1).split()]
            if any(len(x)!=2 for x in pairs) or len(dict(pairs))!=len(pairs):raise ValueError('Malformed actual '+kind)
            result.append(dict(pairs))
    return result
def require(v,why):
    if not v:raise ValueError(why)
def inspect(raw,breeze):
    require(len(rows(raw,'BEGIN'))==1 and not rows(raw,'HOLD'),'Native actual domain/owner held')
    sample,atlas,stations=(rows(raw,k) for k in ('SAMPLE','ATLAS','STATION'))
    require(len(sample)==len(atlas)>=2,'Every accepted CPU sample has an atlas')
    begin=rows(raw,'BEGIN')[0]
    require(begin['seed_source']=='1' and begin['renderer_bound']=='0' and begin['initial_theoretical']=='1' and begin['measured_inland']=='0' and begin['current_solved']=='0' and begin['side']=='11' and begin['spacing_m']=='2' and begin['prior']=='phillips_hwang_equilibrium_fetch' and begin['seconds']==sample[0]['seconds'],'Native explicit theory scope and first owner time')
    seen={};previous=None
    for i,(s,a) in enumerate(zip(sample,atlas),1):
        require(int(s['serial'])==int(a['serial'])==i and s['seconds']==a['seconds'] and s['seed_source']=='1' and s['actual_owner']=='1' and s['initial_theoretical']=='1' and s['measured_inland']=='0' and s['renderer_bound']=='0' and a['render_bound']=='0','Native sample/atlas actual correspondence')
        ts=float(s['seconds']);force=float(s['held_forcing_seconds'])
        require(math.isfinite(ts) and math.isfinite(force) and (previous is None and ts==force or previous is not None and 0<ts-previous<=1.000001 and force==previous),'Causal accepted owner sample')
        previous=ts
        require((int(a['width']),int(a['height']))==(121,11) and (int(s['width']),int(s['height']),int(s['bins']))==(110,11,40) and 0<int(s['wet_cells'])==int(a['wet_cells'])<=121,'Fixed actual wet atlas')
        require(re.fullmatch('[0-9a-fA-F]{8}',a['atlas_cpu_crc']) is not None,'Actual CRC')
        keys=('world','terrain','geometry','origin_m','spacing_m','wet_cells')
        identity=tuple(a[k] for k in keys)
        require(not seen or next(iter(seen.values()))==identity,'Actual fixed hydraulic geometry identity')
        seen[i]=identity
        initial,current,wind,linear,exponential,*losses=(float(s[k]) for k in ('initial_j','current_j','wind_j','linear_seed_j','exponential_wind_j','viscous_j','saturation_j','shore_j','boundary_j'))
        require(all(math.isfinite(x) and x>=0 for x in (initial,current,wind,linear,exponential,*losses)) and abs(wind-linear-exponential)<=1e-7*max(1.,wind) and abs(current-initial-wind+sum(losses))<=1e-7*max(1.,initial+wind),'Actual physical ledgers reconcile')
        if not breeze:require(initial==current==wind==0.,'Actual calm no invented wave action')
    start=rows(raw,'STATIONS_BEGIN');require(len(start)==1 and start[0]['actual_corridor']=='1','Actual corridor station start')
    first=int(start[0]['serial']);require(2<=first<=len(sample)-2 and start[0]['seconds']==sample[first-1]['seconds'],'Actual corridor start aligned')
    require(len(stations)==3*(len(sample)-first+1),'Actual station observations complete after native corridor selection')
    per={j:[] for j in range(3)}
    for k,r in enumerate(stations):
        serial=k//3+first;station=k%3
        require(int(r['serial'])==serial and int(r['station'])==station and r['seconds']==sample[serial-1]['seconds'] and r['valid']=='1' and r['actual_gpu_pixels']=='0' and r['hypothetical_footprint_m']=='.02','Actual station wet connectivity')
        t,v,u=(float(r[x]) for x in ('slope_variance','resolved_variance','unresolved_variance'))
        require(all(math.isfinite(x) and x>=0 for x in (t,v,u)) and abs(t-v-u)<=1e-9*max(1.,t),'Actual CPU variance partition')
        per[station].append((r['xy_m'],float(r['seconds']),t,v,u))
    require(all(len({r[0] for r in a})==1 for a in per.values()),'Actual station fixed')
    if breeze:require(float(sample[-1]['linear_seed_j'])>0 and float(sample[-1]['current_j'])>0,'Actual breeze pressure input/state positive')
    return {'status':'MEASURED_ACTUAL_CPU_THEORETICAL_WAVE_ACTION','samples':len(sample),'fixed_identity':seen[1],'first':sample[0],'last':sample[-1],'stations':per,'measured_inland':False,'renderer_bound':False,'visual_cue_qualified':False}
