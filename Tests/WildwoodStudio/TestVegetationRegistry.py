import copy,sys,tempfile,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'Tools/WildwoodStudio'))
import VegetationRegistry as V
class TestRegistry(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.root=Path(self.tmp.name)
        self.e=self.root/'e';self.p=self.root/'p';self.e.mkdir();self.p.mkdir()
        self.proofs={}
        for name in ('owner','download','import','fresh','placement','capture','motion','technical','visual','performance','physical','approval','route'):
            self.proofs[name]=self.file(self.e,name+'.json',name.encode())
        self.asset=self.file(self.p,'Content/Test.uasset',b'synthetic package fixture')
        self.proposal=dict(layer='B',kind='tree',species='synthetic test spruce',family='conifer',role='Spruce',habitat=dict(soil_moisture=[.2,.8],slope=[0,.2]),motion='skeletal_branch')
        self.owned=dict(fab_listing_id='12345678-1234-1234-1234-123456789abc',display_name='Synthetic Test',variant='fixture',proposal=self.proposal)
        self.native=dict(native_kind='skeletal',bounds_m=[7,8,15],root_m=[0,0,0],bone_count=90,material_slots=2,packages=[self.asset])
        self.source='a'*40
    def tearDown(self):self.tmp.cleanup()
    def file(self,root,name,body):
        p=root/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(body)
        return dict(path=name,bytes=len(body),sha256=V.seal(p))
    def add(self,events,stage,data,*proofs):
        return V.append(events,'synthetic-01',stage,[self.proofs[x] for x in proofs],data,self.e,self.p)
    def owned_chain(self):return self.add([],'owned',self.owned,'owner')
    def opened(self):
        c=self.owned_chain();c=self.add(c,'downloaded',dict(download_files=[self.proofs['download']]),'download')
        c=self.add(c,'imported',self.native,'import');return self.add(c,'reopened',self.native,'fresh')
    def integrated(self,c):return self.add(c,'integrated',dict(source_commit=self.source,population_id='synthetic-trial',role='Spruce',native_package=self.asset['path'],placement_witness='placement.json'),'placement')
    def rendered(self,c):return self.add(c,'rendered',dict(source_commit=self.source,capture_set='capture.json',native_exit=0,visible_layers=['B'],motion_witness='motion.json'),'capture','motion')
    def qualified(self,c):
        return self.add(c,'qualified',dict(source_commit=self.source,technical_review='technical.json',visual_review='visual.json',motion_review='motion.json',performance_review='performance.json',physical_review='physical.json'),'technical','visual','motion','performance','physical')
    def test_owned_not_downloaded_or_admitted(self):
        v=V.roster(V.snapshot(self.owned_chain(),self.e,self.p))
        self.assertFalse(v['ordinary_default']);self.assertEqual(v['assets'][0]['stage'],'owned');self.assertIsNone(v['assets'][0]['native']);self.assertFalse(v['assets'][0]['integration_candidate'])
    def test_complete_progression(self):
        c=self.owned_chain();self.assertRaises(V.RegistryError,self.add,c,'reopened',self.native,'fresh')
        c=self.opened();r=V.roster(V.snapshot(c,self.e,self.p))['assets'][0]
        self.assertTrue(r['integration_candidate']);self.assertFalse(r['qualified'])
        self.assertFalse(V.habitat_support(r,dict(soil_moisture=.5,slope=.1)))
        self.assertTrue(V.habitat_support(r,dict(soil_moisture=.5,slope=.1,dry_contact=True)))
        self.assertFalse(V.habitat_support(r,dict(soil_moisture=.5,slope=.3,dry_contact=True)))
        c=self.qualified(self.rendered(self.integrated(c)));self.assertFalse(V.roster(V.snapshot(c,self.e,self.p))['assets'][0]['preview'])
        c=self.add(c,'preview',dict(source_commit=self.source,private_profile='test',owner_approval='approval.json',native_route_receipt='route.json'),'approval','route')
        r=V.roster(V.snapshot(c,self.e,self.p))['assets'][0];self.assertTrue(r['preview']);self.assertTrue(r['qualified'])
    def test_tamper_and_missing_receipt(self):
        c=self.opened();bad=copy.deepcopy(c);bad[0]['data']['display_name']='changed';self.assertRaises(V.RegistryError,V.snapshot,bad,self.e,self.p)
        self.assertRaises(V.RegistryError,self.add,c,'integrated',dict(source_commit=self.source,population_id='test',role='Spruce',native_package=self.asset['path'],placement_witness='invented.json'),'placement')
        (self.p/self.asset['path']).write_bytes(b'tampered');self.assertRaises(V.RegistryError,V.snapshot,c,self.e,self.p)
    def test_wrong_layers_unbound_and_actual_motion(self):
        p=dict(self.proposal,layer='E');self.assertRaises(V.RegistryError,V.proposal,p)
        p=dict(self.proposal,role=None);self.assertEqual(V.proposal(p)['role'],None)
        c=self.integrated(self.opened());c=self.add(c,'rendered',dict(source_commit=self.source,capture_set='capture.json',native_exit=0,visible_layers=['B'],motion_witness=None),'capture')
        self.assertRaises(V.RegistryError,self.qualified,c)
    def test_actual_owned_unknown_proposal_then_author(self):
        c=self.add([],'owned',dict(self.owned,proposal=None),'owner')
        r=V.roster(V.snapshot(c,self.e,self.p))['assets'][0];self.assertIsNone(r['proposal'])
        c=self.add(c,'proposal',self.proposal,'owner')
        r=V.roster(V.snapshot(c,self.e,self.p))['assets'][0];self.assertEqual(r['stage'],'owned');self.assertFalse(r['integration_candidate'])
        c=self.add(c,'downloaded',dict(download_files=[self.proofs['download']]),'download')
        c=self.add(c,'imported',self.native,'import');c=self.add(c,'reopened',self.native,'fresh')
        self.assertTrue(V.roster(V.snapshot(c,self.e,self.p))['assets'][0]['integration_candidate'])
    def test_native_reopen_mismatch(self):
        c=self.owned_chain();c=self.add(c,'downloaded',dict(download_files=[self.proofs['download']]),'download');c=self.add(c,'imported',self.native,'import')
        self.assertRaises(V.RegistryError,self.add,c,'reopened',dict(self.native,bounds_m=[7,8,14]),'fresh')
    def test_no_count_as_visual_coverage(self):
        r=dict(view_id='synthetic-view',layer='C',visible_fraction=.28,species=['fixture'],distance_band='5-20',sightline_m=8)
        self.assertEqual(V.visible_structure([r])[0]['visible_fraction'],.28)
        self.assertRaises(V.RegistryError,V.visible_structure,[r,r]);self.assertRaises(V.RegistryError,V.visible_structure,[dict(r,visible_fraction=1.2)])
        self.assertEqual(V.visible_structure([]),[])
if __name__=='__main__':unittest.main()
