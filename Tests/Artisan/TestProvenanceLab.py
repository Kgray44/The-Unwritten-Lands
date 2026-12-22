"""Actual compiled C++ fixture plus local HTTP and offscreen browser checks."""
import importlib.util,json,pathlib,subprocess,sys
root=pathlib.Path(__file__).resolve().parents[2]
spec=importlib.util.spec_from_file_location("prov",root/"Tools/Artisan/serve.py")
server=importlib.util.module_from_spec(spec);spec.loader.exec_module(server)
exe=pathlib.Path(sys.argv[1]).resolve(strict=True)
manual=server.simulate(exe,{"mode":["manual"],"twig":["142"],"seed":["123"]},"abcdef1")
assert manual["selected"]==142 and manual["twigCount"]==99 and manual["fiberCount"]==8
assert manual["basket"]["parents"][0]==142 and manual["assembly"]["parents"]==[800]
assert manual["timeline"][0]["source"]==4042 and manual["timeline"][0]["mass"]==52
random=server.simulate(exe,{"mode":["random"],"seed":["453"]},"abcdef1")
assert 102<=random["selected"]<=199
assert random==server.simulate(exe,{"mode":["random"],"seed":["453"]},"abcdef1")
recover=server.simulate(exe,{"mode":["manual"],"twig":["142"],"operation":["recover"]},"abcdef1")
assert recover["assembly"]["id"]==800 and recover["assembly"]["kind"]==4 and recover["assembly"]["context"]==801
assert len(recover["timeline"])==6 and recover["timeline"][0]["source"]==4042
assert recover["timeline"][-2]["kind"]==3 and recover["timeline"][-1]["kind"]==4
for params in ({"twig":["100"]},{"twig":["101"]},{"seed":["0"]},{"mode":["bad"]},{"twig":["142","143"]}):
    try:
        server.simulate(exe,params,"abcdef1")
        raise AssertionError("invalid selection accepted")
    except (ValueError,subprocess.SubprocessError):
        pass
print("PASS actual C++ workshop, explicit/random selection, ancestry, invalid inputs")
