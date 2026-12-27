"""Small synthetic unit tests; no real game admission, no command execution."""
import hashlib,json,tempfile,unittest,struct,zlib
from pathlib import Path
from unittest.mock import patch
import FoundryHanamiAdapter as A

class AdapterTests(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory(dir=Path(__file__).resolve().parent)
        self.root=Path(self.tmp.name).resolve();self.addCleanup(self.tmp.cleanup)
        self.e=self.root/'Evidence';self.e.mkdir()
        self.d=dict(version=1,kind=A.KIND,case=A.CASE,profile=A.PROFILE,source='1'*40,public='2'*40,native_group_only=True,owner_activation=False,publication=False,s02_admitted=False,lease_owner='existing_hanami_package_worker',status='REVIEWED_LOCAL_SPECIAL_ADAPTER_PENDING_ACTUAL_ADMISSION')
        self.p=A.paths(self.root,self.d)
        for k,file in [('driver_sha256',self.p['driver']),('common_sha256',self.p['common']),('physical_parser_sha256',self.e/'studio-hanami-art-carpet-bank-physical-evidence-next.py'),('extra_parser_sha256',self.e/'studio-hanami-art-carpet-bank-extra-evidence-r03.py'),('astra_parser_sha256',self.e/'studio-astra-s03s06-readback-next.py')]:
            file.write_text('SYNTHETIC NOT EXECUTABLE '+k);self.d[k]=A.sha(file)
        self.descriptor=self.e/'binding.json';self.descriptor.write_text(json.dumps(self.d));self.dsha=A.sha(self.descriptor)
        self.req={k:self.d[k] for k in ('kind','case','profile','source','public')}
        self.a=dict(status=A.ADMISSION_STATUS,source=self.d['source'],public=self.d['public'],headers=38,content_count=1738,s02_directional_apron_admitted=False,carpet_bank_astra_source_receipts={'fixture':'synthetic'},carpet_bank_astra_external_source_receipts={'fixture':'synthetic'},copy_sha='3'*64,dll_sha='4'*64,content_map='5'*64,plan_sha='6'*64,owner05_feedback_approval_sha256='7'*64,prior_art_surface_group_sha256='8'*64,retention={'synthetic':'9'*64})
        self.p['admission'].write_text(json.dumps(self.a));self.asha=A.sha(self.p['admission'])
        self.p['riparian'].parent.mkdir(parents=True);self.p['riparian'].write_text('SYNTHETIC');self.p['mantle'].write_text('SYNTHETIC');self.rsha=A.sha(self.p['riparian']);self.msha=A.sha(self.p['mantle'])
    def route(self,req=None,**kw):return A.route(self.root,self.descriptor,self.dsha,self.req if req is None else req,admission_sha=self.asha,r05_sha=self.rsha,mantle_sha=self.msha,**kw)
    def png(self,width=1280,height=720):
        def chunk(kind,data):return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data)&0xffffffff)
        return bytes.fromhex('89504e470d0a1a0a')+chunk(b'IHDR',struct.pack('>IIBBBBB',width,height,8,2,0,0,0))+chunk(b'IDAT',zlib.compress((b'\0'+b'\0'*(width*3))*height))+chunk(b'IEND',b'')
    def optical_row(self):
        return dict(id='d99bacf856f32f8b',same_capture_view='1',actual_tree_depth='1',actual_water_depth_pass='1',
                    actual_terrain_depth='1',control_substrate_proxy='1',calibrated='1',crown_over_water='1',
                    branch_material_id='0',woody_branch_review_hold='1',player_camera_changed='0',
                    scene_visibility_mutated='0',post_performance='1',release='0',crown_pixels='75',largest='64',
                    open_rock_control='100',game_frame='123')
    def valid_payload(self):
        e={k:{n: {'fixture':'synthetic structurally representative'} for n in keys} if keys else [{'fixture':'synthetic row'}] for k,keys in A.ANCHORS.items()}
        screen=self.p['profile']/'Saved/Screenshots';screen.mkdir(parents=True,exist_ok=True);pic=screen/'StudioCoverageBankGround.png';pic.write_bytes(self.png())
        # Sized native fixture outputs hold only synthetic zero bytes and a tiny
        # test PNG. Nothing here certifies real raw geometry or Unreal execution.
        bank=self.p['profile']/'Saved/BankOpticalWitness';bank.mkdir(parents=True,exist_ok=True)
        entries={}
        for n,size in [('depth-and-physical.f32',512*512*9*4),('labels.u8',512*512)]:
            q=bank/n
            with q.open('wb') as f:f.truncate(size)
            entries[n]=dict(bytes=size,sha256=A.sha(q))
        for n,data in [('actual-lit.png',self.png(512,512)),('receipt.txt',b'id=d99bacf856f32f8b width=512 height=512 min_crown_pixels=64 min_control_pixels=64 frame=123 crown_pass=1 woody_branch_material_hold=1 calibrated=1 crown_pixels=75 largest=64 open_rock_control=100')]:
            q=bank/n;q.write_bytes(data);entries[n]=dict(bytes=len(data),sha256=A.sha(q))
        e['actual_bank_crown_over_water_optical']=dict(gate={'crown_over_water':'1','woody_branch_review_hold':'1'},actual_result=[self.optical_row()],actual_crown_over_water=True,woody_branch_material_hold=True,visual_accepted=False,artifacts=entries)
        return dict(independent_feature_evidence=e,independent_feature_holds={},actual_images={pic.name:A.sha(pic)},woody_branch_material_review=dict(status='HOLD_NO_ACTUAL_BRANCH_MATERIAL_CLASSIFICATION',art_accepted=False))
    def result(self,**fields):
        self.p['profile'].mkdir(parents=True,exist_ok=True);manifest=self.p['profile']/'HanamiPreview02.manifest';manifest.write_text('\n'.join(['HANAMI_PRIVATE_PREVIEW02','fixture',self.a['source'],'a'*40,self.a['copy_sha'],self.a['content_map'],'2447','ART_CARPET_BANK_V1','31']))
        self.p['raw'].write_text('SYNTHETIC RAW NOT NATIVE\n'
            'STUDIO_HANAMI_ART_CARPET_BANK_ADMISSION exact_profile=1 full_hst_soil_base=1 manifest_optional_bits=31 physical_mantle=1 bank_nomination=1 owner=0 release=0\n'
            'STUDIO_HANAMI_LANDSCAPE_GEO_TRIAGE_PASS mask=2447 single_world=1 owner_activation=0 release=0\n'
            'STUDIO_HANAMI_BANK_OPTICAL_GATE crown_over_water=1 woody_branch_review_hold=1 post_performance=1 release=0\n'+
            'STUDIO_HANAMI_BANK_OPTICAL_RESULT '+' '.join(k+'='+v for k,v in self.optical_row().items())+'\n')
        r=dict(status=A.PASS,source=self.a['source'],public=self.a['public'],copy_sha256=self.a['copy_sha'],dll_sha256=self.a['dll_sha'],content_map=self.a['content_map'],profile=str(self.p['profile']),mask=2447,retention_before=self.a['retention'],retention_after=self.a['retention'],release_eligible=False,publication_authority=False,owner_activated=False,art_accepted=False,same_camera_claim=False,individual_causal_claim=False,actual_game_exit=0,actual_log=str(self.p['raw']),actual_log_sha256=A.sha(self.p['raw']),actual_r05_riparian_sha256=self.rsha,actual_physical_mantle_portable_sha256=self.msha,physical_parser_sha256=self.d['physical_parser_sha256'],extra_parser_sha256=self.d['extra_parser_sha256'],astra_parser_sha256=self.d['astra_parser_sha256'],optional_mask=31,diagnostic_timing_overhead_not_isolated=True,flags=A.exact_flags(self.p['profile'],manifest),manifest_sha256=A.sha(manifest),actual=fields.get('actual') if 'actual' in fields else self.valid_payload())
        r.update(fields);self.p['result'].write_text(json.dumps(r));return A.translate(self.root,self.descriptor,self.dsha,self.req,admission_sha=self.asha,r05_sha=self.rsha,mantle_sha=self.msha,result_sha=A.sha(self.p['result']))
    def test_exact_route_only(self):
        r=self.route();self.assertFalse(r['acquire_foundry_lease']);self.assertEqual(r['argv'][-1],'--inspect');self.assertFalse(r['actual_native_executed']);self.assertEqual(self.route(operator_native_reviewed=True)['argv'][-1],'--owner-native-slot-reviewed')
    def test_metadata_cannot_inject_command_or_profile(self):
        for bad in (dict(self.req,command='malicious'),dict(self.req,profile='default'),dict(self.req,source='c'*40)):
            with self.assertRaises(ValueError):self.route(bad)
    def test_gaming_stops_before_hashes(self):
        (self.root/'gaming-mode.gate').touch()
        with patch.object(A,'sha',side_effect=AssertionError('no hashing in gaming')):
            with self.assertRaises(ValueError):self.route()
    def test_tampered_driver(self):
        self.p['driver'].write_text('changed')
        with self.assertRaises(ValueError):self.route()
    def test_existing_profile_not_rerun(self):
        self.p['profile'].mkdir(parents=True)
        with self.assertRaises(ValueError):self.route()
    def test_terminal_technical_only(self):
        r=self.result();self.assertEqual(r['outcome'],'pass');self.assertEqual(r['actual_pass_count'],70);self.assertFalse(r['release_eligible']);self.assertEqual(r['visual_acceptance'],'PENDING_INDEPENDENT_ACTUAL_REVIEW');self.assertLess(len(json.dumps(r)),65536)
    def test_partial_is_not_pass(self):
        with self.assertRaises(ValueError):self.result(actual=dict(independent_feature_evidence={},independent_feature_holds={},actual_images={'synthetic':True}))
    def test_native_hold_preserves_failure(self):
        r=self.result(status='HOLD_ACTUAL_COHESIVE_ART_TECHNICAL',actual=dict(independent_feature_evidence={},independent_feature_holds={'actual_riparian_bank':'synthetic hold'}));self.assertEqual(r['outcome'],'fail');self.assertEqual(r['feature_checks']['actual_riparian_bank'],'hold')
    def test_false_exit_cannot_be_zero(self):
        for bad in (False,True,0.0,'0'):
            with self.assertRaises(ValueError):self.result(actual_game_exit=bad,actual={})
    def test_null_empty_or_placeholder_payloads(self):
        for bad in (None,{}, {'synthetic':True}):
            with self.assertRaises(ValueError):self.result(actual=dict(independent_feature_evidence={k:bad for k in A.FEATURES},independent_feature_holds={},actual_images={'not-a-file':'not-a-hash'}))
    def test_placeholder_switches_not_provenance(self):
        with self.assertRaises(ValueError):self.result(status='HOLD_ACTUAL_COHESIVE_ART_NATIVE',actual={},flags=['-synthetic'+str(i) for i in range(88)]+['-StudioHanamiPreview02PhysicalPetalMantle','-StudioHanamiRiparianNomination'])
    def test_yield_and_timeout_preserve_interrupted(self):
        for code in (75,124):
            r=self.result(status='HOLD_ACTUAL_COHESIVE_ART_NATIVE',actual_game_exit=code,actual={})
            self.assertEqual(r['outcome'],'interrupted');self.assertEqual(r['actual_game_exit'],code)
    def test_hold_image_not_a_hash_or_image(self):
        screen=self.p['profile']/'Saved/Screenshots';screen.mkdir(parents=True);pic=screen/'x.png';pic.write_text('not an image')
        for images in ({'x.png':'not-hash'},{'x.png':A.sha(pic)},{'../x.png':A.sha(pic)},{'C:/x.png':A.sha(pic)}):
            with self.assertRaises(ValueError):self.result(status='HOLD_ACTUAL_COHESIVE_ART_NATIVE',actual={'actual_images':images})
    def test_actual_image_tamper(self):
        screen=self.p['profile']/'Saved/Screenshots';screen.mkdir(parents=True);pic=screen/'x.png';pic.write_bytes(self.png());digest=A.sha(pic);pic.write_bytes(self.png(512,512))
        with self.assertRaises(ValueError):self.result(status='HOLD_ACTUAL_COHESIVE_ART_NATIVE',actual={'actual_images':{'x.png':digest}})
    def test_exact_flags_values(self):
        self.p['profile'].mkdir(parents=True);manifest=self.p['profile']/'HanamiPreview02.manifest';manifest.write_text('\n'.join(['HANAMI_PRIVATE_PREVIEW02','fixture',self.a['source'],'a'*40,self.a['copy_sha'],self.a['content_map'],'2447','ART_CARPET_BANK_V1','31']))
        flags=A.exact_flags(self.p['profile'],manifest)
        for key,replacement in (('-ResX=1280','-ResX=640'),('-StudioHanamiPreview02Landscape=candidate','-StudioHanamiPreview02Landscape=reference')):
            bad=[replacement if v==key else v for v in flags]
            with self.assertRaises(ValueError):self.result(status='HOLD_ACTUAL_COHESIVE_ART_NATIVE',actual={},flags=bad)
    def test_nonzero_terminal_pass_rejected(self):
        with self.assertRaises(ValueError):self.result(actual_game_exit=75,actual={})
    def test_optical_marker_mismatch(self):
        payload=self.valid_payload();payload['independent_feature_evidence']['actual_bank_crown_over_water_optical']['actual_result'][0]['largest']='16'
        with self.assertRaises(ValueError):self.result(actual=payload)
    def test_header_only_optical_png_with_updated_digest_rejected(self):
        payload=self.valid_payload();pic=self.p['profile']/'Saved/BankOpticalWitness/actual-lit.png'
        pic.write_bytes(pic.read_bytes()[:33])
        payload['independent_feature_evidence']['actual_bank_crown_over_water_optical']['artifacts']['actual-lit.png']=dict(bytes=33,sha256=A.sha(pic))
        with self.assertRaises(ValueError):self.result(actual=payload)
    def test_header_only_group_png_with_updated_digest_rejected(self):
        screen=self.p['profile']/'Saved/Screenshots';screen.mkdir(parents=True);pic=screen/'x.png';pic.write_bytes(self.png()[:33])
        with self.assertRaises(ValueError):self.result(status='HOLD_ACTUAL_COHESIVE_ART_NATIVE',actual={'actual_images':{'x.png':A.sha(pic)}})
    def test_png_complete_scanlines_and_damage_rejection(self):
        pic=self.e/'codec.png'
        def chunk(kind,data):return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data)&0xffffffff)
        head=self.png(4,3)[:33];end=chunk(b'IEND',b'');stride=13
        good=b''.join(bytes([i])+b'\x12'*12 for i in (1,2,4));compressed=zlib.compress(good)
        # Correctly split IDAT is accepted; all filter bytes must be legal.
        valid=head+chunk(b'IDAT',compressed[:3])+chunk(b'IDAT',compressed[3:])+end
        pic.write_bytes(valid);self.assertEqual(A.verified_png(pic,A.sha(pic),4,3),len(valid))
        damaged=bytearray(valid);damaged[42]^=1
        cases=[
            bytes(damaged),valid[:-1],valid+b'X',head+end,
            head+chunk(b'IDAT',compressed[:-1])+end,
            head+chunk(b'IDAT',compressed+zlib.compress(b'x'))+end,
            head+chunk(b'IDAT',zlib.compress(good[:-1]))+end,
            head+chunk(b'IDAT',zlib.compress(good+b'X'))+end,
            head+chunk(b'IDAT',zlib.compress(b'\x05'+good[1:]))+end,
            head+chunk(b'IDAT',compressed[:3])+chunk(b'tEXt',b'a\0b')+chunk(b'IDAT',compressed[3:])+end,
            head+chunk(b'acTL',b'\0'*8)+chunk(b'IDAT',compressed)+end,
        ]
        for bad in cases:
            pic.write_bytes(bad)
            with self.assertRaises(ValueError):A.verified_png(pic,A.sha(pic),4,3)
    def test_valid_rgba8_png(self):
        def chunk(kind,data):return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data)&0xffffffff)
        pic=self.e/'rgba.png';pic.write_bytes(bytes.fromhex('89504e470d0a1a0a')+chunk(b'IHDR',struct.pack('>IIBBBBB',4,2,8,6,0,0,0))+
            chunk(b'IDAT',zlib.compress((b'\0'+b'\xff'*16)*2))+chunk(b'IEND',b''))
        self.assertEqual(A.verified_png(pic,A.sha(pic),4,2),pic.stat().st_size)
    def test_identity_mismatch(self):
        with self.assertRaises(ValueError):self.result(dll_sha256='c'*64)

if __name__=='__main__':unittest.main()
