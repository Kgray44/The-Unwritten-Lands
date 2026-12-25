"""Private D-only attended Hanami editor-game preview. Read-only by default."""
from pathlib import Path
import argparse,hashlib,json,re,subprocess
ROOT=Path(r'D:\UnwrittenLands');E=ROOT/'Evidence'
COPY=ROOT/'WildwoodStudioRuntime/4c4c6c07dada';WORK=COPY/'Project'
def req(ok,why):
    if not ok:raise RuntimeError(why)
def sha(p):
    req(p.is_file() and p.resolve()==p,'Exact regular file required')
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def pin(p,h):
    req(re.fullmatch('[0-9a-f]{64}',h) and sha(p)==h,'Exact proof mismatch: '+str(p))
    return json.loads(p.read_bytes()) if p.suffix=='.json' else None
def main():
    a=argparse.ArgumentParser(description=__doc__);a.add_argument('--approval',type=Path,required=True);a.add_argument('--approval-sha',required=True);a.add_argument('--launch',action='store_true');a.add_argument('--owner-attended-smoke',action='store_true');a.add_argument('--smoke-attempt');args=a.parse_args()
    q=args.approval.resolve();req(q.is_relative_to(E),'Private evidence approval only');o=pin(q,args.approval_sha)
    req(o['status']=='ROOT_APPROVED_HANAMI_ATTENDED_RESEARCH' and not o['release_eligible'] and not o['publication_authority'] and o['visual_accepted'] and o['actual_performance_accepted'],'Explicit actual optical/performance approval required')
    source=o['source'];req(re.fullmatch('[0-9a-f]{40}',source),'Exact source identity')
    c=pin(COPY/'studio-copy.json',o['copy_sha256']);req(c['source']==source and c['project']==str(WORK) and not c['package_built'],'Exact isolated candidate')
    pin(WORK/'Binaries/Win64/UnrealEditor-UnwrittenLands.dll',o['dll_sha256']);pin(WORK/'UnwrittenLands.uproject',c['project_sha256']);pin(WORK/'Config/DefaultEngine.ini',c['private_renderer_sha256'])
    pin(WORK/'Source/UnwrittenLands/WildwoodStudio/StudioHanamiAttendedPreviewPrivate.h',o['private_header_sha256'])
    for name,status in (('compile','ACTUAL_EDITOR_COMPILE_ONLY_PASS'),('route','LOCAL_EDITOR_ROUTE_PASS_PENDING_VISUAL_REVIEW'),('geography','LOCAL_EDITOR_COVERAGE_PASS_PENDING_VISUAL_REVIEW')):
        x=pin(E/f'studio-native-{source[:8]}-local-v1-{name}-result.json',o[name+'_sha256'])
        req(x['source']==source and x['status']==status and x['editor_exit']==0 and x['editor_dll_sha256']==o['dll_sha256'] and x['copy_receipt_sha256']==o['copy_sha256'] and (name=='compile' or x['game_exit']==0),'Exact native ordinary proof')
    req(len(o['actual_research_proofs'])>=2,'Actual research and independent visual evidence required')
    for row in o['actual_research_proofs']:
        p=Path(row['file']).resolve();req(p.is_relative_to(E),'Exact native research proof');pin(p,row['sha256'])
    approval=Path(o['native_admission_receipt']).resolve();req(approval.is_relative_to(E),'Private native admission')
    native=pin(approval,o['native_admission_sha256'])
    req(native['status']=='ROOT_REVIEWED_HANAMI_ATTENDED_NATIVE_ADMISSION' and native['visual_accepted'] and native['actual_performance_accepted'] and native['approved_c_research']==o['approved_c_research'] and not native['release_eligible'],'Exact compiled private native approval')
    req(type(o['approved_v9_meadow']) is bool and native['approved_v9_meadow'] is o['approved_v9_meadow'] and (o['approved_v9_meadow'] or not(o['approved_c_research'] or o['approved_irregular_meadow'])),'Exact V8/V9 private arm')
    for key,label in (('approved_irregular_meadow','irregular_visual'),('approved_stable_stream_pacing','stable_stream_performance')):
        req(type(o[key]) is bool and native[key] is o[key],'Exact selected private compiled option')
        if o[key]:
            row=o[label+'_receipt'];p=Path(row['file']).resolve();req(p.is_relative_to(E),'Actual option review location')
            reviewed=pin(p,row['sha256'])
            req(native[label+'_sha256']==row['sha256'] and reviewed['actual_native_qualification'] and reviewed['independent_review_accepted'],'Actual selected option independently verified')
    namesuffix='Hanami-SpringFloor-V8Habitat'
    if o['approved_v9_meadow']:namesuffix+='-V9Meadow'
    if o['approved_c_research']:namesuffix+='-CResearch'
    if o['approved_irregular_meadow']:namesuffix+='-IrregularMeadow'
    if o['approved_stable_stream_pacing']:namesuffix+='-StableStream'
    profile=ROOT/'StudioHanamiResearchProfiles'/(namesuffix+'-Owner01')
    req(profile.resolve()==profile and not any((ROOT/n).exists() for n in ('active.json','pending.json','gaming-mode.gate')),'Native or gaming gate active')
    req(not args.launch or args.owner_attended_smoke or o['actual_attended_smoke_pass'],'Actual attended smoke proof required for player launch')
    req((args.owner_attended_smoke and args.launch and args.smoke_attempt and re.fullmatch('[a-z0-9-]{1,24}',args.smoke_attempt)) or (not args.owner_attended_smoke and not args.smoke_attempt),'Explicit fresh root-owned attended smoke attempt')
    if o['actual_attended_smoke_pass']:
        smoke=Path(o['attended_smoke_file']).resolve();req(smoke.is_relative_to(E),'Exact attended smoke receipt');x=pin(smoke,o['attended_smoke_sha256'])
        req(x['source']==source and x['dll_sha256']==o['dll_sha256'] and x['actual_user_control'] and x['actual_return_reentry'] and x['actual_no_ordinary_save_mutation'],'Actual attended movement and isolated return/reentry')
    names=subprocess.check_output(['tasklist','/fo','csv','/nh'],text=True,errors='replace').lower()
    req(not any(n in names for n in ('unrealeditor.exe','unwrittenlands.exe','unrealbuildtool.exe','shadercompileworker.exe')),'Native slot not idle')
    if not args.launch:
        print(json.dumps({'status':'READ_ONLY_EXACT_HANAMI_ATTENDED_PREVIEW_ADMISSION','profile':str(profile),'source':source,'native_launched':False,'attended_smoke_pending':not o['actual_attended_smoke_pass'],'release_eligible':False}));return
    profile.mkdir(parents=True,exist_ok=True)
    rows=[dict(file=str(approval),sha256=o['native_admission_sha256'],name='StudioHanamiAttendedPreviewReceipt.json'),*o['private_profile_receipts']]
    expected={'StudioHanamiAttendedPreviewReceipt.json','StudioYoshinoReceipt.json','StudioHanamiPetalReceipt.json','StudioHanamiIndyAdultReceipt.json'}
    if o['approved_c_research']:expected.add('StudioHanamiThe8CResearchReceipt.json')
    req({r['name'] for r in rows}==expected and len(rows)==len(expected),'Exact private profile receipt roster')
    for row in rows:
        src=Path(row['file']).resolve();req(src.is_relative_to(E),'Exact private profile receipt');pin(src,row['sha256']);name=row['name'];req(Path(name).name==name and name.endswith('.json'),'Isolated profile receipt filename')
        dst=profile/name
        if dst.exists():req(sha(dst)==row['sha256'],'Existing profile approval differs')
        else:
            with dst.open('xb') as f:f.write(src.read_bytes())
    flags=['-game','-StudioHanamiAttendedPreview','-WildwoodStudioProject','-SaveToUserDir',f'-UserDir={profile}','-StudioCC0Production','-WildwoodStudioGroundTrial','-StudioSeatWitness','-StudioBiomePopulationTrial','-StudioHanamiYoshinoTrial','-StudioHanamiMappedV7','-StudioHanamiSpringHabitatV8','-StudioHanamiNaturalPassageTrial','-StudioHanamiIndyAdultTrial','-StudioHanamiSpringFloorTrial','-StudioHanamiPetalGroundTrial','-StudioReferenceVolume','-StudioLightingReadback','-StudioLightTransport=baseline','-StudioFixedEV=-4.614979']
    if o['approved_v9_meadow']:flags.append('-StudioHanamiMeadowV9')
    if o['approved_c_research']:flags.append('-StudioHanamiThe8CResearch')
    if o['approved_irregular_meadow']:flags.append('-StudioHanamiMeadowIrregular')
    if o['approved_stable_stream_pacing']:flags.append('-StudioHanamiStableStreamPacing')
    editor=Path.home()/'Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe'
    req(editor.is_file(),'Installed editor required')
    if args.owner_attended_smoke:
        # Root-controlled actual keyboard/mouse session, not a test route.
        # No foreground owner interaction is required from KG; the root may
        # perform the actual inputs while the game owns the local player.
        logs=profile/'Saved/Logs';logs.mkdir(parents=True,exist_ok=True)
        log=logs/f'HanamiAttendedSmoke-{args.smoke_attempt}.log';receipt=E/f'hanami-attended-{source[:8]}-{args.smoke_attempt}-actual-runtime.json'
        req(not log.exists() and not receipt.exists(),'Fresh immutable attended native smoke paths')
        flags.append(f'-ABSLOG={log}')
        def retained():
            roots=(ROOT/'StudioPlayerProfile',ROOT/'StudioPlayerProfileV2')
            saves={str(p):sha(p)for d in roots for p in (d/'Saved/SaveGames').rglob('*')if p.is_file()}
            return {'latest':sha(ROOT/'latest.json'),'preview':sha(ROOT/'lantern-preview.json'),'v1_copy':sha(ROOT/'WildwoodStudioRuntime/5289585ea13d/studio-copy.json'),'v2_copy':sha(ROOT/'WildwoodStudioV2Runtime/b904c3acad5e/studio-copy.json'),'existing_studio_saves':saves,'experimental_copy':sha(COPY/'studio-copy.json'),'experimental_dll':sha(WORK/'Binaries/Win64/UnrealEditor-UnwrittenLands.dll')}
        before=retained()
        process=subprocess.Popen([str(editor),str(WORK/'UnwrittenLands.uproject'),'/Game/UnwrittenLands/Worlds/Maps/L_Windward?game=/Script/UnwrittenLands.HorizonMode?HanamiPrivatePreview01',*flags],cwd=WORK)
        print(json.dumps({'status':'ATTENDED_NATIVE_SMOKE_RUNNING','pid':process.pid,'log':str(log)}),flush=True)
        exitcode=process.wait()
        after=retained();payload=dict(status='ACTUAL_ATTENDED_SMOKE_RUNTIME_TERMINAL_PENDING_CONTROL_REVIEW',source=source,dll_sha256=o['dll_sha256'],copy_sha256=o['copy_sha256'],launch_approval_sha256=args.approval_sha,profile=str(profile),actual_game_exit=exitcode,actual_log=str(log),actual_log_sha256=sha(log),retention_before=before,retention_after=after,ordinary_save_mutation=before!=after,grass_interaction_activated=False,release_eligible=False)
        with receipt.open('x',encoding='utf-8')as f:json.dump(payload,f,indent=2)
        print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),actual_exit=exitcode,retention_unchanged=before==after)),flush=True)
        req(exitcode==0 and before==after,'Actual attended smoke terminal held')
    else:
        subprocess.Popen([str(editor),str(WORK/'UnwrittenLands.uproject'),'/Game/UnwrittenLands/Worlds/Maps/L_Windward?game=/Script/UnwrittenLands.HorizonMode?HanamiPrivatePreview01',*flags],cwd=WORK)
if __name__=='__main__':main()
