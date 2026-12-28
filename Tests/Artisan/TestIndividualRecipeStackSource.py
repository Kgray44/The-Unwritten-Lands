"""Source contract only. Actual compiled recipe, stack reserve and receipt behavior are separate."""
from pathlib import Path
import unittest
root = Path(__file__).resolve().parents[2] / "Source/UnwrittenLands/Artisan"
class RecipeStackSource(unittest.TestCase):
    def test_planner_builds_once_and_refusal_resets(self):
        text=(root/"IndividualRecipe.h").read_text(encoding="utf8")
        self.assertIn("auto Result=std::make_unique<IndividualRecipePlan>();",text)
        self.assertIn("const auto Build=[&]()->PackResult",text)
        self.assertIn("if(Status!=PackResult::Ready)Result=std::make_unique<IndividualRecipePlan>();",text)
        self.assertIn("Result->Status=Status;",text)
        self.assertEqual(text.count("return *Result;"),1)
        for guard in ("!A.RecipeApproved||!A.ToolReady||!A.LocalSupported||!A.OutputFresh||!A.HistoryFresh",
                      "ConsumeMembers(*Input.Stack,Input.Selection,true)",
                      "TraceOrigins(H,Archive,true).Status!=HistoryStatus::Complete",
                      "Inputs[K].Stack->Id==Input.Stack->Id"):
            self.assertIn(guard,text)
    def test_receipt_is_fresh_and_revalidated(self):
        text=(root/"IndividualRecipeReceipt.h").read_text(encoding="utf8")
        for guard in ("!OwnerAuthorized||Plan.Status!=PackResult::Ready",
                      "Outcome.Remaining!=Plan.Remaining[I]",
                      "return ValidIndividualRecipeReceipt(R);",
                      "if(!Build())Result=std::make_unique<IndividualRecipeReceipt>();",
                      "return *Result;"):
            self.assertIn(guard,text)
if __name__=="__main__":unittest.main()
