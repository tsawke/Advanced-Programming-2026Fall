"""Run the additional pixel-by-pixel acceptance tests for Bonus 8."""

import argparse
import math
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True  # Skip Python cache files
from basic import INPUTS, PIXELS, verify_bmp  # Reuse the basic file checks


# Five-bit RGB triples in display order
RGB555 = [
    [(31, 0, 0), (0, 31, 0), (0, 0, 31), (7, 19, 3), (29, 1, 16)],
    [(1, 2, 3), (4, 8, 16), (9, 14, 20), (30, 24, 4), (13, 7, 21)],
    [(2, 3, 4), (21, 13, 5), (18, 11, 6), (15, 16, 17), (31, 31, 31)],
]

# Input, target size, method, requested workers
MAPPING = [
    ("point", 1, 1, "nearest", None),  # Both axes fixed at zero
    ("gray3", 5, 49, "nearest", None),  # Row 24 falls just below 0.5
    ("column", 2, 19, "nearest", None),  # Repeat the only column
    ("row", 3, 22, "nearest", None),  # Repeat the only row
    ("gray3", 12, 8, "nearest", None),  # Fourfold on both axes
    ("gray3", 5, 7, "nearest", None),  # Unequal fractional scales
    ("gray3", 2, 3, "nearest", None),  # Shrink width, grow height
    ("color5", 3, 1, "nearest", None),  # Sample the middle row
    ("color5", 21, 1, "nearest", None),  # Wide output from five columns
    ("color5", 1, 23, "nearest", None),  # Tall output from three rows
    ("rgb555", 5, 3, "nearest", None),  # Reserved bit cleared on write
    ("rgb555", 9, 2, "nearest", None),  # Odd width with padding
    ("gray3", 7, 5, "parallel", 1),  # Single worker path
    ("color5", 7, 5, "parallel", 2),  # Uneven row division
    ("color5", 8, 7, "parallel", 4),  # Seven rows across four workers
    ("rgb555", 6, 2, "parallel", 8),  # Eight requested, two active
]

# Exact rational weights, rounded half up
INTERPOLATION = [
    ("bilinear", "gray3", [[0, 60, 156, 255], [10, 72, 161, 246],
                           [30, 97, 171, 229], [40, 109, 176, 220]]),
    # Check all color channels together
    ("bilinear", "color5", [[(58, 185, 5), (189, 75, 58)],
                            [(97, 167, 97), (125, 73, 92)]]),
    ("bilinear", "row", [[18, 82, 157, 228]]),
    # Fixed overlap-weighted reductions
    ("area", "gray3", [[54, 199]]),
    ("area", "color5", [[(111, 101, 11), (68, 69, 144), (136, 46, 118)],
                        [(122, 115, 59), (57, 72, 160), (182, 115, 81)]]),
    ("area", "row", [[29, 119, 216]]),
]


def mapped_axis(source, target):
    # Match the specified double-precision arithmetic
    scale = source / target  # Source units per output sample
    indices = []
    for x in range(target):
        fraction, whole = math.modf((x + 0.5) * scale - 0.5)  # Split the mapped center
        index = int(whole)  # Truncate toward zero
        if abs(fraction) >= 0.5:  # Round half ties away from zero
            index += 1 if fraction > 0 else -1
        indices.append(max(0, min(source - 1, index)))  # Clamp after rounding
    return indices


