"""Run the basic acceptance cases against resize INPUT OUTPUT WIDTH HEIGHT."""

import argparse
from pathlib import Path
import struct
import subprocess
import tempfile


INPUTS = Path(__file__).resolve().parent / "inputs"  # Relative to this test file

# Display order, color triples in RGB
PIXELS = {
    "gray3": [[0, 96, 255], [40, 150, 220]],  # Dark, midtone and bright samples
    "color5": [
        # Primary colors expose swapped channels
        [(255, 0, 0), (0, 255, 0), (0, 0, 255), (251, 91, 3), (4, 17, 230)],
        [(12, 24, 48), (49, 211, 8), (95, 6, 193), (177, 110, 38), (219, 3, 101)],
        [(231, 72, 15), (77, 200, 160), (14, 54, 204), (56, 12, 119), (250, 242, 60)],
    ],
    "point": [[173]],  # Both axes have length one
    "column": [[(213, 10, 18)], [(9, 201, 27)], [(34, 66, 178)]],  # Single color column
    "row": [[8, 35, 77, 118, 162, 209, 240]],  # Single gray row
}

# Hand-calculated source columns and rows
CASES = [
    ("gray identity with offset and padding", "gray3", [0, 1, 2], [0, 1]),  # 11-byte gap
    ("color identity with row padding", "color5", [0, 1, 2, 3, 4], [0, 1, 2]),
    ("halfway tie on shrink", "gray3", [0, 2], [1]),  # Row 0.5 rounds to 1
    ("noninteger asymmetric resize", "color5", [0, 1, 1, 2, 3, 3, 4], [0, 2]),
    ("resize to one pixel", "color5", [2], [1]),  # Center of the source
    ("one pixel enlarged ninefold horizontally", "point", [0] * 9, [0] * 4),
    ("single column to wide image", "column", [0] * 11, [0, 2]),
    ("single row to tall image", "row", [1, 3, 5], [0] * 13),
]


def verify_bmp(path, name, columns, rows, input_file=False):
    """Check header fields and the expected bytes at each known pixel position."""
    data = path.read_bytes()
    if len(data) < 54 or data[:2] != b"BM":  # Minimum header and signature
        raise ValueError("missing BMP header")
    declared_size, offset = struct.unpack_from("<I4xI", data, 2)  # Skip four reserved bytes
    # Little-endian fields after the file header
    info_size, width, height, planes, depth, compression, image_size = struct.unpack_from(
        "<IiiHHII", data, 14
    )
    source = PIXELS[name]
    channels = 1 if isinstance(source[0][0], int) else 3  # Gray value or RGB triple
    # Match the expected geometry and encoding
    if (info_size, width, height, planes, depth, compression) != (
        40, len(columns), len(rows), 1, 8 * channels, 0
    ):
        raise ValueError("unexpected dimensions or pixel format")
    stride = (width * channels + 3) // 4 * 4  # Round up to four bytes
    min_offset = 1078 if channels == 1 else 54  # Include the grayscale palette
    # Allow omitted file size on input only
    valid_sizes = (0, len(data)) if input_file else (len(data),)
    # Check storage against the actual file length
    if (offset < min_offset or len(data) < offset + stride * height
            or declared_size not in valid_sizes or image_size not in (0, stride * height)):
        raise ValueError("inconsistent pixel offset or file size")
    if channels == 1:  # Validate the gray palette
        # Zero denotes the default 256 entries
        if struct.unpack_from("<I", data, 46)[0] not in (0, 256):
            raise ValueError("invalid grayscale palette count")
        for shade in range(256):
            start = 54 + 4 * shade  # Four bytes per entry
            if data[start:start + 3] != bytes([shade]) * 3:  # Ignore reserved byte
                raise ValueError("incorrect grayscale palette entry {}".format(shade))
    # Map expected display coordinates to file bytes
    for y, source_y in enumerate(rows):
        start = offset + (height - 1 - y) * stride  # Stored bottom row first
        for x, source_x in enumerate(columns):
            pixel = source[source_y][source_x]  # Hand-specified source pixel
            # Reverse RGB into file order for color
            expected = bytes([pixel]) if channels == 1 else bytes(reversed(pixel))
            index = start + x * channels  # Skip preceding pixels
            actual = data[index:index + channels]
            if actual != expected:  # Report the first differing sample
                raise ValueError("pixel ({}, {}): expected {}, got {}".format(
                    x, y, expected.hex(), actual.hex()))


