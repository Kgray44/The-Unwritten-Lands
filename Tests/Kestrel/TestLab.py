"""Run with the actual compiled FlightLab executable as argv[1]."""
import importlib.util
import pathlib
import sys

root=pathlib.Path(__file__).resolve().parents[2]
spec=importlib.util.spec_from_file_location("flightlab",root/"Tools/Kestrel/serve.py")
lab=importlib.util.module_from_spec(spec)
spec.loader.exec_module(lab)
exe=pathlib.Path(sys.argv[1]).resolve(strict=True)
a=lab.simulate(exe,{"rig":["1"],"height":["80"],"mass":["105"],"liftScale":["0.9"]},"abcdef1")
setup=lab.setup_record(a)
assert setup["schema"]=="kestrel-flight-setup/v7" and setup["solverRevision"]=="abcdef1"
assert setup["inputs"]["height"]==80 and setup["inputs"]["liftScale"]==0.9
params=lab.setup_query(setup)
b=lab.simulate(exe,params,"abcdef1")
assert a==b and setup["timeCapSeconds"]==600 and setup["substepHz"]==120
try:
    lab.setup_query({"schema":"kestrel-flight-setup/v1","inputs":{"rig":"bad"}})
    raise AssertionError("invalid setup accepted")
except ValueError:
    pass
legacy={"schema":"kestrel-flight-setup/v1","inputs":{k: a["inputs"][k] for k in lab.LEGACY_FIELDS}}
assert lab.simulate(exe,lab.setup_query(legacy),"abcdef1")==a
v2={"schema":"kestrel-flight-setup/v2","inputs":{k:a["inputs"][k] for k in lab.V2_FIELDS}}
assert lab.simulate(exe,lab.setup_query(v2),"abcdef1")==a
v3={"schema":"kestrel-flight-setup/v3","inputs":{k:a["inputs"][k] for k in lab.V3_FIELDS}}
assert lab.simulate(exe,lab.setup_query(v3),"abcdef1")==a
v4={"schema":"kestrel-flight-setup/v4","inputs":{k:a["inputs"][k] for k in lab.V4_FIELDS}}
assert lab.simulate(exe,lab.setup_query(v4),"abcdef1")==a
v5={"schema":"kestrel-flight-setup/v5","inputs":{k:a["inputs"][k] for k in lab.V5_FIELDS}}
assert lab.simulate(exe,lab.setup_query(v5),"abcdef1")==a
legacy_shade={"schema":"kestrel-flight-setup/v5","inputs":{**v5["inputs"],"canopyShade":.8}}
assert float(lab.setup_query(legacy_shade)["sourceShade"][0])==.8 and float(lab.setup_query(legacy_shade)["sourceAspect"][0])==0
thermal={"thermal":["4"],"thermalX":["55"],"thermalRadius":["46"],"thermalHeight":["70"],"thermalAge":["100"],"thermalLife":["210"],"height":["35"],"speed":["12"],"vertical":["-1.7"],"opening":[".45"]}
clear=lab.simulate(exe,{**thermal,"sourceRain":["0"],"sourceShade":["0"]})
rain=lab.simulate(exe,{**thermal,"sourceRain":["1"],"sourceShade":["0"]})
assert any(p[5]>.2 for p in clear["airTrace"]) and all(p[5]==0 for p in rain["airTrace"])
field=lab.simulate(exe,{"atmosphereMode":["1"],"windy":["6"],"ridgeY":[".55"],"canopyShade":[".5"],"gust":[".6"],"heating":["0"]})
assert len(field["airTrace"])==len(field["trace"]) and all(len(p)==10 for p in field["airTrace"])
assert any(p[3]>0 for p in field["airTrace"]) and all(p[5]==0 for p in field["airTrace"])
assert field==lab.simulate(exe,lab.setup_query(lab.setup_record(field)))
reverse=lab.simulate(exe,{"atmosphereMode":["1"],"windy":["-6"],"ridgeY":[".55"],"heating":["0"]})
assert any(p[4]<0 for p in reverse["airTrace"])
worn=lab.simulate(exe,{"leftCondition":["0.1"]})
normal=lab.simulate(exe,{})
assert worn["inspection"]["comparable"] and worn["inspection"]["parts"][0][2]<normal["inspection"]["parts"][0][2]
assert worn["inspection"]["parts"][1]==normal["inspection"]["parts"][1]
assert worn["trace"]==normal["trace"] # condition is diagnostic, not an invented failure simulation
altered=lab.simulate(exe,{"area":["10"]})
assert not altered["inspection"]["comparable"]
thin=lab.simulate(exe,{"density":[".8"]})
dense=lab.simulate(exe,{})
assert thin["stallSpeed"]>dense["stallSpeed"] and thin["trace"]!=dense["trace"]
ridge=lab.simulate(exe,{"windx":["4"],"ridgeX":[".5"]})
no_ridge=lab.simulate(exe,{"windx":["4"]})
assert ridge["trace"]!=no_ridge["trace"]
maneuver=lab.simulate(exe,{"height":["150"],"maneuverStart":["12"],"maneuverDuration":["4"],"maneuverPitch":["1"],"recoveryDuration":["4"],"recoveryPitch":["-.5"],"flareHeight":["3"]},"abcdef1")
straight=lab.simulate(exe,{"height":["150"]},"abcdef1")
assert maneuver["trace"]!=straight["trace"] and maneuver["landed"]
assert maneuver["trace"][-1][3]==0 and abs(maneuver["trace"][-1][0]-maneuver["time"])<1e-6
assert maneuver["stallEvents"]>0 and maneuver["stallSeconds"]>0
assert all(len(p)==16 for p in maneuver["trace"])
assert maneuver==lab.simulate(exe,lab.setup_query(lab.setup_record(maneuver)),"abcdef1")
v6={"schema":"kestrel-flight-setup/v6","inputs":{k:a["inputs"][k] for k in lab.V6_FIELDS}}
assert lab.simulate(exe,lab.setup_query(v6),"abcdef1")==a
envelope=lab.simulate(exe,{"height":["150"],"maneuverStart":["12"],"maneuverDuration":["4"],"maneuverPitch":["1"],"practiceEnvelope":["1"],"holdAfterManeuver":["1"]},"abcdef1")
assert len(envelope["stallTrace"])==len(envelope["trace"]) and all(len(p)==4 for p in envelope["stallTrace"])
assert envelope==lab.simulate(exe,lab.setup_query(lab.setup_record(envelope)),"abcdef1")
print("PASS reproducible versioned exact-input Flight Lab setup, stall margin and trace")
