"""Synthetic Wayfinder audit regressions. No Unreal process or player profile."""
from pathlib import Path
import struct
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch
import zlib

import WayfinderAudit as audit
import WayfinderRestart as restart


CAMERA = "GENESIS_PHOTO position=X rotation=P=-6.00 Y=-56.00 R=0.00 fov=80.00"


def png_chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))


def binding_trace():
    # ReviewStep samples the page before the action. Controls=15, Confirm=4.
    pages = [0, 15, 15, 15, 15, 4, 4, -1, -1, -1, -1, 0, 20, 20, -1, -1, 0, -1]
    lines = ["LogLoad: Game class is 'HorizonMode'"]
    for step, page in enumerate(pages):
        menu = int(page != -1)
        paused = int(step in (11, 12, 13, 16))
        lines.append(f"WAYFINDER step={step} page={page} focus={menu-1} keyboard={menu} cursor={menu} pause={paused}")
    return "\n".join(lines + ["WAYFINDER PASS bindings", "LogExit: Exiting."])


class InputTests(unittest.TestCase):
    def test_saved_library_requires_unique_complete_result(self):
        flags = {"-wayfindersaved", "-wayfinderlibrary"}
        def steps(pages):
            return [f"WAYFINDER step={i} page={p} focus=0 keyboard=1 cursor=1 pause=0" for i, p in enumerate(pages)]
        result = "WAYFINDER collection ready count=9220 limited=0"
        source = "\n".join(["LogLoad: Game class is 'HorizonMode'", *steps([0, 2, 2, 1, 1]),
                            "WAYFINDER OUTPUT restart=1 step=1 mix=0.950",
                            "WAYFINDER PASS restart settings and field note", *steps([0, 1, 25]),
                            result, "WAYFINDER PASS private library, cancel, page, filter and close", "LogExit: Exiting."])
        audit.check_book(source, "restore", flags)
        for mistake in [source.replace(result, result+"\n"+result), source.replace("9220", "8192"),
                        source.replace("0.950", "1.000"), source.replace("keyboard=1", "keyboard=0", 1),
                        source.replace("page=25", "page=1"), source.replace("pause=0", "pause=1")]:
            with self.assertRaises(ValueError):
                audit.check_book(mistake, "restore", flags)

    def test_restart_releases_book_and_live_actions(self):
        import WayfinderWalkAudit as walk
        pages = [0, 25, 26, 26, -1, 28, -1, -1, 28, -1, -1, -1, -1, -1]
        rows = []
        for step, page in zip([0, *range(41, 54)], pages):
            menu = int(page >= 0)
            rows.append(f"WAYFINDER step={step} page={page} focus={menu-1} keyboard={menu} cursor={menu} pause=0")
        source = "\n".join(rows)
        walk.check_controls(source, True)
        for old, new in (
            ("step=43 page=26", "step=43 page=25"),
            ("step=48 page=28", "step=48 page=0"),
            ("cursor=1 pause=0", "cursor=1 pause=1"),
            ("keyboard=0 cursor=0", "keyboard=0 cursor=1"),
            ("step=50 ", "step=49 "),
        ):
            with self.subTest(change=new), self.assertRaises(ValueError):
                walk.check_controls(source.replace(old, new, 1), True)

    def test_older_binding_logs_do_not_certify_new_focus(self):
        old = binding_trace()
        with self.assertRaisesRegex(ValueError, "Missing keyboard"):
            audit.check_input(old, "bindings", "bindings", require_focus=True)
        marked = old.replace("WAYFINDER PASS", "WAYFINDER keyboard bindings verified\nWAYFINDER PASS")
        with self.assertRaisesRegex(ValueError, "field guide"):
            audit.check_input(marked, "bindings", "bindings", require_focus=True)
        restored = marked.replace("step=3 page=15 focus=0", "step=3 page=15 focus=4")
        self.assertTrue(audit.check_input(restored, "bindings", "bindings", require_focus=True))
        with self.assertRaisesRegex(ValueError, "field guide"):
            audit.check_input(restored, "bindings", "bindings", True, free_gaze=True)
        trial = restored.replace("step=3 page=15 focus=4", "step=3 page=15 focus=5")
        self.assertTrue(audit.check_input(trial, "bindings", "bindings", True, free_gaze=True))

    def test_keyboard_return_from_second_photo(self):
        pages = [0, 21, 21, 21, 21, 8, 8, 7, 7, 9, 9, 17, 18, 25, 25, 26, 26, 25, 23, 21, 21,
                 25, 8, 25, 25, -1, -1, -1, -1]
        lines = ["LogLoad: Game class is 'HorizonMode'"]
        for step, page in enumerate(pages):
            focus = -1 if page in (-1, 23) else int(step in (23, 24))
            keyboard = int(page != -1 and step != 22)
            lines.append(f"WAYFINDER step={step} page={page} focus={focus} keyboard={keyboard} cursor={int(page != -1)} pause=0")
        source = "\n".join(lines + ["WAYFINDER keyboard return verified", "WAYFINDER PASS optics and journal", "LogExit: Exiting."])
        self.assertTrue(audit.check_input(source, "optics", "optics and journal", require_focus=True))
        for old, new in (
            ("step=21 page=25 focus=0", "step=21 page=25 focus=1"),
            ("step=23 page=25 focus=1", "step=23 page=25 focus=0"),
            ("step=22 page=8", "step=22 page=7"),
            ("step=24 page=25", "step=24 page=7"),
            ("keyboard=0 cursor=0", "keyboard=0 cursor=1"),
            ("WAYFINDER keyboard return verified", ""),
        ):
            with self.subTest(change=new), self.assertRaises(ValueError):
                audit.check_input(source.replace(old, new, 1), "optics", "optics and journal", require_focus=True)

    def test_focus_and_conflict_sequence(self):
        trace = binding_trace()
        audit.check_input(trace, "bindings", "bindings")
        for old, new in (
            ("step=5 page=4", "step=5 page=15"),
            ("step=6 ", "step=5 "),
            ("keyboard=1", "keyboard=0"),
            ("focus=0", "focus=-1"),
            ("keyboard=0 cursor=0", "keyboard=0 cursor=1"),
            ("pause=1", "pause=0"),
            ("PASS bindings", "PASS bindings partial"),
            ("WAYFINDER PASS bindings", "WAYFINDER PASS bindings\nWAYFINDER PASS bindings"),
        ):
            with self.subTest(change=new), self.assertRaises(ValueError):
                audit.check_input(trace.replace(old, new, 1), "bindings", "bindings")


