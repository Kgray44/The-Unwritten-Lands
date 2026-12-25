import unittest
from BiomeMapSVG import render


class MapTest(unittest.TestCase):
    def rows(self):
        return [{"x_m":str(x), "y_m":str(y), "status": "water" if x==0 else "dry", "region9":".5"} for x in (-8,0) for y in (-8,0)]

    def test_readback(self):
        out=render(self.rows(),"region9")
        self.assertIn("Actual biome proposal: region9",out)
        self.assertEqual(out.count('fill="#4d85a0"'),2)
        self.assertIn("X -8 to 0m",out)

    def test_invalid(self):
        for rows,field in [(self.rows()[:-1],"region9"),(self.rows()+self.rows()[:1],"region9"),(self.rows(),"unknown")]:
            with self.assertRaises(ValueError):
                render(rows,field)
        rows=self.rows();rows[0]["region9"]="nan"
        with self.assertRaises(ValueError):
            render(rows,"region9")


if __name__=="__main__":
    unittest.main()
