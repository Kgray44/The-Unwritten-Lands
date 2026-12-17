"""Check the 076 trial's source contract and real Git dry run. No engine execution."""
from hashlib import sha256
import subprocess
import unittest
from unittest.mock import patch

from . import FoamWetness as trial
from . import FoamProof


def source(name):
    return (trial.ROOT / trial.SOURCE / name).read_bytes()


class FoamWetnessTests(unittest.TestCase):
    def test_transport_replay(self):
        source_text = FoamProof.source()
        self.assertNotIn("// @", source_text)
        self.assertEqual(source_text.count("++Calls;"), 1)
        self.assertEqual(sha256(source_text.encode()).hexdigest(),
                         "552835f112a58b909d7697229656869d0e11c4a1cd7ff747337d96ba4236814b")

    def test_complete_reviewed_diff(self):
        delta = trial.patch()  # Includes git apply --check --whitespace=error.
        self.assertEqual([s for s in delta.splitlines() if s.startswith("+++ ")],
                         ["+++ b/" + trial.SOURCE + name for name in
                          ("Horizon.h", "Creek.cpp", "StreamFoam.cpp")])
        self.assertEqual(sha256(delta.encode()).hexdigest(),
                         "b84e23dad769d27edc89fefb1e92b9be7552735e7b4f6a6bb613ad0bdca15c2b")

    def test_check_failure_cannot_return_a_diff(self):
        with patch.object(trial.subprocess, "run", side_effect=subprocess.CalledProcessError(1, "git")) as git:
            with self.assertRaises(subprocess.CalledProcessError):
                trial.patch()
        args, kwargs = git.call_args
        self.assertEqual(args[0], ["git", "--no-optional-locks", "apply", "--check", "--whitespace=error", "-"])
        self.assertTrue(kwargs["check"])

    def test_all_inputs_include_byte_and_newline_identity(self):
        for name in (*trial.PINS, "Unexpected.h"):
            with self.subTest(name=name):
                data = source(name if name in trial.PINS else "Horizon.h")
                for drift in (data[:-1], data.replace(b"\n", b"\r\n"), data + b" "):
                    with self.assertRaises(ValueError):
                        trial.candidate(name, drift)
        with self.assertRaises(ValueError):
            trial.candidate("Unexpected.h", source("Horizon.h"))

    def test_preserve_declaration_offsets_and_unrelated_callers(self):
        header = source("Horizon.h")
        changed = trial.candidate("Horizon.h", header)

        def offsets(text):
            return [i for i, line in enumerate(text.splitlines()) if "GENERATED_BODY" in line]

        self.assertTrue(offsets(changed))
        self.assertEqual(offsets(header.decode()), offsets(changed))
        self.assertEqual(changed.count("FFoamWetness* Foam=nullptr"), 2)
        self.assertIn("friend class USpindrift;", changed)
        for name in ("Water.cpp", "Island.cpp", "Shore.cpp", "Spindrift.cpp", "Meadow.cpp"):
            self.assertEqual(trial.candidate(name, source(name)).encode(), source(name))

    def test_only_per_pass_scalar_crosses_samples(self):
        foam = trial.candidate("StreamFoam.cpp", source("StreamFoam.cpp"))
        self.assertEqual(foam.count("PassWetness"), 2)
        self.assertIn("\n    AIsland::FFoamWetness PassWetness{&Island,Now,{}};\n"
                      "    auto Sample=[&]", foam)
        self.assertIn("Island.CreekAt(P,Now,&PassWetness)", foam)
        # Keep both substep calls, spawning, random draws, hidden advancement,
        # section upload and the audit exactly as in the reviewed source.
        self.assertEqual(foam.split("if (!Water.Valid")[1],
                         source("StreamFoam.cpp").decode().split("if (!Water.Valid")[1])
        creek = trial.candidate("Creek.cpp", source("Creek.cpp"))
        self.assertIn("Bed,ServerSeconds,&Sample,nullptr,Foam)", creek)
        self.assertLess(creek.index("if (!Stream ||"), creek.index("Foam->Source!=this"))
        self.assertIn("Foam->At!=ServerSeconds || !FMath::IsFinite(ServerSeconds)", creek)
        self.assertIn("const float WetSample=Foam && Foam->Value.IsSet() ? Foam->Value.GetValue()"
                      " : GroundWetness(ServerSeconds);", creek)
        self.assertIn("FMath::IsFinite(WetSample)) Foam->Value=WetSample;", creek)
        self.assertIn("const double Wet=WetSample;\n    const auto Jet=Outflow.WithRunoff(Wet);", creek)


if __name__ == "__main__":
    unittest.main()
