import unittest
from GraphWirePlan import plan_rewires,normalized
class GraphWireTests(unittest.TestCase):
    def test_lost_function_pins_and_output_channels(self):
        original=[[],[],[('Normal',0,'RGB'),('BaseColor',0,'RGB'),('AO',0,'A'),('Roughness',1,'R')]]
        damaged=[[],[],[('Roughness',None,''),('AO',0,'R'),('Normal',None,''),('BaseColor',None,'')]]
        self.assertEqual(plan_rewires(original,damaged),[(2,'Normal',0,'RGB'),(2,'BaseColor',0,'RGB'),(2,'AO',0,'A'),(2,'Roughness',1,'R')])
    def test_reordered_identical_pins(self):
        self.assertEqual(plan_rewires([[],[('A',0,'R'),('B',None,'')]],[[],[('B',None,''),('A',0,'R')]]),[])
    def test_disconnect_unexpected_wire(self):
        self.assertEqual(plan_rewires([[],[('Normal',None,'')]],[[],[('Normal',0,'RGB')]]),[(1,'Normal',None,'')])
    def test_duplicate_or_missing_pin_fails(self):
        with self.assertRaises(ValueError):plan_rewires([[('A',None,''),('A',0,'')]],[[('A',None,'')]])
        with self.assertRaises(ValueError):plan_rewires([[('A',None,'')]],[[('B',None,'')]])
    def test_changed_node_count_fails(self):
        with self.assertRaises(ValueError):plan_rewires([[],[]],[[]])
if __name__=='__main__':unittest.main()
