"""Prepare a separate D-only Forest04 native author project from verified source.

Not an active build action: run only under the root's explicit private native
slot, never during a game or canonical package worker. No original writes.
"""
from pathlib import Path
import argparse,hashlib,json,shutil,os

def hashfile(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()

def main():
    p=argparse.ArgumentParser();p.add_argument("--stage",type=Path,required=True);p.add_argument("--source",type=Path,required=True)
    p.add_argument("--destination",type=Path,required=True);p.add_argument("--receipt",required=True);p.add_argument("--read-only-intake",action="store_true");a=p.parse_args()
    stage,source,dest=(x.resolve() for x in (a.stage,a.source,a.destination))
    assert stage==Path(r"D:\UnwrittenLands\Wildwood-Lantern-Hollow") and dest==Path(r"D:\UnwrittenLands\Forest04PivotAuthor") and not dest.exists()
    assert source.name=="FoundryTrees" and source.drive.upper()=="C:"
    active=stage.parent/"active.json";installed=stage.parent/"lantern-private-installed.json"
    if active.exists() or installed.exists():
        # Explicit root-authorized read-only data intake is safe only against
        # the exact private stage already locked by the active canonical job.
        # No canonical files, stage files, native workers, or owner saves change.
        assert a.read_only_intake and active.exists()
        ticket=json.loads(active.read_text()).get("lantern_private",{})
        assert ticket.get("stage_relative")==stage.name and ticket.get("receipt_sha256")==a.receipt
    r=stage/"Saved/LanternPrivate/receipt.json";assert hashfile(r)==a.receipt
    receipt=json.loads(r.read_text());rows={x["package"]:x for x in receipt["files"]}
    assert len(rows)==len(receipt["files"]) and sum(x["bytes"] for x in rows.values())==receipt["bytes"]
    signed=json.loads(Path(__file__).with_name("Forest04Source.json").read_text())["source_files"]
    # Complete source hashes before copying, no opaque binary is made public.
    for row in signed:
        f=source/row["package"];assert f.resolve().is_relative_to(source/"Content/BlackAlder") and f.is_file() and not f.is_symlink()
        assert f.stat().st_size==row["source_bytes"] and hashfile(f)==row["source_sha256"],row["package"]
    for path,row in rows.items():
        f=stage/path;assert f.resolve().is_relative_to(stage/"Content") and f.is_file() and not f.is_symlink()
        assert f.stat().st_size==row["bytes"] and hashfile(f)==row["sha256"],path
    # Copy only known Forest04 art, shared source materials/texture sets,
    # and exact native Aspen group-reference dependency roots. No terrain,
    # Norway spruce, ground scans, other trees, or unrelated author maps.
    prefixes=("Content/MSPresets/","Content/Megaplant_Library/RuntimeMaterials/",
              "Content/Megaplant_Library/Tree_European_Aspen/","Content/BlackAlder/Materials/SimpleWind/",
              "Content/BlackAlder/Textures/Decoration/","Content/BlackAlder/Textures/Tileable/",
              "Content/BlackAlder/Textures/Trunk/","Content/BlackAlder/Textures/TwoSided/",
              "Content/BlackAlder/Textures/Impostor/Forest/Forest_04/")
    exact={"Content/BlackAlder/Materials/Impostor/MI_Impostor_Forest_04.uasset",
           "Content/BlackAlder/Geometry/SimpleWind/SM_BlackAlder_Forest_04.uasset"}
    selected={k:v for k,v in rows.items() if k in exact or k.startswith(prefixes)}
    assert exact<=selected.keys()
    total=sum(x["bytes"] for x in selected.values())+sum(x["source_bytes"] for x in signed if x["package"] not in selected)
    assert shutil.disk_usage(dest.parent).free>=30*1024**3+total*2
    dest.mkdir()
    def copy(src,dst,digest):
        assert dst.resolve().is_relative_to(dest) and not dst.exists()
        dst.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(src,dst);assert hashfile(dst)==digest
    # The exact existing runtime package, including approved material
    # usage derivatives, is retained as source geometry reference.
    for path,row in selected.items():copy(stage/path,dest/path,row["sha256"])
    for row in signed:
        path=row["package"]
        if path in selected:
            assert path.endswith("SM_BlackAlder_Forest_04.uasset") and selected[path].get("source_sha256",selected[path]["sha256"])==row["source_sha256"]
        else:copy(source/path,dest/path,row["source_sha256"])
    # C++ plugin source deliberately lives only under Tools in the public repo.
    plugin=Path(__file__).parent/"Plugins/LanternPivotAudit"
    shutil.copytree(plugin,dest/"Plugins/LanternPivotAudit")
    (dest/"Forest04PivotAuthor.uproject").write_text(json.dumps({"FileVersion":3,"EngineAssociation":"5.9","Category":"ArtAuthoring","Plugins":[
      {"Name":"DynamicWind","Enabled":True},{"Name":"LanternPivotAudit","Enabled":True},{"Name":"PythonScriptPlugin","Enabled":True,"TargetAllowList":["Editor"]}]},indent=2),encoding="utf8")
    cfg=dest/"Config/DefaultEngine.ini";cfg.parent.mkdir()
    cfg.write_text("[/Script/Engine.RendererSettings]\nr.Nanite.AllowVoxels=1\nr.Nanite.AllowAssemblies=1\n",encoding="utf8")
    assert hashfile(r)==a.receipt,"Source private receipt changed during read-only intake"
    proof=dest/"Saved/Forest04Input.json";proof.parent.mkdir(exist_ok=True)
    proof.write_text(json.dumps({"prior_private_receipt_sha256":a.receipt,"source_files":signed,"runtime_rows":list(selected.values()),"runtime_bytes":sum(x["bytes"] for x in selected.values()),"original_stage_files":len(rows),"source_only":True,"native_conversion_authorized":False},indent=2),encoding="utf8")
    print(f"Prepared distinct private source author project {len(selected)} selected existing runtime packages + {sum(x['package'] not in selected for x in signed)} signed source files; no native work run")
if __name__=="__main__":main()
