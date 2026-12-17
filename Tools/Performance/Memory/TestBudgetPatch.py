"""Verify the exact opt-in generator against the checked-out source."""
import re
import unittest

from . import BudgetPatch as p


class BudgetPatch(unittest.TestCase):
    def test_unreviewed_repeated_and_ambiguous_inputs(self):
        seen = []
        for path, source, candidate in p.generate():
            seen.append(path)
            for other in (candidate, source+" ", source*2):
                with self.assertRaises(ValueError):
                    p.changed(path, other)
        self.assertEqual(set(seen), set(p.REVIEWED))

    def test_compilation_gate(self):
        # Removing all generated blocks must leave the original module and
        # session exactly intact. The module definition gates the dependencies.
        for path, source, candidate in p.generate():
            if path == p.RULES:
                self.assertIn('Target.Platform == UnrealTargetPlatform.Win64', candidate)
                self.assertIn('Target.Configuration == UnrealTargetConfiguration.Development;', candidate)
                self.assertIn('UNWRITTEN_BUDGET_PROBE=" + (IncludeBudget ? "1" : "0")', candidate)
                self.assertIn('if (IncludeBudget)', candidate)
                self.assertIn('AddEngineThirdPartyPrivateStaticDependencies(Target, "DX12")', candidate)
            else:
                block = r"^#if defined\(UNWRITTEN_BUDGET_PROBE\) && UNWRITTEN_BUDGET_PROBE\n.*?^#endif\n"
                if path == p.SESSION:
                    candidate = candidate.replace(p.EPOCH, "")
                self.assertEqual(re.sub(block, "", candidate, flags=re.M | re.S), source)

    def test_delegate_and_epoch_order(self):
        sources = {name: after for name, _, after in p.generate()}
        module, session = sources[p.MODULE], sources[p.SESSION]
        self.assertLess(module.index("OnEndFrame.Remove"), module.index("GpuBudget->Shutdown"))
        self.assertLess(module.index("GpuBudget->Shutdown"), module.index("if (!Capture) return"))
        self.assertLess(module.index('TEXT("BudgetProbe")'), module.index("MakeUnique<Unwritten::Memory"))
        self.assertLess(module.index("Candidate->Configure()"), module.index("OnEndFrame.AddRaw"))
        self.assertEqual(module.count("OnEndFrame.AddRaw"), 1)
        self.assertLess(session.index("Window.Start"), session.index("++BudgetEpoch"))
        self.assertIn("Window.Active() && Window.At(0)", session)


if __name__ == "__main__":
    unittest.main()
