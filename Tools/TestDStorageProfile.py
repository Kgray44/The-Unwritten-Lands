import unittest
from DStorageProfile import estimates,runtime_allowed,force_local,studio_command_operation,verified_stage,STUDIO_CACHED_COMPILE,STUDIO_RENDER,STUDIO_PORTABLE,STUDIO_AUTHOR_GRAPH,PACKAGE,GIB
class StorageProfileTests(unittest.TestCase):
    def test_estimates(self):
        self.assertEqual(estimates(False),(100*GIB,120*GIB))
        self.assertEqual(estimates(True),(16*GIB,120*GIB))
    def test_named_stage_reservations_not_packaging_override(self):
        self.assertEqual(estimates(True,STUDIO_CACHED_COMPILE),(16*GIB,32*GIB))
        self.assertEqual(estimates(True,STUDIO_RENDER),(16*GIB,16*GIB))
        self.assertEqual(estimates(True,STUDIO_PORTABLE),(16*GIB,4*GIB))
        self.assertEqual(estimates(True,STUDIO_AUTHOR_GRAPH),(16*GIB,16*GIB))
        self.assertEqual(estimates(True,PACKAGE),(16*GIB,120*GIB))
        for invalid in ("custom","unlimited",0,1):
            with self.assertRaises(ValueError):estimates(True,invalid)
        with self.assertRaises(ValueError):estimates(False,STUDIO_PORTABLE)
        for args in (["RunUAT.bat","BuildCookRun"],["Build.bat"],["UnrealEditor.exe","-game"],["UnrealEditor-Cmd.exe","-run=pythonscript"],["python.exe","script.py"]):
            self.assertEqual(studio_command_operation(args),PACKAGE)
            with self.assertRaises(ValueError):verified_stage(args,STUDIO_RENDER)
        with self.assertRaises(ValueError):verified_stage(["python.exe"],STUDIO_PORTABLE)
    def test_monitored_debit(self):
        self.assertTrue(runtime_allowed(123*GIB,600*GIB,124*GIB))
        self.assertFalse(runtime_allowed(107*GIB,600*GIB,124*GIB))
        self.assertFalse(runtime_allowed(38*GIB,600*GIB,40*GIB))
    def test_local_build(self):
        a=force_local(["Build.bat","UnwrittenLands","Win64","Development"])
        self.assertIn("-NoUBA",a);self.assertIn("-NoEngineChanges",a)
        self.assertIn("-NoUBA",force_local(["RunUAT.bat","-UbtArgs=-MaxParallelActions=2"])[1])
if __name__=="__main__":unittest.main()
