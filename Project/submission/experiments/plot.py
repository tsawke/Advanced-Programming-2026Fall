"""Plot the median resize time for each benchmark configuration."""

import argparse
import csv
import math
from pathlib import Path
from statistics import median
from xml.sax.saxutils import escape


def read_times(path):
    groups = {}  # Measurements by depth and dimensions
    with path.open(encoding="utf-8", newline="") as data:
        for row in csv.DictReader(data):  # Read named columns
            # Include both input and output sizes
            label = (f'{row["bit_depth"]}-bit   {row["input_width"]}×{row["input_height"]}'
                     f' → {row["output_width"]}×{row["output_height"]}')
            run = int(row["run"])  # Measured rounds start at one
            elapsed = float(row["time_ms"])  # Milliseconds per call
            timings = groups.setdefault(label, {})  # Group repetitions of one workload
            # Reject duplicates and invalid durations
            if run in timings or not math.isfinite(elapsed) or elapsed < 0:
                raise ValueError(f"Invalid or duplicate measurement for {label}, run {run}")
            timings[run] = elapsed
    # Require the full timing matrix
    if len(groups) < 6 or any(set(timings) != {1, 2, 3} for timings in groups.values()):
        raise ValueError("The chart needs all six configurations and all three measured runs.")
    # One median per workload
    return [(label, median(timings.values())) for label, timings in groups.items()]


def write_chart(rows, path):
    left, plot_width = 320, 420  # Label margin and maximum bar width
    height = 90 + 48 * len(rows)  # One band per workload
    scale = max(time for _, time in rows) or 1.0  # Avoid division by zero
    # Chart dimensions, heading and units
    svg = [f'<svg xmlns="http://www.w3.org/2000/svg" width="850" height="{height}" '
           f'viewBox="0 0 850 {height}" font-family="sans-serif" fill="#18262d">',
           '<rect width="100%" height="100%" fill="white"/>',
           '<text x="18" y="35" font-size="22">Single-thread nearest-neighbor resize time</text>',
           '<text x="18" y="61" font-size="14">Median in milliseconds across three measured runs</text>']
    for index, (label, value) in enumerate(rows):
        y = 80 + 48 * index  # Vertical row position
        width = value * plot_width / scale  # Proportional to the median
        # Label, bar and measured value
        svg.append(f'<text x="18" y="{y + 18}" font-size="16">{escape(label)}</text>')
        svg.append(f'<rect x="{left}" y="{y}" width="{width:.3f}" height="24" fill="#267982"/>')
        svg.append(f'<text x="{left + width + 8:.2f}" y="{y + 18}" font-size="15">{value:.3f}</text>')
    svg.append("</svg>")
    path.write_text("\n".join(svg) + "\n", encoding="utf-8")  # Preserve dimension symbols


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", type=Path)  # Raw timing records
    parser.add_argument("svg", type=Path)  # Scalable bar chart
    args = parser.parse_args()
    write_chart(read_times(args.csv), args.svg)  # Validate before writing
