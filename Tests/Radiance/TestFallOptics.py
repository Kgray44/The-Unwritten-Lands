"""Portable ray checks. Supply --content path/to/Content to verify the UE 5.9 pins."""
from hashlib import sha256
import math
from pathlib import Path
import struct
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools/Radiance"))
import AuthorFall as author
import FallOptics as optics

ROOT = None
Z = (0., 0., 1.)


class Fall(unittest.TestCase):
    def test_author_opt_in(self):
        args = ("-unattended -NoSourceControl -RenderOffscreen -run=pythonscript "
                "-AllowCommandletRendering -RadianceFallOutput=" + author.OUTPUT + author.MASTER)
        author.check_args(args)
        for change in ("-unattended", "-NoSourceControl", "-RenderOffscreen", "-AllowCommandletRendering",
                       "M_FallSurface", "-RadianceFallOutput="):
            with self.assertRaises(ValueError):
                author.check_args(args.replace(change, ""))
        for change in ("-game", "-server", "-nullrhi", "-RadianceFallNormal", "-RadianceFallOutput=x"):
            with self.assertRaises(ValueError):
                author.check_args(args + " " + change)
        with self.assertRaises(InterruptedError):
            author.check_files(Path("."), (), __file__)

    def test_reject_unknown_or_occupied(self):
        with patch.object(Path, "stat") as stat:
            stat.return_value.st_size = 123
            with patch.object(Path, "read_bytes", return_value=b"changed"):
                with self.assertRaises(ValueError):
                    author.check_files(Path("."), (), None)
            with patch.object(author, "PINS", {}):
                for name in (author.INSTANCE, author.MASTER):
                    with self.assertRaises(FileExistsError):
                        author.check_files(Path("."), [name], None)

    def test_identity_pool_and_fresnel(self):
        for x in (-.5, -.01, 0., .2):
            for y in (-.4, .1, 0., .25):
                micro = optics.unit((x, y, 1.))
                self.assertLess(math.dist(optics.transport(Z, micro), micro), 1e-14)
        self.assertAlmostEqual(optics.reflectance(1.), ((1.-1.333)/(1.+1.333))**2)
        self.assertAlmostEqual(optics.reflectance(0.), 1.)
        self.assertAlmostEqual(optics.reflectance(math.sin(math.radians(6))), .5253, places=4)
        with self.assertRaises(ValueError):
            optics.reflectance(-.3)
        with self.assertRaises(ValueError):
            optics.transport((0., 1., 0.), Z)

    def test_survey_frame(self):
        # Hold out grade, azimuth, view, ripple and run. Include the near vertical X tangent.
        for drop in optics.HEADS.values():
            for run in (.2, 2., 8., 12.):
                for az in (0., 45., 90., 173., 270., 315.):
                    n, ray = optics.rays(drop/run, az, -47., -9.)
                    tx, ty, tz = (optics.transport(n, basis) for basis in ((1.,0.,0.), (0.,1.,0.), Z))
                    self.assertLess(math.dist(n, tz), 1e-14)
                    self.assertAlmostEqual(optics.dot(tx, ty), 0.)
                    self.assertAlmostEqual(optics.dot(tx, tz), 0.)
                    self.assertAlmostEqual(optics.dot(ty, tz), 0.)
                    self.assertGreater(tx[0], 0.)
                    self.assertGreater(ty[1], 0.)
                    self.assertLess(optics.dot(ray, n), 0.)
                    ideal = optics.reflect(ray, n)
                    m = optics.unit((.135, -.065, 1.))
                    actual = optics.transport(n, m)
                    self.assertAlmostEqual(optics.angle(actual, n), optics.angle(m, Z))
                    error = optics.angle(ideal, optics.reflect(ray, actual))
                    self.assertLessEqual(error, 2*optics.angle(m, Z) + 1e-8)
                    self.assertLess(error, optics.angle(ideal, optics.reflect(ray, m)))

    def test_shallow_exceptions_visible(self):
        old, new, worse, behind = optics.compare()
        self.assertEqual((len(old), len(new)), (960, 960))
        self.assertEqual(worse, {.251: 29})
        self.assertEqual(behind, [115, 0])

    def test_original_assets(self):
        if ROOT is None:
            self.skipTest("optional original content check")
        author.check_files(ROOT, (), None)
        env = ROOT / "UnwrittenLands/Environment"
        master = (env / "M_RiverSurf.uasset").read_bytes()
        self.assertEqual(master.count(author.NORMAL.encode()), 1)
        # Offsets below apply ONLY to these exact SHA-256s. UE 5.9 tagged properties,
        # FName indices, no optional metadata, negative one-based import references.
        def tag(data, pos, name, kind, size):
            self.assertEqual(struct.unpack_from("<6IB", data, pos), (name, 0, kind, 0, 0, size, 0))
        tag(master, 21488, 25, 22, 0)  # bTangentSpaceNormal BoolProperty, BoolTrue flag clear
        def linked(data, table, pos, name, kind, ref, target):
            tag(data, pos, name, kind, 4)
            self.assertEqual(struct.unpack_from("<i", data, pos+25)[0], -ref)
            self.assertEqual(struct.unpack_from("<ii", data, table+(ref-1)*40+20), (target, 0))
        linked((env / "MI_RiverSurf.uasset").read_bytes(), 1925, 7833, 33, 27, 3, 47)
        level = (ROOT / "UnwrittenLands/Worlds/Maps/L_Windward.umap").read_bytes()
        self.assertEqual(sha256(level).hexdigest(),
                         "4442a858241c9609b09773bebe0507596ff7228f97864baf53aed55921d98792")
        linked(level, 6691, 27435, 95, 94, 54, 197)  # OceanMaterial -> MI_RiverSurf
        linked(level, 6691, 27522, 119, 94, 49, 191)  # SprayMaterial -> M_Spindrift
        linked(level, 6691, 27406, 128, 94, 52, 195)  # TerrainMaterial -> MI_Afterwash


if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "--content":
        ROOT = Path(sys.argv[2])
        del sys.argv[1:3]
    unittest.main()