def compare_rows(path, depth, expected):
    data = path.read_bytes()
    width, height = len(expected[0]), len(expected)  # Shape from the expected grid
    if len(data) < 54 or data[:2] != b"BM":  # Reject incomplete headers
        raise ValueError("missing BMP header")
    # Verify size, planes, depth and compression
    if struct.unpack_from("<iiHHI", data, 18) != (width, height, 1, depth, 0):
        raise ValueError("incorrect output size or pixel format")
    offset = struct.unpack_from("<I", data, 10)[0]  # Actual start of pixels
    step = depth // 8  # Bytes per stored pixel
    stride = (width * step + 3) // 4 * 4  # Aligned row length
    if len(data) < offset + stride * height:  # Include the final row's padding
        raise ValueError("incomplete output")
    for y, row in enumerate(expected):
        for x, pixel in enumerate(row):
            # Bottom-up row offset plus column bytes
            pos = offset + (height - 1 - y) * stride + x * step
            if depth == 16:  # Compare packed RGB555 directly
                r, g, b = pixel
                want = struct.pack("<H", r << 10 | g << 5 | b)  # Bit 15 stays zero
            else:
                # Gray byte or blue-first triple
                want = bytes([pixel]) if depth == 8 else bytes(reversed(pixel))
            if data[pos:pos + step] != want:  # Report the first mismatched pixel
                raise ValueError("pixel ({}, {}): expected {}, got {}".format(
                    x, y, want.hex(), data[pos:pos + step].hex()))


def run_checked(arguments):
    # Capture output and bound each run
    result = subprocess.run([str(arg) for arg in arguments], stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, timeout=25)
    message = result.stdout.decode(errors="replace")
    # Check both status and sanitizer reports
    if result.returncode or any(s in message for s in ("AddressSanitizer", "LeakSanitizer", "runtime error:")):
        raise ValueError("exit {}: {}".format(result.returncode, message.strip()))


def cases(exe, clamp, tmp):
    # Nearest and parallel share expected coordinates
    for name, width, height, mode, threads in MAPPING:
        label = "{} {} {}x{}".format(name, mode, width, height)
        if threads:
            label += " threads={}".format(threads)  # Log the requested count
        # Bind the current parameters for deferred execution
        def check(name=name, w=width, h=height, mode=mode, threads=threads):
            out = tmp / "{}-{}-{}x{}-{}.bmp".format(name, mode, w, h, threads or 1)
            args = [exe, INPUTS / (name + ".bmp"), out, w, h, mode]
            if threads:  # Only parallel accepts a count
                args.append(threads)
            run_checked(args)
            source = RGB555 if name == "rgb555" else PIXELS[name]  # Use original channel values
            # Derive expected indices independently on both axes
            xs, ys = mapped_axis(len(source[0]), w), mapped_axis(len(source), h)
            if name == "rgb555":  # Use packed five-bit values
                compare_rows(out, 16, [[source[y][x] for x in xs] for y in ys])
            else:
                verify_bmp(out, name, xs, ys)  # Check palette and pixel data
        yield label, check
    # Compare weighted methods with fixed answers
    for mode, name, expected in INTERPOLATION:
        def check(mode=mode, name=name, expected=expected):
            out = tmp / "{}-{}.bmp".format(name, mode)
            run_checked([exe, INPUTS / (name + ".bmp"), out, len(expected[0]), len(expected), mode])
            # Preserve the input bit depth
            compare_rows(out, 24 if name == "color5" else 8, expected)
        yield "{} {} {}x{}".format(name, mode, len(expected[0]), len(expected)), check
    # Exercise out-of-range indices directly
    yield "direct clamp bounds and singleton", lambda: run_checked([clamp])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("program", type=Path)
    parser.add_argument("--clamp", type=Path, help="boundary-test executable (default: build sibling clamp)")
    args = parser.parse_args()
    exe = args.program.resolve()
    # Default to the matching boundary executable
    clamp = args.clamp.resolve() if args.clamp else exe.with_name("clamp" + exe.suffix)
    passed = failed = 0
    with tempfile.TemporaryDirectory() as folder:  # Isolate generated outputs
        for label, verify in cases(exe, clamp, Path(folder)):
            try:
                verify()
            # Keep a separate result for each failure
            except (OSError, ValueError, struct.error, subprocess.TimeoutExpired) as error:
                failed += 1
                print("FAIL  {}: {}".format(label, error))
            else:
                passed += 1
                print("PASS  " + label)
    # Report group totals and pass percentage
    print("Bonus 8: {} passed, {} failed, {:.1f}% pass rate.".format(
        passed, failed, 100 * passed / (passed + failed)))
    return int(failed != 0)  # Nonzero exit on any mismatch


if __name__ == "__main__":
    raise SystemExit(main())
