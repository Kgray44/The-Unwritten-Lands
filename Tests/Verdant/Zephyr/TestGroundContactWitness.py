"""Parser-only fixture coverage for natural target qualification."""
import contextlib
import io
import unittest
import GroundContactWitness as W

leaf={"code":"401","index":"7","mesh":"/Game/StockLeaf","speed":"430","landing":"0","distance":"8","lift":"4","broken":"0","pieces":"1","active":"1","resting":"0","rooted":"0","wet":"0","rain":"0"}
twig={**leaf,"code":"407","index":"9","mesh":"/Game/StockTwig","broken":"1","pieces":"2"}
fern={**leaf,"code":"503","index":"2","mesh":"/Game/Foundry/Scans/Fern/stock","distance":"0","lift":"0","rooted":"1"}
sole={"speed":"430","landing":"0","soil":".5","depth":"0","wet":"0","rain":"0","dust":".12","spray":"1"}
aim=lambda row:{**{k:row[k] for k in ("code","index","mesh")},"natural":"1","synthetic_contact":"0","survey_start":"1"}
dry={"SOLE":[sole],"MOVE":[leaf,twig,fern],"SETTLE":[{"displacement":"8","broken":"1"}],
     "SNAP_SOUND":[{"clip":"3","gain":".4"}],"ROOT_RECOVER":[{"peak_bend_rad":".25","heel_error_cm":"0","end_bend_rad":"0"}],
     "AIM":[aim(leaf),aim(twig)],"INVENTORY":[{"codes":"1023","leaves":"15366","stock_twigs":"1105"}]}
wet={"SOLE":[{**sole,"wet":".8","rain":".6","dust":"0"}],"INVENTORY":dry["INVENTORY"]}

class TargetWitness(unittest.TestCase):
    def test_missing_retired_inventory_rejected(self):
        with self.assertRaises(AssertionError): W.validate({**dry,"INVENTORY":[]},wet,True)
        with self.assertRaises(AssertionError): W.validate({**dry,"INVENTORY":[{"codes":"0","leaves":"0","stock_twigs":"0"}]},wet,True)
    def test_matched_only(self):
        with contextlib.redirect_stdout(io.StringIO()): W.validate(dry,wet,True)
        for a in ([aim(leaf),{**aim(twig),"index":"19"}],
                  [aim(leaf),{**aim(twig),"synthetic_contact":"1"}],
                  [aim(leaf)]):
            with self.assertRaises(AssertionError):W.validate({**dry,"AIM":a},wet,True)

if __name__=="__main__":unittest.main()
