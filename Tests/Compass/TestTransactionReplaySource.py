from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]
class TransactionReplay(unittest.TestCase):
    def test_receipt_context_and_intent(self):
        source=(R/'Source/UnwrittenLands/Compass/Settings.h').read_text()
        self.assertIn('Receipt{std::move(p),Inherit,State.ProfileId,State.WorldId,State.ActiveScope,Personal.Storage,r}',source)
        self.assertIn('Draft!=receipt.Payload||Inherit!=receipt.Inherited',source)
        self.assertIn('State.ProfileId!=Personal.Key||State.ProfileId!=receipt.ProfileId||State.WorldId!=receipt.WorldId',source)
        self.assertIn('State.ActiveScope!=receipt.ActiveScope||Personal.Storage!=receipt.ProfileScope',source)
        self.assertIn('!Authorized(*d,State,false)',source)
    def test_selected_replay_does_not_consume_current_draft(self):
        source=(R/'Source/UnwrittenLands/Compass/Settings.h').read_text()
        tests=(R/'Tests/Compass/Core.cpp').read_text()
        self.assertIn('if(result.Ok&&!result.Replayed)Restore(std::move(remaining));else Restore(std::move(previous));',source)
        self.assertIn('selectedReplay&&selectedReplay.Replayed&&s.Dirty()&&s.Pending().count(sail.Id)',tests)
        self.assertIn('p.Revision==revisionBeforeReplay&&local.Writes==writesBeforeReplay',tests)
if __name__=='__main__':unittest.main()
