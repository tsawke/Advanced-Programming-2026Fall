# Advanced Programming, Fall 2026

The [bitmap resizer](Project/submission/) reads grayscale and color images and compares several ways to enlarge or shrink them. Start with its [build instructions](Project/submission/README.md) and the [anonymized project report](Project/report.anonymized.md). The report compares image quality, test results and execution times.

## Try a sample on Linux

~~~sh
cd Project/submission
make
./build/resize tests/inputs/color5.bmp build/enlarged.bmp 240 144 bilinear
python3 tests/basic.py ./build/resize
~~~

[Labs](Labs/) contains exercises 04 through 14. The numbered Codes folders contain short examples from class.
