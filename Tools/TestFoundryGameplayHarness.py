import hashlib, json, struct, tempfile, unittest, zlib
from pathlib import Path
import FoundryGameplayHarness as H


class HarnessTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory(dir=Path(__file__).resolve().parent)
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name).resolve()
        (self.root / "Tests").mkdir()
        self.run = "a" * 32
        self.source = "b" * 40
        self.dll = "c" * 64
        self.token = "d" * 32
        self.pid = 4321
        self.actions = [
            dict(id="a0001", kind="wait_ready", timeout_ms=60000, args={}),
            dict(id="a0002", kind="menu_select", timeout_ms=1000, args={"target": "first_valley"}),
            dict(
                id="a0003",
                kind="move",
                timeout_ms=4000,
                args={"forward": 1.0, "right": 0.0, "duration_ms": 3000},
            ),
            dict(id="a0004", kind="screenshot", timeout_ms=2000, args={"name": "valley"}),
            dict(id="a0005", kind="exit", timeout_ms=2000, args={}),
        ]

    def setup_plan(self):
        self.plan = H.prepare(
            self.root, self.run, self.source, self.dll, self.actions, 90000, mode="portable"
        )
        self.profile = self.root / "Tests" / ("WayfinderTest-Foundry-Backend-" + self.run)
        self.backend = self.profile / "BackendHarness"
        return self.plan

    def receipt(self, index, status="pass", **changes):
        a = self.actions[index]
        state = dict(
            ready=True,
            world="first_valley",
            menu="none",
            position_cm=[1.0, 2.0, 3.0],
            yaw_deg=20.0,
            pitch_deg=-5.0,
            frame=index + 1,
            effective_settings=dict(
                hardware_gi=True, hardware_rt=False, fog_shadows=None, raytraced_sunlight=None
            ),
        )
        q = dict(
            schema=H.RECEIPT_SCHEMA,
            run_id=self.run,
            source=self.source,
            dll_sha256=self.dll,
            plan_sha256=self.plan["plan_sha256"],
            process_id=self.pid,
            start_token=self.token,
            action_id=a["id"],
            kind=a["kind"],
            duration_ms=100,
            status=status,
            state=state,
            screenshot=None,
        )
        if a["kind"] == "screenshot" and status == "pass":
            p = self.backend / "screenshots/valley.png"
            p.write_bytes(self.png())
            q["screenshot"] = dict(
                name="valley",
                sha256=hashlib.sha256(p.read_bytes()).hexdigest(),
                width=1280,
                height=720,
            )
        q.update(changes)
        (self.backend / "receipts" / (a["id"] + ".json")).write_text(json.dumps(q), encoding="utf8")
        return q

    @staticmethod
    def png(pixels=None):
        # Deliberately synthetic nonuniform fixture, not a native viewport.
        if pixels is None:
            pixels = (bytes((20, 40, 60, 255)) * 640 + bytes((180, 140, 100, 255)) * 640) * 720

        def ck(k, d):
            return (
                struct.pack(">I", len(d))
                + k
                + d
                + struct.pack(">I", zlib.crc32(k + d) & 0xFFFFFFFF)
            )

        rows = b"".join(b"\0" + pixels[i : i + 5120] for i in range(0, len(pixels), 5120))
        return (
            bytes.fromhex("89504e470d0a1a0a")
            + ck(b"IHDR", struct.pack(">IIBBBBB", 1280, 720, 8, 6, 0, 0, 0))
            + ck(b"IDAT", zlib.compress(rows))
            + ck(b"IEND", b"")
        )

    def review(self, exit_code=None, **kw):
        return H.inspect(
            self.root,
            self.run,
            self.source,
            self.dll,
            self.plan["plan_sha256"],
            self.pid,
            self.token,
            exit_code=exit_code,
            mode="portable",
            **kw,
        )

    def test_plan_is_immutable_and_no_native_claim(self):
        self.setup_plan()
        with self.assertRaises(ValueError):
            self.setup_plan()
        self.assertEqual(self.review()["outcome"], "pending")
        for i in range(len(self.actions)):
            self.receipt(i)
        self.assertEqual(self.review()["outcome"], "pending")
        q = self.review(0)
        self.assertEqual(q["outcome"], "pass")
        self.assertEqual(q["mode"], "portable")
        self.assertFalse(q["native_execution_verified"])
        self.assertEqual(len(q["receipts"]), 5)

    def test_actuation_whitelist_and_limits(self):
        for bad in (
            [dict(self.actions[0], kind="exec", args={"command": "anything"}), *self.actions[1:]],
            [self.actions[0], dict(self.actions[1], args={"target": "custom"}), *self.actions[2:]],
            [
                *self.actions[:2],
                dict(self.actions[2], args={"forward": 2, "right": 0, "duration_ms": 100}),
                *self.actions[3:],
            ],
            [*self.actions[:3], dict(self.actions[3], args={"name": "../other"}), self.actions[4]],
            [dict(self.actions[0], timeout_ms=True), *self.actions[1:]],
            self.actions[:-1],
            [*self.actions[:-1], dict(self.actions[-1], id="a0007")],
            [
                *self.actions[:2],
                dict(
                    self.actions[2], args={"forward": float("nan"), "right": 0, "duration_ms": 100}
                ),
                *self.actions[3:],
            ],
        ):
            with self.assertRaises(ValueError):
                H.prepare(self.root, self.run, self.source, self.dll, bad, 90000, mode="portable")
        self.assertFalse(
            (self.root / "Tests" / ("WayfinderTest-Foundry-Backend-" + self.run)).exists()
        )

    def test_no_native_mode_on_fixture_root(self):
        with self.assertRaises(ValueError):
            H.prepare(
                self.root,
                self.run,
                self.source,
                self.dll,
                self.actions,
                90000,
                mode="native_receipt_review",
            )

    def test_receipt_identity_and_order(self):
        self.setup_plan()
        self.receipt(1)
        with self.assertRaises(ValueError):
            self.review()
        self.receipt(0, process_id=self.pid + 1)
        with self.assertRaises(ValueError):
            self.review()

    def test_source_token_and_plan_tamper(self):
        self.setup_plan()
        for field, value in [
            ("source", "f" * 40),
            ("start_token", "0" * 32),
            ("plan_sha256", "f" * 64),
        ]:
            self.receipt(0, **{field: value})
            with self.assertRaises(ValueError):
                self.review()
        plan = self.backend / "plan.json"
        plan.write_bytes(plan.read_bytes() + b" ")
        with self.assertRaises(ValueError):
            self.review()

    def test_failed_outcome_preserves_stop(self):
        self.setup_plan()
        self.receipt(0)
        self.receipt(1, "fail")
        self.assertEqual(self.review(1)["outcome"], "fail")
        self.receipt(2)
        with self.assertRaises(ValueError):
            self.review(1)

    def test_interruption_and_incomplete(self):
        self.setup_plan()
        self.receipt(0)
        self.assertEqual(self.review(75)["outcome"], "interrupted")
        self.assertEqual(self.review(0)["outcome"], "incomplete")
        with self.assertRaises(ValueError):
            self.review(False)

    def test_screenshot_invalid_even_valid_hash(self):
        self.setup_plan()
        for i in range(4):
            self.receipt(i)
        p = self.backend / "screenshots/valley.png"
        p.write_bytes(p.read_bytes()[:33])
        r = self.backend / "receipts/a0004.json"
        q = json.loads(r.read_text())
        q["screenshot"]["sha256"] = hashlib.sha256(p.read_bytes()).hexdigest()
        r.write_text(json.dumps(q))
        with self.assertRaises(ValueError):
            self.review()

    def test_no_screenshot_on_other_action(self):
        self.setup_plan()
        self.receipt(0, screenshot={"name": "x", "sha256": "a" * 64, "width": 1280, "height": 720})
        with self.assertRaises(ValueError):
            self.review()

    def test_wrong_frame_and_duration(self):
        self.setup_plan()
        self.receipt(0, duration_ms=60001)
        with self.assertRaises(ValueError):
            self.review()
        self.receipt(0)
        self.receipt(1)
        r = self.backend / "receipts/a0002.json"
        q = json.loads(r.read_text())
        q["state"]["frame"] = 0
        r.write_text(json.dumps(q))
        with self.assertRaises(ValueError):
            self.review()

    def test_live_atomic_inflight_receipt_or_image_not_counted(self):
        self.setup_plan()
        for i in range(3):
            self.receipt(i)
        (self.backend / "receipts/a0004.json.pending").write_text("partial")
        (self.backend / "screenshots/valley.png").write_bytes(self.png())
        q = self.review()
        self.assertEqual(q["outcome"], "pending")
        self.assertEqual(len(q["receipts"]), 3)
        q = self.review(75)
        self.assertEqual(q["outcome"], "interrupted")
        self.assertEqual(len(q["receipts"]), 3)
        with self.assertRaises(ValueError):
            self.review(0)

    def test_move_observed_delta_not_invented(self):
        self.setup_plan()
        self.receipt(0)
        self.receipt(1)
        self.receipt(2)
        p = self.backend / "receipts/a0003.json"
        q = json.loads(p.read_text())
        q["state"]["position_cm"] = [4.0, 6.0, 3.0]
        p.write_text(json.dumps(q))
        self.assertEqual(self.review()["receipts"][-1]["observed_move_delta_cm"], 5.0)

    def test_native_raster_guard_rejects_black_uniform_and_sparse(self):
        path = self.root / "pixels.png"
        n = 1280 * 720
        bright = bytes((180, 180, 180, 255))
        black = bytes((0, 0, 0, 255))
        cases = [
            bytes((0, 0, 0, 0, 0, 0, 0, 255)) * (n // 2),  # varying alpha, still black
            bright * n,  # uniform bright
            (bright + bytes((181, 181, 181, 255))) * (n // 2),  # one luma unit
            bright * 9215 + black * (n - 9215),  # below native 1% live
        ]
        for pixels in cases:
            path.write_bytes(self.png(pixels))
            with self.assertRaises(ValueError):
                H.verified_png(path, hashlib.sha256(path.read_bytes()).hexdigest())
        path.write_bytes(self.png(bright * 9216 + black * (n - 9216)))
        self.assertEqual(
            H.verified_png(path, hashlib.sha256(path.read_bytes()).hexdigest()), path.stat().st_size
        )

    def test_full_receipt_rejects_black_image_with_valid_digest(self):
        self.setup_plan()
        for i in range(4):
            self.receipt(i)
        p = self.backend / "screenshots/valley.png"
        p.write_bytes(self.png(bytes((0, 0, 0, 255)) * (1280 * 720)))
        r = self.backend / "receipts/a0004.json"
        q = json.loads(r.read_text())
        q["screenshot"]["sha256"] = hashlib.sha256(p.read_bytes()).hexdigest()
        r.write_text(json.dumps(q))
        with self.assertRaises(ValueError):
            self.review()

    def test_png_all_filters_reconstruct_rgb_rgba_ignoring_alpha(self):
        # Build small scanlines independently with each standard filter, in
        # both RGB and RGBA. Compare against directly computed pixel stats.
        for channels in (3, 4):
            width = 3
            height = 5
            prev = bytes(width * channels)
            stream = bytearray()
            lumas = []
            for filt in range(5):
                row = bytes((17 + i * 31 + filt * 47) % 256 for i in range(width * channels))
                res = []
                for i, x in enumerate(row):
                    a = row[i - channels] if i >= channels else 0
                    b = prev[i]
                    c = prev[i - channels] if i >= channels else 0
                    p = a + b - c
                    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                    pred = (
                        0,
                        a,
                        b,
                        (a + b) // 2,
                        a if pa <= pb and pa <= pc else b if pb <= pc else c,
                    )[filt]
                    res.append((x - pred) & 255)
                stream.extend(bytes([filt, *res]))
                prev = row
                lumas.extend(
                    (54 * row[i] + 183 * row[i + 1] + 19 * row[i + 2]) // 256
                    for i in range(0, len(row), channels)
                )
            self.assertEqual(
                H.raster_luma(bytes(stream), width, height, channels),
                (sum(x > 8 for x in lumas), min(lumas), max(lumas)),
            )

    def test_strict_duplicate_json_keys(self):
        self.setup_plan()
        self.receipt(0)
        r = self.backend / "receipts/a0001.json"
        r.write_text(r.read_text()[:-1] + ',"status":"pass"}')
        with self.assertRaises(ValueError):
            self.review()


if __name__ == "__main__":
    unittest.main()
