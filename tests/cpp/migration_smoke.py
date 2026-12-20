"""Milestone 2 regression tests; Python 3 standard library only.

Build cpp/bin/solar_estimator first. All menu-generated files are written in
temporary directories, not in the repository or user working directory.
"""

import csv
import io
import pathlib
import shutil
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
BIN = ROOT / "cpp/bin/solar_estimator"
DATA = ROOT / "data/weather_monthly.csv"
WEB_DATA = ROOT / "web/data/weather_monthly.csv"
CASES = ROOT / "tests/shared/calculation_cases.csv"


class MigrationTests(unittest.TestCase):
    def run_console(self, commands, workdir):
        result = subprocess.run(
            [str(BIN)], input=commands, cwd=workdir, text=True,
            capture_output=True, timeout=5,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        return result.stdout

    def test_original_engine_self_test(self):
        with tempfile.TemporaryDirectory() as directory:
            result = subprocess.run(
                [str(BIN), "--test"], cwd=directory, text=True,
                capture_output=True, timeout=5,
            )
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertIn("3 of 3 tests passed", result.stdout)

    def test_shared_baseline_cases(self):
        directions = {"South": 1, "East": 4}
        with CASES.open(newline="", encoding="utf-8") as file:
            cases = list(csv.DictReader(file))
        self.assertEqual(len(cases), 5)
        for case in cases:
            with self.subTest(case=case["case"]), tempfile.TemporaryDirectory() as directory:
                self.assertEqual(case["city"], "Islamabad")
                commands = (
                    f"10\n{case['performance_ratio']}\n\n1\n3\n{case['panel_watts']}\n{case['panel_count']}\n"
                    f"{case['tilt_deg']}\n{directions[case['direction']]}\n\n0\n"
                )
                output = self.run_console(commands, directory)
                for label, field in [
                    ("Daily output", "expected_daily_kwh"),
                    ("Yearly output", "expected_annual_kwh"),
                ]:
                    line = next(line for line in output.splitlines() if label in line)
                    actual = float(line.split(":", 1)[1].split()[0])
                    expected = float(case[field])
                    tolerance = float(case["relative_tolerance"])
                    self.assertLessEqual(abs(actual - expected), expected * tolerance)

    def test_all_developer_menu_workflows(self):
        with tempfile.TemporaryDirectory() as directory:
            output = self.run_console(
                "9\n\n3\n\n4\n\n5\n\n6\n\n8\n\n0\n", directory,
            )
            for phrase in [
                "DEMO MODE", "12-MONTH SIMULATION", "TILT-ANGLE OPTIMIZER",
                "Best fixed tilt : 33.68 deg", "Best direction : South",
                "REPORT SAVED", "FORMULAS & HELP", "Goodbye!",
            ]:
                self.assertIn(phrase, output)
            reports = list(pathlib.Path(directory).glob("solar_report_*.txt"))
            self.assertEqual(len(reports), 1)
            report = reports[0].read_text()
            self.assertIn("MONTHLY BREAKDOWN", report)
            self.assertIn("CONFIGURATION COMPARISON", report)
            self.assertIn("6052.81", report)

    def test_comparison(self):
        with tempfile.TemporaryDirectory() as directory:
            output = self.run_console(
                "2\n3\n2\n\n550\n10\n34\n1\nEast\n550\n10\n34\n4\n\n0\n",
                directory,
            )
        self.assertIn("Best configuration: Config 1", output)
        self.assertIn("7926.30", output)
        self.assertIn("6341.04", output)

    def test_quick_input_ranges(self):
        with tempfile.TemporaryDirectory() as directory:
            output = self.run_console(
                "1\n3\n-1\nabc\n550\n0\n10\n91\n34\n9\n1\n\n0\n",
                directory,
            )
        self.assertIn("Please enter", output)
        self.assertIn("not a number", output)
        self.assertIn("7926.30", output)

    def test_no_analysis(self):
        with tempfile.TemporaryDirectory() as directory:
            output = self.run_console("3\n\n4\n\n5\n\n6\n\n0\n", directory)
        self.assertEqual(output.count("NO ANALYSIS AVAILABLE"), 4)

    def test_csv_export_and_import(self):
        with tempfile.TemporaryDirectory() as directory:
            output = self.run_console("7\n2\n\n0\n0\n", directory)
            self.assertIn("WEATHER DATA EXPORTED", output)
            exported = pathlib.Path(directory) / "weather_export.csv"
            self.assertEqual(exported.read_bytes(), DATA.read_bytes())
            output = self.run_console(
                "7\n3\nweather_export.csv\n3\n\n0\n1\n9\n550\n10\n34\n1\n\n0\n", directory,
            )
            self.assertIn("Imported successfully", output)
            self.assertIn("7926.30", output)

    def test_missing_and_invalid_csv(self):
        with tempfile.TemporaryDirectory() as directory:
            target = pathlib.Path(directory) / "weather_monthly.csv"
            commands = "7\n1\n\n0\n0\n"
            self.assertIn("was not found", self.run_console(commands, directory))
            target.write_text("x,y\n1,2\n")
            self.assertIn("missing required columns", self.run_console(commands, directory))
            target.write_text("city,latitude,month,peak_sun_hours\nTest,999,1,5\n")
            self.assertIn("No complete city", self.run_console(commands, directory))

    def test_canonical_and_browser_fallback(self):
        self.assertEqual(DATA.read_bytes(), WEB_DATA.read_bytes())
        rows = list(csv.DictReader(io.StringIO(DATA.read_text())))
        self.assertEqual(len(rows), 96)
        self.assertEqual(len({(r["city"], r["month"]) for r in rows}), 96)
        self.assertEqual(len({r["city"] for r in rows}), 8)
        self.assertTrue(all(len(row) == 11 for row in rows))

    def test_launcher_seeds_only_working_copy(self):
        with tempfile.TemporaryDirectory() as directory:
            work = pathlib.Path(directory)
            (work / "cpp/bin").mkdir(parents=True)
            (work / "data").mkdir()
            shutil.copy2(ROOT / "cpp/run.sh", work / "cpp/run.sh")
            shutil.copy2(BIN, work / "cpp/bin/solar_estimator")
            shutil.copy2(DATA, work / "data/weather_monthly.csv")
            # Run the launcher from outside its project directory.
            launch = ["bash", str(work / "cpp/run.sh")]
            result = subprocess.run(
                launch + ["--test"], cwd=ROOT, text=True, capture_output=True, timeout=5,
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            working_file = work / "cpp/runtime/weather_monthly.csv"
            self.assertEqual(working_file.read_bytes(), DATA.read_bytes())
            # Relaunch must not silently replace a user's edited import file.
            working_file.write_text("custom user data\n")
            result = subprocess.run(
                launch + ["--test"], cwd=ROOT, text=True, capture_output=True, timeout=5,
            )
            self.assertEqual(result.returncode, 0)
            self.assertEqual(working_file.read_text(), "custom user data\n")
            self.assertEqual((work / "data/weather_monthly.csv").read_bytes(), DATA.read_bytes())
            result = subprocess.run(
                launch, input="7\n2\n\n0\n0\n", cwd=ROOT,
                text=True, capture_output=True, timeout=5,
            )
            self.assertEqual(result.returncode, 0)
            self.assertIn("WEATHER DATA EXPORTED", result.stdout)
            self.assertEqual(working_file.read_text(), "custom user data\n")
            self.assertEqual((work / "cpp/runtime/weather_export.csv").read_bytes(), DATA.read_bytes())
            self.assertEqual((work / "data/weather_monthly.csv").read_bytes(), DATA.read_bytes())


if __name__ == "__main__":
    unittest.main(verbosity=2)
