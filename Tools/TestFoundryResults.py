"""Adversarial terminal protocol tests, no native launch."""
import unittest
from FoundryResults import outcomes

BEGIN="FOUNDRY_BEGIN pid=12 index=0 case=Material world=1 clean=1"
RESULT="FOUNDRY_RESULT pid=12 index=0 case=Material phase=Write outcome=pass seconds=0.03 detail=observed"
END="FOUNDRY_END pid=12 count=1"
EXIT="LogExit: Exiting."
VALID=[BEGIN,RESULT,END,EXIT]

class TerminalContract(unittest.TestCase):
    def outcome(self,lines,pid=12,cases=("Material",),phase="Write",code=0):
        return outcomes("\n".join(lines),pid,cases,phase,code)
    def test_positive_actual_prefix_or_bare(self):
        self.assertEqual(self.outcome(VALID)["Material"]["outcome"],"pass")
        pre="[2026.12.27-00.22.02:407][  1]"
        self.assertEqual(self.outcome([pre+"LogTemp: Display: "+x for x in VALID[:3]]+[pre+EXIT])["Material"]["outcome"],"pass")
    def test_malformed_terminal_order_count_pid_and_duplicate(self):
        variants=[
            [EXIT,BEGIN,RESULT,END],[BEGIN,EXIT,RESULT,END],[BEGIN,RESULT,EXIT,END],
            [END,BEGIN,RESULT,EXIT],[BEGIN,END,RESULT,EXIT],
            [BEGIN,RESULT,END,END,EXIT],VALID+[END],VALID+[EXIT],
            [BEGIN,RESULT,END+"0",EXIT],[BEGIN,RESULT,END.replace("count=1","count=01"),EXIT],
            [BEGIN,RESULT,END.replace("pid=12","pid=13"),EXIT],
            [BEGIN,RESULT,END+" junk",EXIT],[BEGIN,RESULT,END,"LogExit: Exiting.unrelated"],
            [BEGIN,RESULT,END,"junk "+EXIT],[BEGIN,RESULT,END,EXIT+" garbage"],
            [BEGIN,RESULT,END+" "+EXIT,EXIT],VALID+["FOUNDRY_END"],VALID+["FOUNDRY_RESULT"],
            [BEGIN,RESULT.replace("detail=observed","detail=observed "+END),END,EXIT],
            VALID+["FOUNDRY_ABORT invalid session"],VALID+["Fatal error"],VALID+["Ensure condition failed: late"],
            [BEGIN,RESULT,END], [BEGIN,RESULT,EXIT],
        ]
        for lines in variants:
            with self.subTest(lines=lines):
                self.assertEqual(self.outcome(lines)["Material"]["outcome"],"fail")
    def test_case_identity_malformed_order_and_invalid_duration(self):
        for lines in (
            [RESULT,BEGIN,END,EXIT],[BEGIN,BEGIN,RESULT,END,EXIT],[BEGIN,RESULT,RESULT,END,EXIT],
            [BEGIN.replace("clean=1","clean=0"),RESULT,END,EXIT],
            [BEGIN.replace("world=1","world=0"),RESULT,END,EXIT],
            [BEGIN.replace("world=1","world="+"9"*5000),RESULT,END,EXIT],
            [BEGIN,RESULT.replace("phase=Write","phase=Read"),END,EXIT],
            [BEGIN,RESULT.replace("0.03","9"*400+".0"),END,EXIT],
            [BEGIN,RESULT.replace("observed","   "),END,EXIT],
            [BEGIN,"unrelated "+RESULT,END,EXIT],
        ):
            with self.subTest(lines=lines):
                self.assertEqual(self.outcome(lines)["Material"]["outcome"],"fail")
        self.assertEqual(self.outcome(VALID,cases=("Material","Material"))["Material"]["outcome"],"fail")
    def test_interruption_never_pass_and_scoped_ensure_preserves_peer(self):
        self.assertEqual(self.outcome(VALID,code=75)["Material"]["outcome"],"interrupted")
        self.assertEqual(self.outcome(VALID,pid=None,code=75)["Material"]["outcome"],"blocked")
        begin2=BEGIN.replace("index=0","index=1").replace("Material","Quartermaster")
        result2=RESULT.replace("index=0","index=1").replace("Material","Quartermaster")
        rows=self.outcome([BEGIN,"Ensure condition failed: isolated",RESULT,begin2,result2,END.replace("count=1","count=2"),EXIT],cases=("Material","Quartermaster"))
        self.assertEqual(rows["Material"]["outcome"],"fail")
        self.assertEqual(rows["Quartermaster"]["outcome"],"pass")
if __name__=="__main__":unittest.main()
