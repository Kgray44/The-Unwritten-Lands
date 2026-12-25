"""Private native-run admission/measurement seam. Never launches a process.
Actual ground-art graphic, motion and foot contact qualification remains separate.
"""
import hashlib,json,re,os
from pathlib import Path
from GroundArtSource import MANIFEST,MPC_SHA,sha,load
from GroundArtTrialTransfer import local_package,exact_hash,expect
ROOT=Path(r"D:\UnwrittenLands")
def trial_inputs(work,attempt,transfer_path,transfer_sha,receipt_path,receipt_sha):
    expect(work.resolve()==work and work.parent.parent==ROOT/"WildwoodStudioRuntime" and work.name=="Project","Wrong private runtime")
    expect(re.fullmatch(r"[a-z0-9-]{1,24}",attempt) is not None,"Invalid attempt")
    expect(transfer_path.parent==work.parent and receipt_path.parent==ROOT/"Evidence","Wrong trial input location")
    exact_hash(transfer_path,transfer_sha);exact_hash(receipt_path,receipt_sha)
    t=load(transfer_path);r=load(receipt_path)
    expect(t["status"]=="ADDITIVE_GROUND_ART_TRANSFER_VERIFIED_PENDING_RENDER" and t["publication_authority"] is False and t["release_eligible"] is False and t["runtime_registration"] is False,"Native package transfer is not private/verified")
    expect(r["status"]=="APPROVED_PRIVATE_GROUND_ART_NATIVE_TRIAL_PENDING_RENDER" and r["runtime_release_authority"] is False and r["attempt"]==attempt and Path(r["stage"])==work and Path(t["target"])==work,"Wrong exact private route")
    expect(t["manifest_sha256"]==r["manifest_sha256"]==MANIFEST and t["author_receipt_sha256"]==r["author_sha256"] and t["fresh_receipt_sha256"]==r["fresh_sha256"] and t["review_sha256"]==r["approval_sha256"],"Exact fresh receipt chain mismatch")
    expect(len(r["records"])==13,"Exact source palette missing")
    seals={name:(h1,h2) for name,h1,h2 in r["sealed_files"]}
    expect(len(seals)==len(r["sealed_files"]) and set(seals)=={row["package"] for row in t["files"]}|{"Content/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.uasset"},"Exact native sealed closure mismatch")
    for row in t["files"]:
        name=local_package(row["package"]).as_posix()
        p=work/name;exact_hash(p,row["sha256"])
        expect(p.stat().st_size==row["bytes"] and seals[name][1]==row["sha256"],"Native package differs")
    mpc="Content/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.uasset"
    exact_hash(work/mpc,MPC_SHA);expect(seals[mpc][1]==MPC_SHA,"Shared actual wind source differs")
    for name,(h1,_) in seals.items():
        with (work/name).open("rb") as q:expect(hashlib.file_digest(q,"sha1").hexdigest()==h1,"Native package SHA1 differs")
    return {"transfer_sha256":transfer_sha,"trial_receipt_sha256":receipt_sha,"native_fresh_receipt_sha256":r["fresh_sha256"],"runtime_render_motion_contact":"NOT_RUN","release_eligible":False}
def install_private_receipt(profile,receipt_path,receipt_sha):
    # Caller creates genuinely fresh profile under its already-held native
    # worker lease. This is its only additional file, never an old save.
    expect(profile.parent==ROOT/"Tests" and profile.name.startswith("WayfinderTest-Studio-") and profile.is_dir() and not any(profile.iterdir()),"Fresh empty private profile required")
    exact_hash(receipt_path,receipt_sha)
    out=profile/"StudioGroundArtTrialReceipt.json"
    with out.open("xb") as stream:stream.write(receipt_path.read_bytes());stream.flush();os.fsync(stream.fileno())
    exact_hash(out,receipt_sha)
def observe(raw,receipt_sha,receipt_path):
    # Count real source admission, not fabricated rendered motion. Generic
    # CC0 witness stays independent; these are exact real near owner events.
    expect(f"STUDIO_GROUND_ART_TRIAL admitted=13 fresh_receipt_sha256={receipt_sha}" in raw,"Missing actual ground-art private admission")
    source=re.findall(r"STUDIO_GROUND_ACCENT_SOURCE role=(\d+) variant=(\d+) mesh=(\S+) material=(\S+) triangles=(\d+) opaque=1 rooted=(\d+)",raw)
    exact_hash(receipt_path,receipt_sha)
    approved=load(receipt_path)
    expected={row[0]:(row[1],int(row[6]),int(i>=3)) for i,row in enumerate(approved["records"])}
    sources={}
    for r,v,path,material,tris,rooted in source:
        item=(path,material,int(tris),int(rooted))
        expect(path in expected and expected[path]==item[1:],"Actual source path/triangle/root identity differs")
        expect((r,v) not in sources or sources[(r,v)]==item,"Actual source changed between visits")
        sources[(r,v)]=item
    expect(len(sources)==13 and {x[0] for x in sources.values()}==set(expected),"Incomplete actual native source readback")
    tile=re.findall(r"STUDIO_GROUND_ACCENT_TILE tile=(-?\d+),(-?\d+) branch=(\d+) tuft=(\d+) broadleaf=(\d+) admitted=(\d+) rejected=(\d+) pending_visual=1(?: added=(\d+) replacements=(\d+))?",raw)
    expect(tile and all(int(b)+int(g)+int(c)==int(n) and int(n)==(int(a)+int(v) if a else int(n)) and int(a or n)<=12 and int(v or 0)<=24 for _,_,b,g,c,n,_,a,v in tile),"Invalid actual bounded native placement counts")
    rooted=re.findall(r"STUDIO_GROUND_ACCENT_ROOTED_BATCH role=(\d+) variant=(\d+) count=(\d+) heel_z=\S+ height=\S+ heel_x=\S+ heel_y=\S+ wpo=1",raw)
    expect(rooted and all((r,v) in sources and sources[(r,v)][3]==1 and int(n)>0 for r,v,n in rooted),"No actual native rooted custom-primitive data readback")
    totals=[sum(int(t[i]) for t in tile) for i in (2,3,4)]
    expect(totals[1]>0 and totals[2]>0,"Both genuine living roles not observed in actual streamed route")
    return {"status":"ACTUAL_NATIVE_GROUND_ART_GEOMETRY_PENDING_VISUAL_MOTION_CONTACT","native_sources":len(sources),"actual_tile_events":len(tile),"actual_draw_event_sums":dict(zip(("branch","tuft","broadleaf"),totals)),"rooted_batch_events":len(rooted),"branch_visibility_observed":totals[0]>0,"actual_motion_contact":"NOT_RUN","release_eligible":False}
