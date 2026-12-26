"""Timing attribution may not alter native asset/physical ownership or ordinary paths."""
from pathlib import Path
import unittest
class NativeSeatAttribution(unittest.TestCase):
    def test_exact_readonly_brackets(self):
        text=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio/ForestArtNative.cpp").read_text()
        function=text.split("bool BuildTile(AActor& Owner",1)[1].split("bool ReadNearestSeat",1)[0]
        self.assertIn("HanamiPreview02RichMapComposite()&&FApp::IsUnattended()",function)
        self.assertIn("Keys.Sort();\n    NativeSeatTiming.InitialSeatDone();",function)
        self.assertIn("NativeSeatTiming.AddInstancesBegin();const auto Ids=Batch->AddInstances(Poses,Anim,true,false);NativeSeatTiming.RegistrationBegin();Batch->RegisterComponent();NativeSeatTiming.ReadbackStarted();",function)
        self.assertIn("NativeSeatTiming.AddInstancesBegin();Batch->AddInstances(Poses,false,false,false);NativeSeatTiming.RegistrationBegin();Batch->RegisterComponent();NativeSeatTiming.ReadbackStarted();",function)
        self.assertLess(function.index("NativeSeatTiming.GroupsDone()"),function.index("Studio placement total mismatch"))
        self.assertLess(function.index("Shade understory actual registered role totals differ"),function.index("NativeSeatTiming.Report("))
        helper=text.split("struct FStudioNativeSeatAttribution",1)[1].split("bool BuildTile",1)[0]
        for forbidden in ("SetCollision","SetVisibility","NewObject","RetireTile","AddInstanceComponent","Async(","Wait("):
            self.assertNotIn(forbidden,helper)
        self.assertIn("if(Total<12.)return;",helper)
        self.assertIn("atomic=1",helper)
        self.assertIn("if(Enabled)",helper)
if __name__=="__main__":unittest.main()
