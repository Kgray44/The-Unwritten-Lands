from pathlib import Path
import tempfile, unittest
import numpy as np
from HanamiWalkEvidence import inspect_primary
class PrimaryDepth(unittest.TestCase):
 def setUp(self):
  self.tmp=tempfile.TemporaryDirectory()
  self.path=Path(self.tmp.name)/"actual.r32"
  self.row=dict(main="1",lit="1",device_r32="1",size="1280,720",render_frame="20",id="1",station="0",view="4",eye="1,2,3",direction="1,0,0",fov="90",z="0,0,0.1,0")
  self.shot=dict(eye_cm="1,2,3",aim="0,0,0",fov="90")
 def tearDown(self):self.tmp.cleanup()
 def test_valid_nonuniform(self):
  np.linspace(.001,.9,1280*720,dtype='<f4').tofile(self.path)
  self.assertEqual(inspect_primary(self.path,self.row,self.shot)['source'],'primary_lit_scene_depth_r32')
 def test_uniform_rejected(self):
  np.full(1280*720,.5,dtype='<f4').tofile(self.path)
  with self.assertRaisesRegex(ValueError,'nonuniform'):inspect_primary(self.path,self.row,self.shot)
 def test_clear_rejected(self):
  np.zeros(1280*720,dtype='<f4').tofile(self.path)
  with self.assertRaisesRegex(ValueError,'non-clear'):inspect_primary(self.path,self.row,self.shot)
 def test_invalid_camera_rejected(self):
  np.linspace(.001,.9,1280*720,dtype='<f4').tofile(self.path)
  self.row['eye']='10,2,3'
  with self.assertRaisesRegex(ValueError,'camera match'):inspect_primary(self.path,self.row,self.shot)
 def test_truncated_rejected(self):
  self.path.write_bytes(b'1234')
  with self.assertRaisesRegex(ValueError,'bytes'):inspect_primary(self.path,self.row,self.shot)
if __name__=='__main__':unittest.main()
