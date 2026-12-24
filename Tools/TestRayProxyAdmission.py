import unittest,tempfile
from pathlib import Path
import RayProxyAdmission as R
class RayProxyTest(unittest.TestCase):
    def test_missing_or_wrong_receipt_rejected(self):
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaises(RuntimeError):R.inspect(Path(tmp),[],"wrong")
            with self.assertRaises(FileNotFoundError):R.inspect(Path(tmp),[],R.BASE)
    def test_no_opt_in_leaves_base_rows_untouched(self):
        rows=[{"package":"Content/Foundry/A.uasset"}]
        self.assertIs(R.augment(Path("."),rows,R.BASE,None),rows)
