"""Analyses the experiment: how accurate is the sensor on different surfaces?

Reads data/measurements.csv (written by logger.py) and, for every surface,
calculates the average error, the largest error and how often there was no echo.
The summary is saved to docs/results.json so the project web page can show it.

Usage:
    python tools/analyze.py
"""
import csv
import json
import pathlib
import statistics
from collections import defaultdict


def summarize(rows):
    groups = defaultdict(list)
    for row in rows:
        groups[row["surface"]].append(row)

    summary = []
    for surface, items in sorted(groups.items()):
        valid = [r for r in items if float(r["measured_cm"]) > 0]
        errors = [abs(float(r["measured_cm"]) - float(r["true_cm"])) for r in valid]
        summary.append({
            "surface": surface,
            "samples": len(items),
            "no_echo_percent": round(100 * (len(items) - len(valid)) / len(items), 1),
            "mean_error_cm": round(statistics.mean(errors), 2) if errors else None,
            "max_error_cm": round(max(errors), 2) if errors else None,
        })
    return summary


def main():
    root = pathlib.Path(__file__).resolve().parent.parent
    with (root / "data" / "measurements.csv").open() as f:
        rows = list(csv.DictReader(f))
    summary = summarize(rows)

    print(f"{'surface':<12}{'samples':>8}{'no echo %':>11}{'mean err':>10}{'max err':>9}")
    for s in summary:
        print(f"{s['surface']:<12}{s['samples']:>8}{s['no_echo_percent']:>11}"
              f"{str(s['mean_error_cm']):>10}{str(s['max_error_cm']):>9}")

    (root / "docs" / "results.json").write_text(json.dumps(summary, indent=2))
    print("Saved docs/results.json")


if __name__ == "__main__":
    main()
