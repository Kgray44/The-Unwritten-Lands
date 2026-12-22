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
assert setup["schema"]=="kestrel-flight-setup/v1" and setup["solverRevision"]=="abcdef1"
assert setup["inputs"]["height"]==80 and setup["inputs"]["liftScale"]==0.9
params=lab.setup_query(setup)
b=lab.simulate(exe,params,"abcdef1")
assert a==b and setup["timeCapSeconds"]==600 and setup["substepHz"]==120
try:
    lab.setup_query({"schema":"kestrel-flight-setup/v1","inputs":{"rig":"bad"}})
    raise AssertionError("invalid setup accepted")
except ValueError:
    pass
print("PASS reproducible versioned exact-input Flight Lab setup and trace")
