import unittest
try:
    import numpy as np
    if __package__:
        from .WaterPattern import direction
    else:
        from WaterPattern import direction
except ModuleNotFoundError as exc:
    if exc.name not in ("numpy","PIL"):
        raise
    raise unittest.SkipTest("Requires optional numpy and Pillow") from exc


class DirectionTests(unittest.TestCase):
    def test_parallel_even_with_brightness_shift(self):
        x,y=np.indices((96,96))
        for field in (x, y, 4.*x-3.*y+72.):
            self.assertAlmostEqual(direction(field,4),1.)

    def test_balanced_crossing(self):
        x,y=np.indices((96,96))
        grid=(x-47.5)**2+(y-47.5)**2
        self.assertAlmostEqual(direction(grid,4),0.)

    def test_flat_or_undersampled(self):
        field=np.ones((32,48))
        self.assertIsNone(direction(field,2))
        for step in (0,20):
            with self.assertRaises(ValueError):
                direction(field,step)
