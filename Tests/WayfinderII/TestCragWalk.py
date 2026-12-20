"""Synthetic parser cases. Real installation is checked by CragWalk.py."""
from contextlib import redirect_stdout
from io import StringIO
from unittest import TestCase,main
from CragWalk import compare,SEEDS,grass_audit,bedding_audit


class TestCliff(TestCase):
    def setUp(self):
        self.original=''.join(f'PROVINCE_{k} 1\n' for k in (
            'GRID','WALK','FIELD','GROVE','UNDERSTORY','FLOOR_GPU','FLOOR_ROW',
            'FALL','FOAM','SITE','PORTRAIT','BOOKMARK','STONE'))
        self.original+='PROVINCE_TREE id=300\n'*6+'GENESIS_PHOTO position=X=123\n'*12
        self.original+='PROVINCE_BODY sample=44 actor=23 floor=45 grounded=1\n'
        self.new=self.original+'PROVINCE_SHADE trees=1 pairs=120\n'*6
        for seed in SEEDS:
            self.new+=('PROVINCE_SHINGLE material=1 vertices=32\n'
                       'PROVINCE_CRAG left=1 right=1 faces=280 height=12 ready=1 stamp=0ad1389bad138902\n'
                       'PROVINCE_CRAG_VIEW rays=1824 rock=101 steep=39 near_cm=219\n')
            for k in (1,2):
                self.new+=f'RIB {seed} {k} {3-k*2} 65 87 12 1 0 2 1 11\n'

    def check(self,body):
        with redirect_stdout(StringIO()):
            compare(self.original,body,True)

    def test_layers(self):
        trial=self.new.replace('0ad1389bad138902','9ad1389bad138902')
        trial+='PROVINCE_BED_VIEW hits=7 blocks=2 stamp=9ad1389bad138902\n'*3
        for seed,left,right in [(232,5,2),(204,2,4),(17437,2,3)]:
            trial+=f'PROVINCE_BED_LAYER seed={seed} left={left} right={right} stamp=9ad1389bad138902\n'
        with redirect_stdout(StringIO()):
            bedding_audit(self.new,trial)
            for key,bad in [('seed=232','seed=204'),('right=4','right=3'),('height=12','height=13'),
                            ('hits=7','hits=0'),('blocks=2','blocks=9'),('BED_VIEW','NONE'),
                            ('RIB 204 1','RIB 204 7'),('stamp=9ad','stamp=0ad')]:
                with self.assertRaises(AssertionError):
                    bedding_audit(self.new,trial.replace(key,bad,1))

    def test_grass(self):
        visits=''.join(f'PROVINCE_ROCK_GRASS seed={seed} roots={11+i} queries=17 matched=1\n'
                       f'PROVINCE_FIELD patches={4+i}\nPROVINCE_FIELD patches=7\n'
                       for i,seed in enumerate(SEEDS))
        with redirect_stdout(StringIO()):
            grass_audit(visits+'PROVINCE_ROCK_GRASS seed=4 roots=55 queries=3 matched=1\n')
            for key,bad in [('roots=11','roots=10'),('patches=4','patches=5'),
                            ('seed=232','seed=204'),('matched=1','matched=0'),
                            ('queries=17','queries=0'),('ROCK_GRASS','MISSING')]:
                with self.assertRaises(AssertionError):
                    grass_audit(visits.replace(key,bad,1))

    def test_reference(self):
        self.check(self.new.replace('actor=23','actor=29').replace('floor=45','floor=78'))

    def test_deposits(self):
        candidate=self.new.replace('faces=280','faces=322').replace('PROVINCE_CRAG_VIEW',
            'PROVINCE_TALUS pieces=1 faces=42 stamp=0ad1389bad138902\n'
            'PROVINCE_TALUS_VIEW hits=12 pieces=1 unknown=0 stamp=0ad1389bad138902\nPROVINCE_CRAG_VIEW')
        with redirect_stdout(StringIO()):
            compare(self.new,candidate,True,True)
            for source,bad in [('faces=42 ','faces=41 '),('pieces=1','pieces=0'),('RIB 232 1','RIB 232 3'),
                               ('faces=322','faces=280'),('stamp=0ad13','stamp=0ad14'),('TALUS','MISS'),
                               ('unknown=0','unknown=1'),('hits=12','hits=0'),('hits=12','hits=102'),
                               ('TALUS_VIEW hits=12 pieces=1','TALUS_VIEW hits=12 pieces=2')]:
                with self.assertRaises(AssertionError):
                    compare(self.new,candidate.replace(source,bad,1),True,True)

    def test_mutations(self):
        for key,bad in [('faces=280','faces=139'),('height=12','height=nan'),('ready=1','ready=0'),
                        ('material=1','material=0'),('vertices=32','vertices=0'),('steep=39','steep=0'),
                        ('rock=101','rock=38'),('rays=1824','rays=1823'),('near_cm=219','near_cm=-1'),
                        ('pairs=120','pairs=220'),('id=300','id=301'),('grounded=1','grounded=0'),
                        ('X=123','X=124'),('232 2 -1','232 1 -1'),('204 2 -1','204 2 1'),
                        ('17437 1 1','17437 1 0'),('65 87','nan 87'),('1 0 2','1 1 2'),
                        ('stamp=0ad','stamp=zz0'),('FLOOR_ROW 1','FLOOR_ROW 0')]:
            with self.subTest(key=key),self.assertRaises(AssertionError):
                self.check(self.new.replace(key,bad,1))


if __name__=='__main__':
    main()
