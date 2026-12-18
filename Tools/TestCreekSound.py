"""Signal checks only. The editor and package must still play the imported assets."""
import unittest
import numpy as np
if __package__:
    from .CreekSound import water, RATE
else:
    from CreekSound import water, RATE


class CreekSound(unittest.TestCase):
    def test_distinct_mono_sources(self):
        bands = []
        for fast, seconds in ((False,17),(True,13)):
            audio = water(fast)
            self.assertEqual(audio.shape,(RATE*seconds,))
            self.assertTrue(np.isfinite(audio).all())
            pcm = audio * (.58/np.max(np.abs(audio)))
            self.assertTrue(.13 < pcm.std() < .20)
            self.assertLess(abs(pcm.mean()),.005)
            # A cyclic join must be within the natural range of the signal.
            self.assertLess(abs(pcm[0]-pcm[-1]),np.quantile(abs(np.diff(pcm)),.999))
            power = np.abs(np.fft.rfft(pcm))**2
            hz = np.fft.rfftfreq(len(pcm),1/RATE)
            bands.append([power[hz<490].sum()/power.sum(),power[hz>=2600].sum()/power.sum()])
        # White water has more low rumble and broad hiss. Avoid identical
        # material at a different playback speed or a big loudness jump.
        self.assertGreater(bands[1][0],1.5*bands[0][0])
        self.assertGreater(bands[1][1],1.1*bands[0][1])
