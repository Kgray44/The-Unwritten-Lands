"""Read actual detail MID/clock and 81-node budget, not rendered pixels."""
import re,math,statistics
def verify(log,proof):
    assert proof["corridor"]["index"]==1 and proof["corridor"]["probes"]==1352
    assert proof["fallback_samples"]==0
    rows=re.findall(r"STUDIO_GUST_DETAIL_SAMPLE clock=([0-9.]+) before_t=([0-9.]+) after_t=([0-9.]+) blend=([0-9.]+) origin_m=4.000,-8.000 spacing_m=4.000 delay_s=0.250 side=9 actual_mid_readback=1 prediction=0 gpu_pixels_verified=0",log)
    assert len(rows)==len(proof["times_s"])>=100
    ages=[];periods=[]
    for t,row in zip(proof["times_s"],rows):
        clock,a,b,blend=map(float,row)
        assert abs(clock-t)<.00001 and a<b<=clock+1e-6 and 0<=blend<=1
        expect=max(0.,min(1.,(clock-.25-a)/(b-a)))
        assert abs(expect-blend)<.0001
        display=a+(b-a)*blend
        assert display<=clock+1e-6
        ages.append(clock-display);periods.append(b-a)
    uploads=re.findall(r"STUDIO_WATER_LOCAL_AIR_UPLOAD serial=\d+ seconds=([0-9.]+) grid_origin=4.000,-8.000 valid_nodes=(\d+) wet_nodes=(\d+) cpu_crc=[0-9a-fA-F]+ sample_ms=([0-9.]+)",log)
    assert uploads and all(0<int(v)<=81 and 0<int(w)<=int(v) for _,v,w,_ in uploads)
    cost=[float(ms) for _,_,_,ms in uploads]
    return {"detail_actual_mid_readback":True,"samples":len(rows),"max_nodes":max(int(v) for _,v,_,_ in uploads),"median_display_age_s":statistics.median(ages),"max_display_age_s":max(ages),"median_pair_step_s":statistics.median(periods),"median_upload_ms":statistics.median(cost),"p95_upload_ms":statistics.quantiles(cost,n=20)[18] if len(cost)>=20 else max(cost),"max_upload_ms":max(cost),"gpu_pixels_verified":False,"physical_wave_solved":False,"release_eligible":False}
