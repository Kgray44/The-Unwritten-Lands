import hashlib,sys,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools"))
from StudioSourceClosure import ClosureError,include_targets,strip_comments,verify_external

class Tests(unittest.TestCase):
    def setUp(self):
        self.entries={n:("100644","blob","a"*40) for n in ("Source/Foo.cpp","Tests/A.h","Tests/B.inl","Source/Local.h")}
    def test_external_relative_and_transitive(self):
        self.assertEqual(list(include_targets("Source/Foo.cpp",b'#include "../Tests/A.h"\n#include "Local.h"',self.entries)),["Tests/A.h","Source/Local.h"])
        self.assertEqual(list(include_targets("Tests/A.h",b'#include "B.inl"',self.entries)),["Tests/B.inl"])
    def test_missing_or_nonregular_external_fails(self):
        for name,data in (("Source/Foo.cpp",b'#include "../Tests/Missing.h"'),("Tests/A.h",b'#include "../Tests/Missing.h"'),("Source/Foo.cpp",b'#include "../../escape.h"')):
            with self.assertRaises(ClosureError):list(include_targets(name,data,self.entries))
        self.entries["Tests/A.h"]=("120000","blob","a"*40)
        with self.assertRaises(ClosureError):list(include_targets("Source/Foo.cpp",b'#include "../Tests/A.h"',self.entries))
    def test_comments_shader_generated_and_internal_orphan(self):
        data=b'/*\n#include "../Tests/Missing.h"\n*/\n#include "../Tests/A.h" // exact\n'
        self.assertEqual(list(include_targets("Source/Foo.cpp",data,self.entries)),["Tests/A.h"])
        self.assertEqual(list(include_targets("Shaders/Canopy.usf",b'#include "/Engine/Private/Common.ush"',self.entries)),[])
        self.assertEqual(list(include_targets("Source/UnwrittenLands/RunningBuild.h",b'#include "../../Intermediate/GenesisBuild.h"',self.entries)),[])
        self.assertEqual(list(include_targets("Source/Homestead/Orphan.inl",b'#include "../Engineering/Old.h"',self.entries)),[])
    def test_repo_root_tests_path(self):
        self.assertEqual(list(include_targets("Source/Foo.cpp",b'#include "Tests/A.h"',self.entries)),["Tests/A.h"])

if __name__=="__main__":unittest.main()
