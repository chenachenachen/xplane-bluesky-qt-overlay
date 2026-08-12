import importlib.util
import tempfile
import unittest
from pathlib import Path


MODULE_PATH = (
    Path(__file__).resolve().parents[1]
    / "src"
    / "python"
    / "generate_collision_scn_from_xplane.py"
)
SPEC = importlib.util.spec_from_file_location("scenario_generator", MODULE_PATH)
scenario_generator = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(scenario_generator)


class ScenarioGeneratorTests(unittest.TestCase):
    def test_north_offset_uses_nautical_miles(self):
        latitude, longitude = scenario_generator.offset_lat_lon(50.0, 8.0, 6.0, 0.0)
        self.assertAlmostEqual(latitude, 50.1, places=6)
        self.assertAlmostEqual(longitude, 8.0, places=6)

    def test_writer_creates_loadable_scenario_commands(self):
        ownship = (50.0, 8.0, 90.0, 5000.0)
        target = {
            "callsign": "TFC01",
            "model": "A320",
            "lat": 50.0,
            "lon": 8.1,
            "heading": 270.0,
            "altitude": 5400.0,
            "speed": 220.0,
        }

        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "encounter.scn"
            scenario_generator.write_scenario(path, "Test encounter", ownship, [target])
            content = path.read_text(encoding="utf-8")

        self.assertIn("CRE OWN001,B744", content)
        self.assertIn("CRE TFC01,A320", content)
        self.assertTrue(content.rstrip().endswith(">OP"))


if __name__ == "__main__":
    unittest.main()

