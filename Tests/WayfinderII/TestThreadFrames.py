import contextlib
import io
import unittest

from ThreadFrames import lines, probes, threads, paired_probes


class ThreadChecks(unittest.TestCase):
    def test_streaks(self):
        import numpy as np
        generator = np.random.default_rng(165)
        tilted = generator.normal(135., 24., (6, 156))
        stripes = np.stack([tilted[:, j//5:j//5+120] for j in range(112)], axis=1)
        box = (0,0,120,112)
        for frames, limit in ((stripes, .9), (generator.normal(135.,24.,stripes.shape),.45)):
            r,s,_,_,_ = lines(np.repeat(frames[:,:,:,None],3,axis=-1),box)
            if limit == .9:
                self.assertGreater(min(r,s),limit)
            else:
                self.assertLess(max(r,s),limit)

    def test_section(self):
        data = ''.join(f'PROVINCE_THREADS seed={s} thin=352 dense=436 changed=1558\n'
                       for s in [232,204,17437])
        threads(data)
        for key in ['changed=1558','dense=436','thin=352','seed=232']:
            for value in ['0','2600']:
                with self.assertRaises(AssertionError):
                    threads(data.replace(key,key.split('=')[0]+'='+value,1))

    def test_registered(self):
        pose = 'X=513621.319 Y=1731.514 Z=3177.012 rotation=P=-6.000000 Y=-26.573196 R=-0.000000 fov=83.00'
        data = ''.join(f'PROVINCE_LIP tick={t} x={x} y={y} time={t/24:.5f} veil=1550.456 '
                       f'row=8.5 alpha=237.125 water=-1.000 rock=1750.232 position={pose}\n'
                       for t in [4,13,18] for y in [66,73,81] for x in [206,217,228])
        with contextlib.redirect_stdout(io.StringIO()):
            paired_probes(data,data.replace("veil=1550.456","veil=1551.006"),pose)
            with self.assertRaises(AssertionError):
                paired_probes("",data,pose)
            with self.assertRaises(AssertionError):
                paired_probes(data,data.replace("rock=1750.232","rock=1750.201",1),pose)
            for old, new in [('x=217','x=228'), ('83.00','91.00'), ('veil=1550.456','veil=-1'),
                             ('row=8.5','row=25'), ('tick=18','tick=13'), ('alpha=237.125','alpha=256'),
                             ('rock=1750.232','rock=nan'), ('time=0.54167','time=0.64167')]:
                with self.assertRaises(AssertionError):
                    probes(data.replace(old,new),pose)


if __name__ == '__main__':
    unittest.main()
