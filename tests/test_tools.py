"""Tests for the data tools. Run: python3 -m unittest discover tests"""
import csv
import pathlib
import sys
import tempfile
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent / "tools"))

from analyze import summarize  # noqa: E402
from logger import FIELDS, append_row, parse_line  # noqa: E402


class ParseLineTest(unittest.TestCase):
    def test_valid_log_line(self):
        self.assertEqual(
            parse_line("LOG,3,15234,29.8,SLOW DOWN\r\n"),
            {"sample": 3, "time_ms": 15234, "measured_cm": 29.8, "zone": "SLOW DOWN"},
        )

    def test_no_echo_line(self):
        self.assertEqual(parse_line("LOG,1,900,-1.0,NO ECHO")["measured_cm"], -1.0)

    def test_other_lines_are_ignored(self):
        self.assertIsNone(parse_line("HEADER,sample,time_ms,distance_cm,zone"))
        self.assertIsNone(parse_line(""))
        self.assertIsNone(parse_line("garbage"))


class AppendRowTest(unittest.TestCase):
    def test_header_written_once(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = pathlib.Path(tmp) / "sub" / "m.csv"
            row = dict.fromkeys(FIELDS, "x")
            append_row(path, row)
            append_row(path, row)
            lines = path.read_text().splitlines()
            self.assertEqual(lines[0], ",".join(FIELDS))
            self.assertEqual(len(lines), 3)


class SummarizeTest(unittest.TestCase):
    def test_errors_and_no_echo(self):
        rows = [
            {"surface": "cardboard", "true_cm": "30", "measured_cm": "31"},
            {"surface": "cardboard", "true_cm": "30", "measured_cm": "29"},
            {"surface": "mirror", "true_cm": "30", "measured_cm": "-1.0"},
            {"surface": "mirror", "true_cm": "30", "measured_cm": "34"},
        ]
        result = {s["surface"]: s for s in summarize(rows)}
        self.assertEqual(result["cardboard"]["mean_error_cm"], 1.0)
        self.assertEqual(result["cardboard"]["no_echo_percent"], 0.0)
        self.assertEqual(result["mirror"]["no_echo_percent"], 50.0)
        self.assertEqual(result["mirror"]["max_error_cm"], 4.0)

    def test_surface_with_only_no_echo(self):
        rows = [{"surface": "foam", "true_cm": "20", "measured_cm": "-1"}]
        self.assertIsNone(summarize(rows)[0]["mean_error_cm"])


if __name__ == "__main__":
    unittest.main()
