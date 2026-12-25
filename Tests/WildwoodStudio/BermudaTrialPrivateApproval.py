"""Generate private source approval from exact independently fresh root-wind material and CPU derivative.
Not a runtime launch, transfer, release approval or visual/motion qualification.
"""
import argparse,hashlib,json
from pathlib import Path
from BermudaNativeBottomFixture import exact
EXACT_WIND_WRAPPER="1b95d5d406d1daf54f8b33543578152600b4c28ccf0695d4c1ae4d14ce2779e7"
EXACT_WIND_FRESH="51bc2cf82d0c95d3b0e0a19725028d4ad1b3cd46931269ade47a6b97aa9b0b08"
EXACT_CPU_WRAPPER="cff4a3bc0de63c5558c14ce0c5b873acc34d367b89e9271a1e6b466056c08b45"
EXACT_CPU_FRESH="25f1147aed7881f1315a21ca83866a67fa2bd9b78737af83e8382e40fb72a5b9"
CPU_MESH="/Game/Foundry/StudioMeadowPrototype/BermudaPatch/SM_BermudaPatchRootUV_CPU.SM_BermudaPatchRootUV_CPU"
WIND_MAT="/Game/Foundry/StudioMeadowPrototype/grass_bermuda_01/Materials/M_grass_bermuda_01_RootWind.M_grass_bermuda_01_RootWind"
FILES=(
'Content/Foundry/StudioMeadowPrototype/BermudaPatch/SM_BermudaPatchRootUV_CPU.uasset',
'Content/Foundry/StudioMeadowPrototype/grass_bermuda_01/Materials/M_grass_bermuda_01_RootWind.uasset',
'Content/Foundry/StudioMeadowPrototype/grass_bermuda_01/Textures/T_ARM.uasset',
'Content/Foundry/StudioMeadowPrototype/grass_bermuda_01/Textures/T_Alpha.uasset',
'Content/Foundry/StudioMeadowPrototype/grass_bermuda_01/Textures/T_Diffuse.uasset',
'Content/Foundry/StudioMeadowPrototype/grass_bermuda_01/Textures/T_NormalDX.uasset',
'Content/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.uasset')
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
    a=argparse.ArgumentParser();a.add_argument('--raw',required=True,type=Path);a.add_argument('--root-wrapper',required=True,type=Path);a.add_argument('--root-fresh',required=True,type=Path);a.add_argument('--wind-wrapper',required=True,type=Path);a.add_argument('--wind-wrapper-sha',required=True);a.add_argument('--wind-fresh',required=True,type=Path);a.add_argument('--wind-fresh-sha',required=True);a.add_argument('--cpu-wrapper',required=True,type=Path);a.add_argument('--cpu-wrapper-sha',required=True);a.add_argument('--cpu-fresh',required=True,type=Path);a.add_argument('--cpu-fresh-sha',required=True);a.add_argument('--out',required=True,type=Path);a.add_argument('--owner-reviewed-private-trial',action='store_true');p=a.parse_args()
    if not __debug__:raise RuntimeError("Do not optimize away diagnostic approval guards")
    assert p.owner_reviewed_private_trial and not p.out.exists() and p.out.is_absolute() and p.out.drive.upper()=="D:"
    assert p.wind_wrapper_sha==EXACT_WIND_WRAPPER and p.wind_fresh_sha==EXACT_WIND_FRESH
    assert p.cpu_wrapper_sha==EXACT_CPU_WRAPPER and p.cpu_fresh_sha==EXACT_CPU_FRESH
    roots=exact(p.raw,p.root_wrapper,p.root_fresh);assert sha(p.wind_wrapper)==p.wind_wrapper_sha and sha(p.wind_fresh)==p.wind_fresh_sha
    w=json.loads(p.wind_wrapper.read_bytes());f=json.loads(p.wind_fresh.read_bytes());status='FRESH_NATIVE_ROOTWIND_GRAPH_VERIFIED_PENDING_OPTICAL_MOTION'
    assert w['status']==f['status']==status and w['fresh']['exit']==0 and w['fresh_receipt_sha256']==p.wind_fresh_sha
    assert w['files']==f['files'] and len(f['files'])==9 and w['actual_graph']==f['graph'] and f['root_uv_fresh_sha256']==sha(p.root_fresh)
    assert not f['render_qualified'] and not f['wpo_qualified'] and not f['terrain_fit_qualified'] and not f['runtime_authority']
    assert sha(p.cpu_wrapper)==p.cpu_wrapper_sha and sha(p.cpu_fresh)==p.cpu_fresh_sha
    cw=json.loads(p.cpu_wrapper.read_bytes());cf=json.loads(p.cpu_fresh.read_bytes());cs='FRESH_NATIVE_ROOTCPU_MESH_SOURCE_VERIFIED_PENDING_RUNTIME_RENDER_BUFFERS'
    assert cw['status']==cf['status']==cs and cw['fresh']['exit']==0 and cw['fresh_receipt_sha256']==p.cpu_fresh_sha and cf['prior_rootwind_fresh_sha256']==p.wind_fresh_sha
    assert cw['files']==cf['files'] and len(cf['files'])==10 and all(x in cf['files'] for x in f['files']) and cw['actual_proof']==cf['proof']
    cp=cf['proof'];root=json.loads(p.root_fresh.read_bytes());expected={**root['source'],'native_package':CPU_MESH,'material':WIND_MAT}
    assert cp['source_mesh']==expected and cp['root_uv']==root['root_uv'] and cp['allow_cpu_access'] is True and cp['full_precision_uv_build_flag'] is True
    assert cf['actual_runtime_cpu_render_buffer_readback']=='NOT_RUN' and not cf['wpo_qualified'] and not cf['terrain_fit_qualified'] and not cf['render_qualified'] and not cf['runtime_authority']
    stage=p.cpu_fresh.parent.parent;all_files={x['package']:x for x in cf['files']};assert len(all_files)==10 and set(FILES)<=set(all_files)
    for name,row in all_files.items():
        assert '..' not in name and not Path(name).is_absolute();source=stage/name;assert source.stat().st_size==row['bytes'] and sha(source)==row['sha256']
    seals=[dict(file=name,sha1=hashlib.sha1((stage/name).read_bytes()).hexdigest(),sha256=all_files[name]['sha256']) for name in FILES]
    receipt=dict(status='PRIVATE_BERMUDA_DIAGNOSTIC_SOURCE_APPROVAL_ONLY',root_wrapper=sha(p.root_wrapper),root_fresh=sha(p.root_fresh),wind_wrapper=p.wind_wrapper_sha,wind_fresh=p.wind_fresh_sha,cpu_wrapper=p.cpu_wrapper_sha,cpu_fresh=p.cpu_fresh_sha,roots=len(roots),files=seals,native_render=False,terrain=False,optical_motion=False,release=False)
    data=json.dumps(receipt,indent=2).encode();p.out.mkdir();(p.out/'StudioBermudaTrialReceipt.json').write_bytes(data)
    header='#pragma once\n#include "CoreMinimal.h"\n#include "BermudaTerrainSeat.h"\nnamespace WildwoodStudio::BermudaTrialApproved {\n'
    header+='inline constexpr TCHAR ReceiptSHA1[]=TEXT("'+hashlib.sha1(data).hexdigest()+'");\ninline constexpr TCHAR ReceiptSHA256[]=TEXT("'+hashlib.sha256(data).hexdigest()+'");\n'
    header+='inline constexpr unsigned SealCount=7;\nstruct Seal {const TCHAR* File;const TCHAR* SHA1;};\ninline constexpr Seal Seals[7]={\n'+''.join('{TEXT("'+s['file']+'"),TEXT("'+s['sha1']+'")},\n' for s in seals)+'};\n'
    header+='inline Ecology::BermudaSeat::RootSet Roots(){return {{{\n'+''.join(f'{{{x:.9f},{y:.9f},{bx:.9f},{by:.9f}}},\n' for x,y,bx,by in roots)+'}},true,true};}\n}\n'
    dest=p.out/'BermudaTrialSources.h';dest.write_text(header,encoding='ascii');print('private approval only',sha(dest),hashlib.sha256(data).hexdigest())
if __name__=='__main__':main()
