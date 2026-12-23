import unittest
from DStorageProfile import estimates,runtime_allowed,force_local,GIB
class StorageProfileTests(unittest.TestCase):
    def test_estimates(self):
        self.assertEqual(estimates(False),(100*GIB,120*GIB))
        self.assertEqual(estimates(True),(16*GIB,120*GIB))
    def test_monitored_debit(self):
        self.assertTrue(runtime_allowed(123*GIB,600*GIB,124*GIB))
        self.assertFalse(runtime_allowed(107*GIB,600*GIB,124*GIB))
        self.assertFalse(runtime_allowed(38*GIB,600*GIB,40*GIB))
    def test_local_build(self):
        a=force_local(["Build.bat","UnwrittenLands","Win64","Development"])
        self.assertIn("-NoUBA",a);self.assertIn("-NoEngineChanges",a)
        self.assertIn("-NoUBA",force_local(["RunUAT.bat","-UbtArgs=-MaxParallelActions=2"])[1])
if __name__=="__main__":unittest.main()
