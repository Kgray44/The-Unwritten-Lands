"""Offline source checks and synthetic topology replay for NodePatch."""
import unittest

if __package__:
    from . import NodePatch as patch
else:
    import NodePatch as patch


def walk(patches, d, optimized):
    """Compare first owner, vertex/face interleaving and every possible stitch ID."""
    scratch = [None] * ((d + 1) ** 2)
    trace, index = [], {}
    lookups = created = 0

    def node(u, v, shared=True):
        nonlocal lookups, created
        key = u, v
        if shared:
            lookups += 1
            if key in index:
                return index[key]
            index[key] = created
        trace.append(("vertex", key, x, y))
        created += 1
        return created - 1

    for x, y in patches:
        for j in range(d):
            for i in range(d):
                u, v = x * d + i, y * d + j
                if optimized:
                    a = j * (d + 1) + i
                    b, c, e = a + 1, a + d + 1, a + d + 2
                    if not i and not j:
                        scratch[a] = node(u, v)
                    if not j:
                        scratch[b] = node(u + 1, v)
                    if not i:
                        scratch[c] = node(u, v + 1)
                    scratch[e] = node(u + 1, v + 1, i + 1 == d or j + 1 == d)
                    a, b, c, e = scratch[a], scratch[b], scratch[c], scratch[e]
                else:
                    a, b = node(u, v), node(u + 1, v)
                    c, e = node(u, v + 1), node(u + 1, v + 1)
                trace.extend(((a, c, b), (b, c, e)))

    edges = {}
    for x, y in patches:
        for k in range(d + 1):
            for i, j in ((0, k), (d, k), (k, 0), (k, d)):
                key = x * d + i, y * d + j
                edges[key] = index[key]
    return trace, edges, lookups, len(index)


class NodeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = (patch.ROOT / patch.SOURCE).read_text(encoding="utf-8")

    def test_development_opt_in_and_original_fallback(self):
        out = patch.transform(self.source)
        self.assertIn(patch.SCRATCH, out)
        self.assertEqual(out.count("SetNumUninitialized((D+1)*(D+1))"), 1)
        self.assertIn('D>=8 && D<=32 && FParse::Param(FCommandLine::Get(),TEXT("ChannelNodes"))', out)
        self.assertIn(patch.NODE_SIGNATURE, out)
        self.assertIn(patch.FIND, out)
        self.assertIn(patch.ADD, out)
        start = "            for (int J=Y*D;J<(Y+1)*D;++J)"
        self.assertIn("#if UE_BUILD_DEVELOPMENT\n" + patch.PATCH_LOOP + "#endif\n"
                      + self.source[self.source.index(start):], out)
        self.assertEqual(out.count("CreekNodes.Add(Key,"), 1)
        self.assertEqual(out.count("Index.FindChecked(Start+Delta*J)"), 1)

    def test_reject_prefix_drift_and_duplicate_anchors(self):
        for changed in (self.source.replace("V.Bed", "V.Bed+1."),
                        self.source.replace("Start+Delta*J", "Start-Delta*J"),
                        patch.transform(self.source), self.source + patch.END,
                        self.source + "        Index.Add(Key,Id);"):
            with self.assertRaises(ValueError):
                patch.transform(changed)

    def test_preserve_newer_shingle_suffix_and_line_endings(self):
        old = self.source.replace("Coast::ScatterShingle", "Coast::NewScatterShingle")
        self.assertNotEqual(old, self.source)
        out = patch.transform(old)
        self.assertEqual(out.partition(patch.END)[2], old.partition(patch.END)[2])
        self.assertEqual(patch.transform(old.replace("\n", "\r\n")), out.replace("\n", "\r\n"))

    def test_owner_order_faces_stitch_and_lookup_bound(self):
        # Row-major order, L joins, corner-only contact, a hole and isolated extremes.
        patches = [(-128, -128), (-1, -1), (0, -1), (1, -1), (-1, 0), (1, 0),
                   (-1, 1), (0, 1), (1, 1), (2, 2), (127, 127)]
        for d in range(8, 33):
            with self.subTest(divisions=d):
                old, edges, finds, size = walk(patches, d, False)
                new, new_edges, new_finds, new_size = walk(patches, d, True)
                self.assertEqual(old, new)
                self.assertEqual(edges, new_edges)
                self.assertEqual(finds, len(patches) * 4 * d * d)
                self.assertEqual(new_finds, len(patches) * 4 * d)
                self.assertEqual(size - new_size, len(patches) * (d - 1) ** 2)


if __name__ == "__main__":
    unittest.main()