class FileTests(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory(dir=Path.cwd())
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()
        self.profile = self.root / "WayfinderTest-space in name"
        self.slot = self.root / "slot"
        self.player = self.profile / "Saved/Wayfinder/Player0"
        self.prefs = self.player / "Interface.v5.txt"
        self.note = self.player / "Notes-v1/Note_test.txt"
        self.keys = self.profile / "Saved/Preferences/Keys-0.ini"
        self.keys.parent.mkdir(parents=True)
        self.note.parent.mkdir(parents=True)
        self.keys.write_text("W=A\nA=W\nH=Q\n", encoding="utf-8")
        self.prefs.write_text("Wayfinder/5 0 100 0 0 0 -1 0 -1 -4 100 100 100 100 105 100 0 0 0 100", encoding="utf-8")
        self.note.write_text("ScreenShot00000.png   ·   80°   ·   bearing 304°", encoding="utf-8")
        self.photos = self.profile / "Saved/Screenshots/Windows"
        self.photos.mkdir(parents=True)
        # Two one-pixel grayscale fixtures.
        for i in range(2):
            (self.photos / f"ScreenShot{i:05}.png").write_bytes(
                b"\x89PNG\r\n\x1a\n" + png_chunk(b"IHDR", struct.pack(">IIBBBBB", 1, 1, 8, 0, 0, 0, 0))
                + png_chunk(b"IDAT", zlib.compress(bytes([0, i]))) + png_chunk(b"IEND", b""))
        self.first = self.root / "first.log"
        self.second = self.root / "second.log"
        self.first.write_text(self.log(1, "01", 2), encoding="utf-8")
        self.second.write_text(self.log(2, "02", 0), encoding="utf-8")

    def test_current_keys_and_gaze_profile(self):
        flags = {"-freegaze", "-fieldcamera"}
        keys = self.keys.with_name("Keys-0-FieldCamera2-Actions.ini")
        keys.write_bytes(b"")
        for version, count in [(7, 13), (8, 17)]:
            path = self.player / f"Interface.v{version}.txt"
            fields = self.prefs.read_text().replace("Wayfinder/5", f"Wayfinder/{version}").replace("-4", "-5")
            path.write_text(fields + " 0" * count)
            audit.check_saved("", self.profile, "bindings", "HorizonMode", flags)
            path.write_text(fields + " 0" * (count-1))
            with self.assertRaisesRegex(ValueError, "profile"):
                audit.check_saved("", self.profile, "bindings", "HorizonMode", flags)

    def test_conditions_and_typed_suffix_survive_together(self):
        (self.player / "Interface.v8.txt").write_text("Wayfinder/8 0 100 1 0 0 95" + " 0" * 30)
        observed = "Windward   ·   304°   ·   Wind 6.3 m/s   ·   Rain 0%"
        typed = "   ·   First walk"
        for route in ("tour", "restore"):
            self.note.write_text(observed + typed, encoding="utf-8")
            audit.check_saved("", self.profile, route, "HorizonMode", {"-freegaze"})
            for wrong in (observed, typed, typed + observed, observed + typed + typed):
                self.note.write_text(wrong, encoding="utf-8")
                with self.assertRaisesRegex(ValueError, "observation"):
                    audit.check_saved("", self.profile, route, "HorizonMode", {"-freegaze"})

    def test_quit_during_export_requires_matching_bytes_and_no_partial(self):
        from WayfinderPrintTiming import verify
        folder = self.photos.with_name("WindowsEditor")
        exports = folder / "Exports"
        exports.mkdir(parents=True)
        first, second = sorted(self.photos.glob("*.png"))
        for source in (first, second):
            (folder / source.name).write_bytes(source.read_bytes())
        copy = exports / (first.stem + "-A9B8C7D6.png")
        copy.write_bytes(first.read_bytes())
        row = f"WAYFINDER PHOTO hashMs=0.125\nWAYFINDER PHOTO bytes={first.stat().st_size} readMs=1.0 decodeTextureMs=1.1 matchMs=0.2 totalMs=2.3\n"
        restored = "WAYFINDER composition restored after note cancel\n"
        fresh = "WAYFINDER fresh composition defaults\n"
        reopen = "WAYFINDER keyboard return verified\n" + "".join(
            f"WAYFINDER PHOTO reopen={step} page={page} focus=0 keyboard=1 cursor=1 pause=1\n"
            for step, page in ((29, 0), (30, 1), (31, 25)))
        reused = row.replace("decodeTextureMs=1.1", "decodeTextureMs=0.000").replace("totalMs=2.3", "totalMs=1.2")
        beside = "WAYFINDER photo draft beside focused editor\n"
        matched = "WAYFINDER PHOTO reused verified draft\n"
        trace = (restored + row + fresh + row + beside + reused + matched + reopen + row * 4
                 + "WAYFINDER PHOTO cycles=3 elapsedMs=7.8 quitAfterExport=1\nWAYFINDER PHOTO exportSaved=1\n")
        elapsed, samples, returned = verify(trace, self.profile)
        self.assertEqual((elapsed, samples["total"], returned), (7.8, (2.3, 2.3), 1.2))
        for bad in (trace.replace(row, "", 1), trace.replace(restored, ""), trace.replace(fresh, ""),
                    trace.replace(reused, row), trace.replace(row, reused, 1), trace.replace(beside, ""),
                    trace.replace(matched, ""), trace.replace(beside + reused, reused + beside),
                    trace.replace(reopen, ""), trace.replace("keyboard=1", "keyboard=0", 1),
                    trace.replace("page=1 ", "page=0 "), trace.replace("pause=1", "pause=0", 1),
                    trace.replace(reopen + row, row + reopen), trace.replace(reopen, reopen * 2),
                    trace.replace("exportSaved=1", "exportSaved=0"), trace.replace("0.125", "0.5")):
            with self.assertRaises(ValueError):
                verify(bad, self.profile)
        copy.write_bytes(second.read_bytes())
        with self.assertRaisesRegex(ValueError, "pixels"):
            verify(trace, self.profile)
        (exports / "pending.part").write_bytes(b"")
        with self.assertRaisesRegex(ValueError, "partial"):
            verify(trace, self.profile)

    def test_export_rejects_pixel_change_or_private_caption(self):
        from WayfinderWalkAudit import pixels
        original, changed = sorted(self.photos.glob("*.png"))
        self.assertEqual(pixels(original, original), original.name)
        with self.assertRaisesRegex(ValueError, "pixels"):
            pixels(original, changed)
        image = original.read_bytes()
        changed.write_bytes(image[:-12] + png_chunk(b"tEXt", b"Description\0test") + image[-12:])
        with self.assertRaisesRegex(ValueError, "metadata"):
            pixels(original, changed)

    def log(self, session_id, minute, photos):
        return "\n".join([
            f"Log file open, 12/17/26 01:{minute}:00",
            f"Session CrashGUID >   UECC-Windows-{session_id:032X}",
            "LogInit: ExecutableName: UnwrittenLands.exe",
            "LogInit: Build Configuration: Development",
            f'LogInit: Command Line: -SaveToUserDir -WaymarkTest -UserDir="{self.profile}"',
            f"LogInit: Base Directory: {self.slot / restart.BINARIES}/",
            "LogLoad: Game class is 'HorizonMode'",
            (CAMERA + "\n") * photos,
            "LogExit: Exiting.",
            f"Log file closed, 12/17/26 01:{minute}:40",
        ])

    def test_mixed_or_unsafe_sessions(self):
        source = self.log(1, "01", 2)
        for old, new in (
            ("-WaymarkTest", ""),
            ("WayfinderTest-space", "WayfinderTest-other"),
            ("UnwrittenLands.exe", "UnrealEditor.exe"),
            ("HorizonMode", "WayfinderMode"),
            ("-WaymarkTest", "-WaymarkTest -unattended"),
            ("Log file closed", "incomplete"),
            ("LogExit:", "GENESIS_REVIEW YIELD\nLogExit:"),
            ("LogExit:", "Ensure condition failed\nLogExit:"),
            ("LogExit:", "Metadata set : commandline=-UserDir=WayfinderTest-other\nLogExit:"),
        ):
            self.first.write_text(source.replace(old, new), encoding="utf-8")
            with self.subTest(change=new), self.assertRaises(ValueError):
                restart.launch(self.first, self.slot, self.profile, 2)
        with self.assertRaises(ValueError):
            audit.isolated(self.profile, self.first)

    def test_two_sessions_and_disk_continuity(self):
        stamp = restart.baseline(self.profile, self.first)
        args = self.slot, self.profile, self.first, self.second, stamp
        restart.compare(*args)
        for second in [self.log(1, "02", 0), self.log(2, "01", 0), self.log(2, "02", 1)]:
            self.second.write_text(second, encoding="utf-8")
            with self.assertRaises(ValueError):
                restart.compare(*args)
        self.second.write_text(self.log(2, "02", 0), encoding="utf-8")
        self.note.write_text(self.note.read_text(encoding="utf-8") + " changed", encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "changed"):
            restart.compare(*args)

    def test_incomplete_swap_or_wrong_settings(self):
        for path, old, new in [(self.keys, "A=W", "A=A"), (self.prefs, "105", "100"), (self.prefs, "-4", "-5")]:
            original = path.read_text(encoding="utf-8")
            path.write_text(original.replace(old, new), encoding="utf-8")
            with self.subTest(change=new), self.assertRaises(ValueError):
                restart.baseline(self.profile, self.first)
            path.write_text(original, encoding="utf-8")

    def test_bindings_route_must_finish_with_defaults(self):
        settings = self.prefs.read_text(encoding="utf-8").replace("-4", "-5")
        self.prefs.write_text(settings, encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "cleared key"):
            audit.check_saved("", self.profile, "bindings", "HorizonMode")
        self.keys.write_bytes(b"")
        audit.check_saved("", self.profile, "bindings", "HorizonMode")

    def test_v3_migration_and_v5_readback(self):
        legacy = self.player / "Interface.txt"
        legacy.write_text("Wayfinder/3 0 100 0 0 0 100 0 -1 -7", encoding="utf-8")
        current = "Wayfinder/5 0 100 0 0 0 100 0 -1 -7 100 100 100 100 105 105 5 1 0 100"
        self.prefs.write_text(current, encoding="utf-8")
        audit.check_saved("", self.profile, "options", "HorizonMode")
        for wrong in [current.replace("-7", "-5"), current.replace("105 105", "100 100")]:
            self.prefs.write_text(wrong, encoding="utf-8")
            with self.assertRaises(ValueError):
                audit.check_saved("", self.profile, "options", "HorizonMode")

    def test_wrong_photo_or_note(self):
        source = "\n".join([
            CAMERA,
            'Tracing Screenshot "ScreenShot00000" taken with size: 1 x 1',
            'Tracing Screenshot "SavedNote" taken with size: 1 x 1',
            'Tracing Screenshot "Print" taken with size: 1 x 1',
            CAMERA,
            'Tracing Screenshot "ScreenShot00001" taken with size: 1 x 1',
        ])
        self.photos.rename(self.photos.with_name("WindowsEditor"))
        audit.check_saved(source, self.profile, "optics", "HorizonMode")
        with self.assertRaisesRegex(ValueError, "logged captures"):
            audit.check_saved(source.replace("00000", "00009"), self.profile, "optics", "HorizonMode")
        with self.assertRaisesRegex(ValueError, "first camera angle"):
            audit.check_saved(source.replace("-56.00", "56.00"), self.profile, "optics", "HorizonMode")
        self.note.write_text("ScreenShot00001.png · 80° · bearing 304°", encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "first capture"):
            audit.check_saved(source, self.profile, "optics", "HorizonMode")

    def test_repeated_or_truncated_photos(self):
        photo, other = sorted(self.photos.glob("*.png"))
        corrupted = bytearray(other.read_bytes())
        corrupted[-18] ^= 1
        for data in [photo.read_bytes(), other.read_bytes()[:-3], corrupted]:
            other.write_bytes(data)
            with self.assertRaises(ValueError):
                audit.photo_note(self.profile, "Windows", self.log(1, "01", 2))

    def test_pinned_build(self):
        for hashes in (["wrong receipt"], [restart.RECEIPT, "wrong binary"]):
            with patch.object(restart, "digest", side_effect=hashes), self.assertRaises(ValueError):
                restart.identify(self.slot)


if __name__ == "__main__":
    unittest.main()
