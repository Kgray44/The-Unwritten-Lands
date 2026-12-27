"""Source-only wiring guard; does not execute Unreal or certify physics."""
import subprocess
import sys
import unittest
from pathlib import Path


class SourceBoundary(unittest.TestCase):
    def setUp(self):
        self.repo, self.sha = sys.argv[1:3]
        def show(path):
            return subprocess.check_output(["git", "-C", self.repo, "show", self.sha + ":" + path], text=True)
        self.cpp = show("Source/UnwrittenLands/Quartermaster/NaturalTwigNativeOwner.cpp")
        self.h = show("Source/UnwrittenLands/Quartermaster/NaturalTwigNativeOwner.h")

    def test_dormant(self):
        matches = subprocess.check_output(
            ["git", "-C", self.repo, "grep", "-l", "FNaturalTwigNativeOwner", self.sha, "--", "Source/"], text=True
        ).splitlines()
        self.assertEqual({line.split(":", 1)[1] for line in matches}, {
            "Source/UnwrittenLands/Quartermaster/NaturalTwigNativeOwner.cpp",
            "Source/UnwrittenLands/Quartermaster/NaturalTwigNativeOwner.h",
        })
        self.assertIn("NM_Standalone", self.cpp)
        self.assertNotIn("FParse::Param", self.cpp)
        self.assertNotIn("LoadObject", self.cpp)

    def test_registration_and_trace(self):
        register = self.cpp.split("FNaturalTwigNativeOwner::Register(", 1)[1].split("FNaturalTwigNativeOwner::Unregister", 1)[0]
        self.assertLess(register.index("ReadNaturalTwigMaterial"), register.index("NewObject<UStaticMeshComponent>"))
        self.assertLess(register.index("ReadWorldGatherSource"), register.index("NewObject<UStaticMeshComponent>"))
        self.assertIn("ECollisionEnabled::QueryOnly", register)
        self.assertIn("SetCollisionResponseToAllChannels(ECR_Ignore)", register)
        self.assertIn("SetCanEverAffectNavigation(false)", register)
        use = self.cpp.split("FNaturalTwigNativeOwner::TryPrepare(", 1)[1].split("FNaturalTwigNativeOwner::PublishRetirement", 1)[0]
        self.assertLess(use.index("GazeInteraction::Centre"), use.index("Resolve(S.Geometry"))
        self.assertLess(use.index("FromPawn.GetComponent()"), use.index("Resolve(S.Geometry"))
        self.assertLess(use.index("AgainPawn.GetComponent()"), use.index("PrepareNaturalTwigPickup"))
        self.assertNotIn("Destroy(", use)
        self.assertNotIn("CommitWorldGather(", use)

    def test_retire_after_authority_and_exact_receipt(self):
        retire = self.cpp.split("FNaturalTwigNativeOwner::PublishRetirement(", 1)[1]
        self.assertLess(retire.index("VerifyAggregateCommit(P)"), retire.index("ReadWorldGatherCommittedEvidence"))
        self.assertLess(retire.index("ReadWorldGatherCommittedEvidence"), retire.index("Destroy(E)"))
        for fact in ("V.DomainSourceRetired", "V.History.NaturalSource", "V.DryMilligrams", "V.WaterMilligrams", "V.ConditionPpm"):
            self.assertIn(fact, retire)


if __name__ == "__main__":
    unittest.main(argv=[sys.argv[0]], verbosity=2)
