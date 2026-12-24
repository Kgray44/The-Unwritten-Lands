"""Run only under owner-coordinated editor commandlet with real rendering.
Never save, edit or publish any licensed asset or native mask samples.
"""
import hashlib,json
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.is_relative_to(Path(r"D:\UnwrittenLands").resolve())
source=root/"Content/Foundry/LanternRTProxy/SM_RT_SKM_Branch_Norway_Spruce_04.uasset"
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
assert sha(source)=="940ca75001a0d5ac97783656ba76d471551c5fff26a9cb223e40d693f28fcf57"
out=root/"Saved/LanternOpacityProof"
assert not out.exists()
out.mkdir()
mesh=u.load_asset("/Game/Foundry/LanternRTProxy/SM_RT_SKM_Branch_Norway_Spruce_04")
assert isinstance(mesh,u.StaticMesh)
for n in (512,1024):
    raw=u.LanternOpacityReadback.inspect_branch_mask(mesh,n)
    assert raw, "native opacity readback rejected unsupported graph, source geometry, or bake"
    row=json.loads(raw)
    assert row["resolution"]==n and row["foliage_triangles"]==113911 and row["exact_bark_triangles"]==130071
    p=out/f"private-mask-{n}.json";p.write_text(raw,encoding="utf8")
    u.log(f"LANTERN_OPACITY_BAKE n={n} sha={sha(p)} opaque={row['opaque_pixels']} source={sha(source)}")
assert sha(source)=="940ca75001a0d5ac97783656ba76d471551c5fff26a9cb223e40d693f28fcf57"
u.log("LANTERN_OPACITY_READONLY COMPLETE samples=2 no_asset_save=1")