def run_resize(exe, source, output, width, height, valid=True):
    # Run the public command with captured diagnostics
    result = subprocess.run(
        [str(exe), str(source), str(output), str(width), str(height)],
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=20
    )
    message = result.stdout.decode(errors="replace").strip()
    # Memory errors always fail the test
    if any(marker in message for marker in ("AddressSanitizer", "LeakSanitizer", "runtime error:")):
        raise ValueError(message)
    if valid and result.returncode != 0:  # Valid image must succeed
        raise ValueError("resize exited {}: {}".format(result.returncode, message))
    # Require a diagnostic and a controlled exit
    if not valid and (result.returncode <= 0 or not message):
        raise ValueError("expected rejection with a diagnostic; exit {}".format(result.returncode))


def basic_cases(exe, tmp):
    for number, (label, name, columns, rows) in enumerate(CASES):
        output = tmp / "valid_{}.bmp".format(number)  # Separate output for each case
        # Bind this case before yielding the check
        def check(name=name, columns=columns, rows=rows, output=output):
            run_resize(exe, INPUTS / (name + ".bmp"), output, len(columns), len(rows))
            verify_bmp(output, name, columns, rows)  # Compare every sample
        yield label, check

    # A twofold enlargement must be reversible
    def round_trip():
        enlarged, restored = tmp / "2x.bmp", tmp / "restored.bmp"
        run_resize(exe, INPUTS / "color5.bmp", enlarged, 10, 6)
        # Check every duplicated pixel before shrinking
        verify_bmp(enlarged, "color5", [0, 0, 1, 1, 2, 2, 3, 3, 4, 4], [0, 0, 1, 1, 2, 2])
        run_resize(exe, enlarged, restored, 5, 3)
        # Compare against the original color values
        verify_bmp(restored, "color5", list(range(5)), list(range(3)))
    yield "double size then restore original pixels", round_trip

    # One isolated defect per input
    corruptions = [
        ("wrong file signature", "color5", 0, b"ZZ"),
        ("truncated pixel row", "color5", -1, b""),  # Drop one byte
        ("negative input height", "color5", 22, struct.pack("<i", -3)),
        ("compressed pixels", "color5", 30, struct.pack("<I", 1)),
        ("offset inside grayscale palette", "gray3", 10, struct.pack("<I", 54)),
        ("small declared file size", "color5", 2, struct.pack("<I", 54)),
        ("nonidentity gray palette", "gray3", 54 + 4 * 96, bytes([95]) * 3),  # Only entry 96
        ("wrong info header size", "color5", 14, struct.pack("<I", 108)),
        ("two color planes", "color5", 26, struct.pack("<H", 2)),
        ("unsupported bit depth", "color5", 28, struct.pack("<H", 32)),
        ("incorrect gray palette count", "gray3", 46, struct.pack("<I", 128)),
    ]
    for number, (label, name, position, replacement) in enumerate(corruptions):
        source = bytearray((INPUTS / (name + ".bmp")).read_bytes())  # Start from a clean fixture
        if position == -1:
            source.pop()  # Truncate the last scanline
        else:
            source[position:position + len(replacement)] = replacement  # Patch one field
        path = tmp / "invalid_{}.bmp".format(number)
        path.write_bytes(source)  # Preserve the original fixture
        yield label, lambda path=path: run_resize(exe, path, tmp / "rejected.bmp", 2, 2, False)
    # Bad syntax, nonpositive sizes and overflow
    for width, height in [("0", "1"), ("2", "-1"), ("3x", "2"),
                          ("2147483647", "2147483647"), ("2147483648", "1")]:
        label = "reject target {} x {}".format(width, height)
        yield label, lambda w=width, h=height: run_resize(
            exe, INPUTS / "gray3.bmp", tmp / "rejected.bmp", w, h, False)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    # Select fixture validation or a full run
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("program", nargs="?", type=Path, help="path to resize executable")
    mode.add_argument("--fixtures-only", action="store_true", help="verify supplied input images")
    args = parser.parse_args()
    # Check inputs before testing any outputs
    for name, source in PIXELS.items():
        verify_bmp(INPUTS / (name + ".bmp"), name, range(len(source[0])), range(len(source)), True)
    print("Verified {} input BMP files.".format(len(PIXELS)))
    if args.fixtures_only:  # Skip executable checks
        return 0
    exe = args.program.resolve()  # Resolve before starting child processes
    if not exe.is_file():
        parser.error("executable not found: {}".format(exe))
    passed, failed = 0, 0
    with tempfile.TemporaryDirectory() as tmp:  # Discard generated files on exit
        for label, check in basic_cases(exe, Path(tmp)):
            try:
                check()
            # Keep running after a failed case
            except (OSError, ValueError, subprocess.TimeoutExpired) as exc:
                failed += 1
                print("FAIL  {}: {}".format(label, exc))
            else:
                passed += 1
                print("PASS  " + label)
    print("{} passed, {} failed.".format(passed, failed))
    return int(failed != 0)  # Propagate failure to Make


if __name__ == "__main__":
    raise SystemExit(main())
