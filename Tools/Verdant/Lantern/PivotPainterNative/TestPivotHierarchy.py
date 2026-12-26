import struct,unittest
from PivotHierarchy import decode_parent,validate
class HierarchyTests(unittest.TestCase):
    def test_native_half_encoding(self):
        f=lambda n:struct.unpack("<e",struct.pack("<H",1024+n))[0]
        self.assertEqual(decode_parent(f(4),9),4)
        self.assertEqual(decode_parent(f(4),4),0)
        with self.assertRaises(ValueError):decode_parent(float("nan"),1)
    def test_exact_source_roles_and_max_influences(self):
        p={0:-1,1:0,2:1,3:2,4:2}
        self.assertEqual(validate(p,[(0,1),(2,3,4),(4,4)]),{"trunk":1,"branch":1,"leaf":2})
        for invalid in ((0,1,2,3),(9,),()):
            with self.assertRaises(ValueError):validate(p,[invalid])
    def test_safety_rejects_missing_cycle_or_converter_order(self):
        for p in ({0:-1,1:0,2:9,3:2},{0:-1,1:2,2:1,3:2},{0:-1,5:0,2:5,3:2,4:3}):
            with self.assertRaises(ValueError):validate(p,[(0,)])
if __name__=="__main__":unittest.main()
