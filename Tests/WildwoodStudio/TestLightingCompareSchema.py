"""Prevent silent overwrites of actual RGB metrics in comparison evidence."""
import ast
from pathlib import Path
import unittest

class ComparisonSchema(unittest.TestCase):
    def test_no_duplicate_literal_fields(self):
        root = Path(__file__).resolve().parents[2]
        source = ast.parse((root / 'Tools/StudioLightingCompare.py').read_text(encoding='utf8'))
        for node in ast.walk(source):
            if isinstance(node, ast.Dict):
                keys = [key.value for key in node.keys if isinstance(key, ast.Constant)]
                self.assertEqual(len(keys), len(set(keys)), 'Duplicate constant key silently overwrites evidence')
                if 'camera_distance_cm' in keys:
                    for required in ('baseline', 'reference_key', 'baseline_key_light', 'reference_key_light'):
                        self.assertIn(required, keys)

if __name__ == '__main__':
    unittest.main()
