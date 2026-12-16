"""Windows packaging admission, mocked subprocesses only. No real game or slot writes."""
import contextlib
import unittest
from unittest.mock import patch
import Package


class Admission(unittest.TestCase):
    def test_player_launch_during_preflight(self):
        events = []
        @contextlib.contextmanager
        def hold(name):
            self.assertEqual(name, "registry")
            events.append("lock")
            try:
                yield
            finally:
                events.append("release")
        def spawn(*args, **kwargs):
            self.assertEqual(events[-1], "lock")
            events.append("spawn")
        with patch.object(Package, "lock", hold), \
             patch.object(Package, "preflight", side_effect=lambda: events.append("storage")), \
             patch.object(Package, "playing", side_effect=[False,True,True,False,False]), \
             patch.object(Package.time, "sleep", side_effect=lambda _: events.append("yield")), \
             patch.object(Package.sp, "Popen", side_effect=spawn):
            Package.start_phase(["mock"], None)
        self.assertEqual(events, ["storage","lock","release","yield","storage","lock","spawn","release"])

    def test_rejected_storage_never_launches(self):
        with patch.object(Package, "playing",return_value=False), \
             patch.object(Package, "preflight",side_effect=RuntimeError("reserve")), \
             patch.object(Package.sp, "Popen") as spawn:
            with self.assertRaisesRegex(RuntimeError, "reserve"):
                Package.start_phase(["mock"], None)
            spawn.assert_not_called()


if __name__ == "__main__":
    unittest.main()
