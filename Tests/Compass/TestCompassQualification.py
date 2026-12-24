"""Synthetic log negative tests only, no claim of actual native captures."""
import hashlib
from PIL import Image
import sys
import tempfile
import unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'Tools'))
from CompassQualification import inspect,REQUIRED,TOKEN


def fixture(tmp):
    root=Path(tmp)/'WayfinderTest-Compass-Synthetic';root.mkdir();log=root/'test.log';revision='a'*40
    log.write_text('GENESIS_BUILD Test revision=aaaaaaaa\n'+'\n'.join(f'COMPASS_REVIEW step={i} ok=1' for i in range(31))+'\nCOMPASS_REVIEW comparison NOT_RUN\n'+TOKEN+'0\nLogExit: Exiting.\n')
    for i,name in enumerate(REQUIRED):Image.new('RGB',(320,240),(i*23,i*19,i*17)).save(root/(name+'.png'))
    return root,log,revision


class NativeEvidence(unittest.TestCase):
    def test_scoped_fixture(self):
        with tempfile.TemporaryDirectory() as temp:
            root,log,rev=fixture(temp);result=inspect(log,root,expected_revision=rev,expected_resolution=(320,240),exit_code=0)
            self.assertEqual(result['comparison'],'NOT_RUN');self.assertFalse(result['publication_authority']);self.assertIn('owner visual review',result['remaining'])
    def test_missing_step_or_wrong_revision_or_exit(self):
        with tempfile.TemporaryDirectory() as temp:
            root,log,rev=fixture(temp)
            for wrong,exit_code in (('b'*40,0),(rev,1)):
                with self.assertRaises(ValueError):inspect(log,root,expected_revision=wrong,expected_resolution=(320,240),exit_code=exit_code)
            log.write_text(log.read_text().replace('COMPASS_REVIEW step=13 ok=1\n',''))
            with self.assertRaises(ValueError):inspect(log,root,expected_revision=rev,expected_resolution=(320,240),exit_code=0)
    def test_missing_or_identical_image_fails(self):
        with tempfile.TemporaryDirectory() as temp:
            root,log,rev=fixture(temp);p=root/(REQUIRED[0]+'.png');same=p.read_bytes();p.unlink()
            with self.assertRaises(ValueError):inspect(log,root,expected_revision=rev,expected_resolution=(320,240),exit_code=0)
            for n in REQUIRED:(root/(n+'.png')).write_bytes(same)
            with self.assertRaises(ValueError):inspect(log,root,expected_revision=rev,expected_resolution=(320,240),exit_code=0)

if __name__=='__main__':unittest.main()
