"""Milestone 3 console edge cases; all files are generated in temp directories."""
import csv
import pathlib
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
BIN = ROOT / "cpp/bin/solar_estimator"
DATA = ROOT / "data/weather_monthly.csv"


def run(commands, folder):
    result = subprocess.run([str(BIN)], input=commands, text=True, cwd=folder,
                            capture_output=True, timeout=5)
    if result.returncode:
        raise RuntimeError(result.stderr)
    return result.stdout


class ValidationTests(unittest.TestCase):
    def test_eof_at_menu_and_mid_calculation(self):
        with tempfile.TemporaryDirectory() as d:
            for commands in ("", "1\n3\n", "2\n3\n2\n"):
                self.assertIn("Input ended. Goodbye!", run(commands, d))

    def test_full_token_parsing(self):
        with tempfile.TemporaryDirectory() as d:
            output = run("0xyz\n1\n3\n550oops\n550\n2.5\n10\nNaN\n34\n1\n\n0\n", d)
            self.assertEqual(output.count("That is not a number"), 4)
            self.assertIn("7926.30", output)

    def test_performance_ratio_recalculates_previous_result(self):
        with tempfile.TemporaryDirectory() as d:
            output = run("1\n3\n550\n10\n34\n1\n\n10\n-0.1\n1.1\n0.5\n\n3\n\n6\n\n0\n", d)
            self.assertIn("Performance ratio set to 0.500", output)
            self.assertIn("Annual energy: 4662.53", output)
            self.assertIn("Model         : Standard | PR 0.500", output)
            report = next(pathlib.Path(d).glob("solar_report_*.txt")).read_text()
            self.assertIn("Performance ratio : 0.500", report)
            self.assertIn("4662.53", report)

    def test_zero_pr_has_zero_output(self):
        with tempfile.TemporaryDirectory() as d:
            output = run("10\n0\n\n1\n3\n550\n10\n34\n1\n\n4\n\n5\n\n0\n", d)
            self.assertIn("Yearly output    : 0.00 kWh/year", output)
            self.assertIn("no unique energy optimum", output)

    def test_bad_csv_does_not_import(self):
        with DATA.open(newline="", encoding="utf-8") as file:
            valid = list(csv.DictReader(file))
        fields = list(valid[0])
        mutations = {
            "number suffix": {"peak_sun_hours": "4.51oops"},
            "fractional month": {"month": "1.5"},
            "duplicate month": {"month": "2"},
            "conflicting latitude": {"latitude": "33"},
            "conflicting longitude": {"longitude": "73"},
            "radiation mismatch": {"radiation_mj_m2_day": "2"},
            "cloud out of range": {"avg_cloud_cover": "101"},
            "missing cell": {"avg_temp_c": ""},
            "inconsistent period": {"period": "2024"},
            "inconsistent source": {"source": "Different source"},
            "nonfinite": {"peak_sun_hours": "nan"},
        }
        with tempfile.TemporaryDirectory() as d:
            path = pathlib.Path(d) / "weather_monthly.csv"
            for title, mutation in mutations.items():
                with self.subTest(title=title):
                    rows = [r.copy() for r in valid]
                    rows[0].update(mutation)
                    with path.open("w", newline="") as file:
                        writer = csv.DictWriter(file, fieldnames=fields)
                        writer.writeheader(); writer.writerows(rows)
                    output = run("7\n1\n\n0\n0\n", d)
                    self.assertIn("Import rejected:", output)
                    self.assertNotIn("Imported successfully", output)

    def test_minimal_csv_and_leap_calendar(self):
        with tempfile.TemporaryDirectory() as d:
            path = pathlib.Path(d) / "weather_monthly.csv"
            path.write_text("city,latitude,month,peak_sun_hours,period\n" +
                            "".join(f'"Test, City",30,{m},5,2024\n' for m in range(1, 13)))
            output = run("7\n1\n1\n\n0\n1\n9\n500\n4\n30\n1\n\n3\n\n0\n", d)
            self.assertIn("Optional columns not supplied", output)
            self.assertIn("Imported CSV: not provided | 2024", output)
            self.assertIn("3111.00", output)  # 2 kW * 5 h * .85 * 366
            self.assertIn("8.50 kWh/day", output)

    def test_csv_export_no_overwrite_and_unique_names(self):
        with tempfile.TemporaryDirectory() as d:
            folder = pathlib.Path(d)
            (folder / "weather_monthly.csv").write_text("custom")
            (folder / "weather_export.csv").write_text("prior export")
            output = run("7\n2\n\n2\n\n0\n0\n", d)
            self.assertIn("weather_export_2.csv", output)
            self.assertIn("weather_export_3.csv", output)
            self.assertEqual((folder / "weather_monthly.csv").read_text(), "custom")
            self.assertEqual((folder / "weather_export.csv").read_text(), "prior export")
            self.assertEqual((folder / "weather_export_2.csv").read_bytes(), DATA.read_bytes())

    def test_duplicate_report_no_overwrite(self):
        with tempfile.TemporaryDirectory() as d:
            run("9\n\n6\n\n6\n\n0\n", d)
            self.assertEqual(len(list(pathlib.Path(d).glob("solar_report_*.txt"))), 2)

    def test_import_rejection_preserves_active_profile(self):
        with tempfile.TemporaryDirectory() as d:
            folder = pathlib.Path(d)
            (folder / "weather_monthly.csv").write_bytes(DATA.read_bytes())
            (folder / "bad.csv").write_text("city,latitude,month,peak_sun_hours\nInvalid,30,1,9\n")
            output = run("7\n1\n3\n\n3\nbad.csv\n\n0\n1\n9\n550\n10\n34\n1\n\n0\n", d)
            self.assertIn("Import rejected", output)
            self.assertIn("Islamabad (imported)", output)
            self.assertIn("7926.30", output)


if __name__ == "__main__":
    unittest.main(verbosity=2)
