"""Portable exact early source entry admission; no native process."""
import unittest
from LanternWindQualification import entry_route,entry_evidence

def good():
    lines=["LANTERN_VALIDATE PASS aspen_trial=1","LANTERN_ASPEN_TRIAL explicit=1 native_meshes=4",
           "LANTERN_ROUTE command=LanternTwin ok=1","VALLEY_GENESIS recipe=8 digest=845b1ddb nodes=2"]
    for form,species,variant,n in ((202,"European_Aspen","A",1000),(202,"European_Aspen","B",600),(302,"European_Aspen","C",550),
            (201,"European_Aspen","D",328),(202,"Norway_Spruce","A",254),(101,"Norway_Spruce","A",6190)):
        name=f"Tree_{species}_01_{variant}";path=f"/Game/Megaplant_Library/Tree_{species}/Tree_{species}_01/{name}.{name}"
        lines.append(f"LANTERN_DRAW form={form} mesh={path} count={n}")
        if form==202 and species=="Norway_Spruce":
            lines.append(f"LANTERN_ASPEN_GIANT_FALLBACK form=202 mesh={path} count={n} reason=authored_aspen_too_short")
    lines+=["WILDWOOD_YOUNG code=414 form=Nursery_SpruceSeedling total=3 class=1",
            "LANTERN_YOUNG_ADOPT code=414 carrier=/Game/UnwrittenLands/Nursery.Spruce source=/Game/BlackAlder/Geometry/SimpleWind/SM_BlackAlder_Seedling_01.SM_BlackAlder_Seedling_01 count=3 roots=0123456789abcdef visible=1 registered=1",
            "LANTERN_FINAL_READINESS PASS frames=1 wall=0.1 young_pairs=1 young_count=3"]
    lines+=[f"LANTERN_ROUTE command={command} ok=1" for command in ("LanternResume","LanternSiteSpawn","LanternOpen","LanternReturn","LanternLeave")]
    return "\n".join(lines)

class EarlyTrialEntry(unittest.TestCase):
    def test_early_route_is_small_and_actual_menu_return(self):
        self.assertEqual(len(entry_route().split(",")),7)
        self.assertEqual(entry_evidence(good())["tree_draws"],8922)
    def test_button_click_without_actual_world_not_success(self):
        with self.assertRaisesRegex(AssertionError,"No safe landing"):
            entry_evidence("LANTERN_ROUTE command=LanternTwin ok=1\nGENESIS_NOTICE No safe landing in Wildwood. Staying here.")
        for changed in (good().replace("aspen_trial=1","aspen_trial=0"),good().replace("LANTERN_FINAL_READINESS PASS","LANTERN_FINAL_READINESS BLOCKED"),good().replace("count=254","count=253"),good().replace("LanternLeave ok=1","LanternLeave ok=0")):
            with self.assertRaises(AssertionError):entry_evidence(changed)
if __name__=="__main__":unittest.main()
