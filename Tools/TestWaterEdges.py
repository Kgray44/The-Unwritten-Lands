"""Control pixels stay fixed when the bright feature moves."""
import unittest
import numpy as np
from WaterEdges import lace_change


class Lace(unittest.TestCase):
    def test_fixed_mask(self):
        a=np.array([[[180,199,190],[60,60,60]]],dtype=np.float32)
        b=np.array([[[170,160,170],[180,199,190]]],dtype=np.float32)
        control={("side",k):({"yaw":17},a) for k in range(3)}
        change={("side",k):({"yaw":17},b) for k in range(3)}
        result=lace_change(change,control)
        self.assertEqual((result["control_pixels"],result["retained"]),(3,0))
        self.assertEqual(result["shift_rgb"],[-10.,-39.,-20.])
        self.assertEqual(lace_change(control,control)["absolute_mae"],0.)
        change["side",0]=({"yaw":18},b)
        with self.assertRaises(ValueError):
            lace_change(change,control)
        with self.assertRaises(ValueError):
            lace_change({},control)


if __name__=="__main__":
    unittest.main()
