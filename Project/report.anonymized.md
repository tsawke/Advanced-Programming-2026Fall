# Advanced Programming - 2026Fall - Project

**Image Resizing from Scratch**

**Name:** Anonymous

**Student ID:** Redacted

**Course:** CS219 Advanced Programming

**Date:** Dec 5, 2026

![The 15 pixels of the color test image](report-assets/color-input.png)

*The $5\times3$ input image. Each block represents one pixel.*

---

## 1. Program Design

Take the image above as an example. It has 5 columns and 3 rows. Suppose we want to enlarge it to $10\times6$. With nearest-neighbor interpolation, each input pixel corresponds to a $2\times2$ block in the output. If we change the output size to $7\times2$, some columns are repeated and one row is skipped. We can use the same function in both cases by finding the source position of each output pixel.

The program reads a Windows bitmap (BMP) file, resizes the image and writes the result to another BMP file. The three steps use the same `Image` structure.

*Main functions and their inputs and outputs.*

| Function | Input | Output |
| --- | --- | --- |
| `readBmp` | Input file path | An image with the top row stored first |
| `resizeNearest` | Source image, new width and new height | A new image of the specified size |
| `writeBmp` | Output file path and resized image | A BMP file with the original bit depth |

*Listing 1. The `Image` structure in `src/image.h`.*

```cpp
struct Image{
    int width;  // Pixels per row
    int height;  // Rows in display order
    int channels;  // 1 for gray, 3 for color
    // Top-down rows, no padding
    std::vector<unsigned char> pixels;  // Gray or interleaved B, G, R
    int bitDepth = 0;  // File depth, 0 infers 8 or 24
};
```

Here, `channels` gives the number of bytes per pixel in memory, and `bitDepth` gives the number of bits per pixel in the file. For example, a 16-bit color pixel takes two bytes in the file. After decoding, it takes three bytes in memory, one each for blue, green and red. So the resizing functions can process 16-bit and 24-bit color images in the same way.

The resizing function reads the input through a `const` reference and writes the result to a separate vector. Several output pixels may use the same input pixel, so we need to keep the original value throughout the calculation. Each `Image` owns its vector. When the image goes out of scope, the vector releases the memory, including when an exception occurs.

All paths below are relative to the directory containing the `Makefile`. The first command builds the C++11 program. The second gives the $7\times2$ example above. The last two arguments are the output width and height. Omitting the method selects nearest neighbor.

```sh
make
./build/resize tests/inputs/color5.bmp build/resized.bmp 7 2
```

```text
nearest: 5 x 3 -> 7 x 2, 24-bit BMP
```

## 2. Reading a BMP File

For the BMP files used here, the file header takes 14 bytes and the information header takes another 40 bytes. The offsets below start from byte 0.

*Fields checked before reading the pixels.*

| Byte offset | Field | Check |
| --- | --- | --- |
| 0, 2, 10 | Signature, file size, pixel offset | The signature is `BM`. All rows must fit in the file and within the declared size if it is nonzero. |
| 14, 18, 22 | Information header size, width, height | The header size is 40 bytes. Both dimensions are positive. |
| 26, 28, 30 | Planes, bits per pixel, compression | There is one plane. The depth is 8, 16 or 24 bits. A compression value of 0 means the pixels are uncompressed. |
| 46, 54 | Number of palette entries, start of palette | For an 8-bit image, the count is 0 or 256. In both cases, the file must contain all 256 gray levels. |

BMP stores each multibyte integer in little-endian order. For example, if the two bytes are `18 00` in hexadecimal, the value is $0x18+0x00\times256=24$. In `getLE`, byte $i$ is shifted to the left by $8i$ bits. Reading the fields this way also avoids any padding the compiler may add to a C++ structure.

*Listing 2a. Reading a little-endian integer in `src/bmp.cpp`.*

```cpp
uint32_t getLE(const unsigned char* bytes, int count){
    uint32_t value = 0;
    for (int i = 0; i < count; ++i){
        value |= static_cast<uint32_t>(bytes[i]) << (8 * i);
    }
    return value;
}
```

For an 8-bit BMP, each pixel stores an index into the palette. We can use the index $i$ directly as the gray value only when entry $i$ has blue, green and red values $(i,i,i)$. The fourth byte is reserved.

The reader compares the end of the last padded row with the actual file length. If the header specifies a nonzero file size, that size must cover all the rows and fit in the file. For uncompressed data, the declared image size can be zero or the exact number of bytes in the padded rows.

*Listing 2b. Checking the pixel range before allocating the image in `readBmp`.*

```cpp
const uint64_t entries = depth == 8 ? 256 : used;
const uint64_t end = offset + layout.diskBytes;
if (offset < 54 + 4 * entries || length < 0 || end > uint64_t(length) ||
    (size && (size < end || size > uint64_t(length))) ||
    (imageSize && imageSize != layout.diskBytes)){
    throw runtime_error("Invalid BMP offset, file size or pixel data length.");
}
if (depth == 8) readPalette(in);
in.seekg(offset);
```

For `gray3.bmp`, the two headers and the palette take

$$
14+40+256\times4=1078\ \text{bytes}.
$$

There are 11 more bytes before the first pixel. Therefore, the pixel data starts at byte $1078+11=1089$. Reading from byte 1078 would treat the extra bytes as pixels. The program uses `bfOffBits`, the pixel offset stored at byte 10, to locate the first row.

## 3. Row Padding and Pixel Order

Each row in a BMP file takes a multiple of 4 bytes. For example, a row of 5 pixels in a 24-bit image takes $5\times3=15$ bytes for the colors and one more byte for padding. The distance between the starts of two consecutive rows is called the stride. Here, the stride is 16 bytes.

For 8-bit and 24-bit images, the row size and the location of a channel in memory are calculated as follows. The division is integer division.

```text
rowBytes = width * bytesPerPixel
fileStride = ((rowBytes + 3) / 4) * 4
rowInMemory = height - 1 - rowInFile
byteInImage = (rowInMemory * width + x) * channels + channel
```

Since the height is positive, the first row read from the file goes to row `height - 1` in memory. The temporary row includes padding. Only the pixel bytes go into the vector.

*Listing 3a. Reading one full scanline at a time in `src/bmp.cpp`.*

```cpp
for (int y = image.height - 1; y >= 0; --y){
    readBytes(in, row.data(), row.size());
    unsigned char* dest = image.pixels.data() + y * layout.rowBytes;
    if (depth == 16) unpack555(row.data(), dest, image.width);
    else copy_n(row.data(), static_cast<size_t>(layout.rowBytes), dest);
}
```

For `gray3.bmp`, the width is 3 and the height is 2. Each row takes 4 bytes, so the last byte is at offset $1089+2\times4-1=1096$.

*Table 1. The eight bytes starting at offset 1089 in `gray3.bmp`.*

| `gray3.bmp` | First stored value | Second | Third | Padding |
| --- | --- | --- | --- | --- |
| File row 0 (bottom) | 40 | 150 | 220 | 183 |
| File row 1 (top) | 0 | 96 | 255 | 183 |

The last byte of each row, 183, is padding. After dropping both padding bytes and reversing the row order, we get `[0, 96, 255, 40, 150, 220]`. Thus the top-left pixel is 0 and the bottom-left pixel is 40.

For a color image, the three channels are stored in blue, green, red (BGR) order. The program copies all three bytes together. For example, a red pixel has the bytes `00 00 FF` in hexadecimal.

*Listing 3b. Writing one row in `src/bmp.cpp`.*

```cpp
if (depth == 16) pack555(src, row.data(), image.width);
else copy_n(src, static_cast<size_t>(layout.rowBytes), row.data());
out.write(reinterpret_cast<const char*>(row.data()),
          static_cast<streamsize>(row.size()));
```

When writing the image, the program starts from the last row in memory. It fills the pixel part of a zero-initialized row buffer and writes the whole row. This leaves the padding bytes equal to 0. For an 8-bit image, it also writes a new 256-entry grayscale palette.

Resizing `gray3.bmp` to its original size gave the two file rows `40 150 220 0` and `0 96 255 0` in decimal. All six gray values stayed the same. The new file has $1078+2\times4=1086$ bytes because the writer omits the 11-byte gap. For `color5.bmp`, the first three pixels of the top row were `00 00 FF`, `00 FF 00` and `FF 00 00` in hexadecimal. They appear red, green and blue in that order.

## 4. Nearest-Neighbor Interpolation

Let $S$ and $D$ be the source and destination widths. Number the columns starting from 0. The center of output column $d$ is $d+0.5$ pixels from the left edge. Multiplying by $S/D$ gives its position in the source image. Since the center of source pixel 0 is at 0.5, subtract 0.5 to get the source coordinate.

$$
u=(d+0.5)\frac{S}{D}-0.5.
$$

The same calculation applies to the height. The width and height can have different scale factors.

*Listing 4a. Mapping an output coordinate to a source index in `src/resize.cpp`.*

```cpp
double sourceCenter(int destination, double scale){
    return (destination + 0.5) * scale - 0.5;
}

int nearest(int destination, double scale, int length){
    return clampIndex(lround(sourceCenter(destination, scale)), length);
}
```

After mapping both axes, the program multiplies the pixel index by the number of channels to get a byte offset. In `copyPixel`, the first byte is either the gray value or the blue channel. Only color images have the other two bytes.

*Listing 4b. Pixel addressing and channel copying in `src/resize.cpp`.*

```cpp
size_t pixelOffset(const Image& image, int x, int y){
    return (size_t(y) * image.width + x) * image.channels;
}

void copyPixel(const unsigned char* src, unsigned char* dst, int channels){
    dst[0] = src[0];
    if (channels == 3){
        dst[1] = src[1];
        dst[2] = src[2];
    }
}
```

For example, when the width changes from 5 to 7, output column 2 maps to

$$
u=(2+0.5)\frac{5}{7}-0.5=\frac{9}{7}\approx1.29.
$$

Therefore, column 2 takes its value from source column 1.

*Table 2. Source columns for a change in width from 5 to 7.*

| Target x | 0 | 1 | 2 | 3 | 4 | 5 | 6 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Source position | −0.14 | 0.57 | 1.29 | 2.00 | 2.71 | 3.43 | 4.14 |
| Chosen source x | 0 | 1 | 1 | 2 | 3 | 3 | 4 |

For the $5\times3$ to $7\times2$ test, the two source row coordinates are 0.25 and 1.75. After rounding, we use rows 0 and 2. So the middle row is skipped.

### Boundary Conditions

The program first rounds the coordinate with `lround`. If the result is outside $[0,S-1]$, `clampIndex` returns the closer endpoint. Both indices are checked before the program calculates the pixel address.

*Listing 5. Boundary mapping in `src/resize.cpp`.*

```cpp
int clampIndex(long index, int length){
    if (length <= 0){
        throw invalid_argument("Cannot map an index into an empty dimension.");
    }
    if (index < 0){
        return 0;
    }
    return index >= length ? length - 1 : static_cast<int>(index);
}
```

For $S=5$, the indices $-1,0,4,5$ map to $0,0,4,4$, respectively. For $S=1$, the only valid index is 0. Therefore, all 11 columns in the $1\times3$ to $11\times2$ test use source column 0.

## 5. Basic Tests

Consider reducing the $3\times2$ grayscale image in Table 1 to $2\times1$. The two source column coordinates are 0.25 and 1.75. The source row coordinate is exactly 0.5, so `lround` selects row 1. From Table 1, the expected output is `[40, 220]`. Truncating the row coordinate would select row 0 and give `[0, 255]`.

The basic tests use the original pixel values and the expected source rows and columns. For each output, `tests/basic.py` checks the header and compares every pixel with its expected value.

*The nine valid image cases in `make test`.*

| Input | Size change | What the test checks |
| --- | --- | --- |
| `gray3` | 3 × 2 → 3 × 2 | Pixel offset, palette, padding and row order |
| `color5` | 5 × 3 → 5 × 3 | Channel order and one padding byte per row |
| `gray3` | 3 × 2 → 2 × 1 | Rounding at 0.5 |
| `color5` | 5 × 3 → 7 × 2 | Different horizontal and vertical scale factors |
| `color5` | 5 × 3 → 1 × 1 | Selection of the center pixel |
| `point` | 1 × 1 → 9 × 4 | Repeating one pixel in both directions |
| `column` | 1 × 3 → 11 × 2 | A source with only one column |
| `row` | 7 × 1 → 3 × 13 | A source with only one row |
| `color5` | 5 × 3 → 10 × 6 → 5 × 3 | Recovery of the original pixels |

In the last case, each pixel becomes a $2\times2$ block. When the image is reduced to its original size, the four pixels in each block have the same color. The test checked the enlarged image first. It then compared all 45 restored channel bytes with the original values. The following lines are from `evidence/tests.txt`.

```text
Boundary mapping: 7 of 7 passed
PASS  gray identity with offset and padding
PASS  color identity with row padding
PASS  noninteger asymmetric resize
PASS  one pixel enlarged ninefold horizontally
PASS  double size then restore original pixels
25 passed, 0 failed.
```

All nine image tests and the 16 invalid-input tests passed. The seven direct calls to `clampIndex` also gave the expected results.

![Linux terminal showing 16-bit resizing and both test suites](report-assets/tests.png)

*Linux output for a 16-bit image and the two test suites. The full screenshot is in `evidence/terminal.png`.*

## 6. Invalid Inputs and Memory Safety

For `gray3.bmp`, the pixel data starts at byte 1089 and takes 8 bytes. Therefore, the file must have at least 1097 bytes. Removing the last byte makes the file incomplete even if the header still gives the original size.

The program checks the actual file length before allocating the image. It uses 64-bit integers for the products involving the width, height and number of channels. The output file size must also fit in the 32-bit size field of the BMP header.

*Listing 6. Checking the output size before allocating the pixel buffer.*

```cpp
const uint64_t fileRow = uint64_t(width) * (depth / 8);
const uint64_t stride = ((fileRow + 3) / 4) * 4;
const uint64_t header = depth == 8 ? 1078 : 54;
if (header + stride * height > numeric_limits<uint32_t>::max()){
    throw length_error("Target image exceeds the BMP file size limit.");
}
```

*Examples from the 16 invalid-input tests.*

| Invalid input | Reason for rejection |
| --- | --- |
| Missing last byte | The last row extends past the end of the file. |
| Pixel offset inside the palette | Part of the palette would be read as pixels. |
| Palette entry 96 equal to (95, 95, 95) | Index 96 would represent gray level 95. |
| Negative height or compressed data | The reader expects bottom-up, uncompressed rows. |
| Width `3x`, zero or a negative dimension | Both dimensions must be positive decimal integers. |
| Width and height both equal to 2,147,483,647 | The output file size exceeds the 32-bit limit. |

The argument parser calls `strtol`. It rejects leftover characters, a conversion overflow or a value outside the range from 1 to `INT_MAX`. The two dimensions in the last row both fit in an `int`, so they pass this first check. The file size check in Listing 6 then rejects the request before allocation.

```text
Error: Target image exceeds the BMP file size limit.
```

The program also checks the vector's maximum size. If memory allocation still fails, `std::bad_alloc` reaches the exception handler in `main`, which prints a diagnostic and returns 1. The vectors release their own storage. Pointers to a row are used only while its vector is alive and stays the same size. The tests require a diagnostic and a positive exit code for invalid input, so a process killed by a signal fails the test.

Section 14 gives the memory-check results for the basic and additional tests.

## 7. Single-Thread Performance Experiment

The time for one resize depends on both the number of output pixels and the number of channels copied for each pixel. To compare grayscale and color images, keep the input and output sizes the same. To compare two reduction factors, use the same input image and change the output size.

The benchmark generates the input in memory. For channel $c$ of pixel $(x,y)$, the value is $(13x+17y+31c)\bmod 256$. This gives the same input every time a case is repeated.

In Table 3, S, M and L stand for small, medium and large inputs. The number gives the scale factor. The suffixes g and c stand for grayscale and color. For Mmix, the width and height have different scale factors.

*Table 3. Input and output sizes for single-thread nearest-neighbor resizing. Depth is in bits per pixel.*

| Case | Depth | Input size | Output size | Scale (x, y) |
| --- | --- | --- | --- | --- |
| S2 | 8 | 256 × 192 | 512 × 384 | 2, 2 |
| M2g | 8 | 1,024 × 768 | 2,048 × 1,536 | 2, 2 |
| M2c | 24 | 1,024 × 768 | 2,048 × 1,536 | 2, 2 |
| Mmix | 8 | 1,024 × 768 | 1,536 × 960 | 1.5, 1.25 |
| L½ | 8 | 3,072 × 2,304 | 1,536 × 1,152 | 0.5, 0.5 |
| L¼ | 8 | 3,072 × 2,304 | 768 × 576 | 0.25, 0.25 |

*Listing 7. Timing one call to `resizeNearest` in `experiments/bench.cpp`.*

```cpp
const auto start = chrono::steady_clock::now();
const Image output = resizeNearest(input, test.targetWidth, test.targetHeight);
const auto finish = chrono::steady_clock::now();
```

Run `make bench` to generate `build/timings.csv`, `build/timings.svg` and `build/speedups.csv`. The measurements used in this report are in `experiments/`. For each single-thread case, the program runs once to warm up and then three more times for measurement. The clock starts just before calling `resizeNearest` and stops as soon as it returns. The function allocates the output buffer, so this time is included. The program prepares the input before starting the clock and checks the output after stopping it. File reading and writing are outside the timed interval.

### Test Environment

The tests ran on CentOS Stream 9 with Linux 5.14.0. The processor was an AMD EPYC 7A23. The operating system reported one socket, 8 cores and one thread per core, giving 8 logical processors in the virtual machine. The hardware details are in `evidence/environment.txt`. All versions were compiled with the GNU Compiler Collection (GCC) 11.5.0 and the same options, `-std=c++11 -O2 -Wall -Wextra -pedantic -pthread`.

## 8. Performance Results

*Table 4. Time per resize in milliseconds (ms). The raw data is in `experiments/timings.csv`.*

| Case | Run 1 | Run 2 | Run 3 | Median |
| --- | --- | --- | --- | --- |
| S2 | 0.421036 | 0.296314 | 0.263223 | 0.296314 |
| M2g | 5.438965 | 3.778551 | 3.670610 | 3.778551 |
| M2c | 6.371107 | 5.670717 | 5.352013 | 5.670717 |
| Mmix | 1.697392 | 1.649591 | 1.619441 | 1.649591 |
| L½ | 2.078968 | 2.057658 | 2.080668 | 2.078968 |
| L¼ | 0.553917 | 0.529238 | 0.527097 | 0.529238 |

For each row, sort the three measurements and take the middle one. For example, the three times for M2g in increasing order are 3.670610, 3.778551 and 5.438965 ms. Therefore, the median is 3.778551 ms.

![Median time per single-thread resize call in milliseconds](report-assets/timings.png)

*Figure 1. Median time for the six cases in Table 3.*

### (i) Number of channels

M2g and M2c both resize a $1024\times768$ image to $2048\times1536$. Each output pixel takes one byte for grayscale and three bytes for color. Let $t$ denote the median time per call.

$$
\frac{t_{\mathrm{color}}}{t_{\mathrm{gray}}}
=\frac{5.670717}{3.778551}\approx 1.50.
$$

So the color image took about 50% more time. Only the number of bytes copied per pixel triples. The program still looks up one source position per output pixel.

### (ii) Output size

The two large cases use the same $3072\times2304$ input. Reducing both dimensions by half gives $1536\times1152$ pixels. Reducing both to one quarter gives $768\times576$ pixels.

$$
\frac{1536\times1152}{768\times576}=4,\qquad
\frac{2.078968}{0.529238}\approx 3.93.
$$

The first output has four times as many pixels and takes about 3.93 times as long. The quarter-size case also took less time than M2g, even though its input was larger. It produces only 442,368 output pixels, while M2g produces 3,145,728.

## 9. Bonus 1 - Bilinear Interpolation

Nearest neighbor picks one pixel. Thus, when two adjacent pixels are red and green, the enlarged image changes directly from red to green. Bilinear interpolation uses the four pixels around the mapped position and gives more weight to the closer ones.

Let $(u,v)$ be the source position. Set $x_0=\lfloor u\rfloor$, $y_0=\lfloor v\rfloor$, $a=u-x_0$ and $b=v-y_0$. For one channel, let $P_{00},P_{10},P_{01},P_{11}$ be the values at the top left, top right, bottom left and bottom right, respectively. First interpolate along each row. Then interpolate between the two rows.

$$
\begin{aligned}
P_{\mathrm{top}}&=(1-a)P_{00}+aP_{10},\\
P_{\mathrm{bottom}}&=(1-a)P_{01}+aP_{11},\\
P&=(1-b)P_{\mathrm{top}}+bP_{\mathrm{bottom}}.
\end{aligned}
$$

The program keeps the fractional coordinate until the last step. For an axis of length $S$ resized to $D$, the formula in Section 4 can be written as

$$
u=\frac{(2d+1)S-D}{2D}.
$$

*Listing 8a. The two neighbors and the fractional weight in `LinearSample`.*

```cpp
const int64_t unit = 2LL * dstLength;
const int64_t center = (2LL * dst + 1) * srcLength - dstLength;
const long base = center < 0 ? -1L : static_cast<long>(center / unit);
first = clampIndex(base, srcLength);
second = clampIndex(base + 1, srcLength);
fraction = center - base * unit;
```

Here, `center` is the numerator and `unit` is the denominator. For a negative $u$, we have $-0.5<u<0$, so $\lfloor u\rfloor=-1$. Both neighbors then map to the first pixel. The weight still uses the original `base`. For a horizontal sample, $a$ is `col.fraction / unitX` in real arithmetic. The same rule gives $b$ in the vertical direction.

*Listing 8b. Combining the four samples for one channel in `resizeBilinear`.*

```cpp
const int64_t upper = (unitX - col.fraction) * input.pixels[tl + c]
                    + col.fraction * input.pixels[tr + c];
const int64_t lower = (unitX - col.fraction) * input.pixels[bl + c]
                    + col.fraction * input.pixels[br + c];
const int64_t sum = (unitY - row.fraction) * upper + row.fraction * lower;
output.pixels[dst + c] = roundedByte(sum / totalWeight);
```

In the code, `unitX` and `unitY` are twice the output width and height, respectively. The four offsets `tl`, `tr`, `bl` and `br` refer to the clamped neighbors. The loop runs once for gray and three times for color. The sum of the four integer weights is `unitX * unitY`. Dividing by this value in `long double` gives the interpolated value. `roundedByte` applies `lround` once, clamps the result to $[0,255]$ and converts it to an unsigned byte.

```sh
./build/resize tests/inputs/color5.bmp build/near.bmp 240 144
./build/resize tests/inputs/color5.bmp build/linear.bmp 240 144 bilinear
```

![Nearest-neighbor blocks and bilinear transitions for the same color image](report-assets/bilinear.png)

*Figure 2. The same $5\times3$ image enlarged to $240\times144$.*

Both axes were enlarged by 48. For output pixel $(47,24)$, the source position is $(47/96,1/96)$. Nearest neighbor selects the red pixel at $(0,0)$. Applying the four weights gives red, green and blue (RGB) values of about $(129.11,124.75,0.30)$.

The pixel in `evidence/enlarge-nearest.bmp` was $(255,0,0)$, and the one in `evidence/enlarge-bilinear.bmp` was $(129,125,0)$. These agree with the calculation. Figure 2 shows the same effect along the other edges. Nearest neighbor keeps sharp blocks of color, while bilinear interpolation gives smoother transitions.

## 10. Bonus 2 - Area Averaging

Suppose we reduce a row of 7 pixels to 3 pixels. Each output pixel covers $7/3$ input pixels. For the row `[8, 35, 77, 118, 162, 209, 240]`, the first output pixel covers all of the first two pixels and one third of the third pixel. Its value before rounding is

$$
\frac{8+35+\frac{1}{3}\times77}{7/3}
=\frac{206}{7}\approx29.43.
$$

Therefore, the first value is 29. Applying the same calculation to the other two intervals gives `[29, 119, 216]`.

In general, output position $d$ covers $[dS/D,(d+1)S/D)$ along one axis. Multiply both endpoints by $D$. The interval becomes $[dS,(d+1)S)$, and each source pixel has width $D$ in these units. Now all the endpoints are integers.

In `Footprint`, `start` and `stop` are the scaled endpoints and `unit` is $D$. The first source cell is $\lfloor\mathrm{start}/D\rfloor$. The last one is $\lfloor(\mathrm{stop}-1)/D\rfloor$. Subtracting 1 excludes a cell that only touches the right endpoint.

*Listing 9a. Length of the overlap with one source cell in `src/resize.cpp`.*

```cpp
int64_t overlap(int cell) const{
    const int64_t left = int64_t(cell) * unit;
    return min(stop, left + unit) - max(start, left);
}
```

For a two-dimensional image, multiply the horizontal and vertical overlaps. Each target interval has length $S$ in the scaled units, so the total area is the source width times the source height. The program uses this area as `totalWeight`. Each output dimension must be at most the corresponding input dimension.

*Listing 9b. Accumulating the area-weighted sum for one output pixel in `resizeArea`.*

```cpp
long double sums[3] = {};
for (int sy = rows.first(); sy < rows.end(); ++sy){
    const int64_t weightY = rows.overlap(sy);
    for (int sx = cols.first(); sx < cols.end(); ++sx){
        const int64_t weight = weightY * cols.overlap(sx);
        const size_t src = pixelOffset(input, sx, sy);
        for (int c = 0; c < input.channels; ++c){
            sums[c] += static_cast<long double>(weight) * input.pixels[src+c];
        }
    }
}
const size_t dst = pixelOffset(output, x, y);
for (int c = 0; c < input.channels; ++c){
    output.pixels[dst+c] = roundedByte(sums[c] / totalWeight);
}
```

Each channel has its own sum. The program rounds the final mean and clamps it to $[0,255]$. For the seven-pixel example above, the actual three output bytes were `29 119 216`, which match the expected values.

```sh
./build/resize tests/inputs/stripes.bmp build/near-small.bmp 27 16
./build/resize tests/inputs/stripes.bmp build/area.bmp 27 16 area
```

![Source stripes, nearest-neighbor reduction and area-weighted reduction](report-assets/area.png)

*Figure 3. Reducing a $128\times64$ stripe pattern to $27\times16$. The pixels are enlarged for display.*

In Figure 3, the source columns alternate between black and white. The first output column covers $128/27$ input columns, including two full white columns. Its expected gray value is $255\times2/(128/27)\approx107.58$, which rounds to 108. Nearest neighbor picks column 2, which is black.

The first output values were 0 in `evidence/shrink-nearest.bmp` and 108 in `evidence/shrink-area.bmp`. The nearest-neighbor image has only two levels, 0 and 255. Skipping different numbers of source columns creates the uneven stripes in the middle image. This effect is called aliasing. Area averaging reduces the contrast of these false stripes. The output has 21 gray levels ranging from 108 to 147.

## 11. Bonus 3 - 16-Bit BMP Images

For an uncompressed 16-bit BMP (`biBitCount = 16`, `biCompression = 0`), the program reads each RGB555 pixel as two little-endian bytes. Blue uses bits 0–4, green uses bits 5–9 and red uses bits 10–14. Bit 15 is reserved. To read a channel, shift its five bits to the right and keep the lowest five bits with `& 31`.

*Listing 10a. Reading one RGB555 pixel in `src/bmp.cpp`.*

```cpp
const uint32_t word = getLE(row, 2);
for (int c = 0; c < 3; ++c){
    const uint32_t channel = (word >> (5 * c)) & 31;
    dest[c] = static_cast<unsigned char>((channel * 255 + 15) / 31);
}
```

A five-bit channel ranges from 0 to 31, while an eight-bit channel ranges from 0 to 255. For example, if the original value is 7, we get

$$
\left\lfloor\frac{7\times255+15}{31}\right\rfloor=58.
$$

When writing the pixel back, we get

$$
\left\lfloor\frac{58\times31+127}{255}\right\rfloor=7.
$$

*Listing 10b. Writing one RGB555 pixel in `src/bmp.cpp`.*

```cpp
uint32_t word = 0;
for (int c = 0; c < 3; ++c){
    const uint32_t channel = (src[c] * 31 + 127) / 255;
    word |= channel << (5 * c);
}
putLE(row, word, 2);
```

The program resizes the three expanded channels using the same code as for 24-bit images. It keeps `bitDepth = 16`, so `writeBmp` calls `pack555` for each output row. The new word starts at 0. The three channels fill bits 0 through 14, leaving bit 15 clear.

```sh
./build/resize tests/inputs/rgb555.bmp build/rgb555.bmp 41 25
```

```text
nearest: 5 x 3 -> 41 x 25, 16-bit BMP
```

![Original and enlarged 16-bit RGB555 images](report-assets/rgb555.png)

*Figure 4. The original 16-bit image and its nearest-neighbor output. Both files also opened in Chrome, as shown in `evidence/images.png`.*

*File fields and pixel data for the two images in Figure 4.*

| Property | `tests/inputs/rgb555.bmp` | `evidence/sample-rgb555.bmp` |
| --- | ---: | ---: |
| Width × height | 5 × 3 | 41 × 25 |
| Bits per pixel | 16 | 16 |
| First pixel offset (bytes) | 63 | 54 |
| Pixel bytes + padding per row | 10 + 2 | 82 + 2 |
| File size (bytes) | 99 | 2,154 |
| Pixels with bit 15 set | 7 of 15 | 0 of 1,025 |

The decoder skips the 9-byte gap after the input headers. For the output, the stride is 84 bytes, so the expected file size is $54+25\times84=2154$ bytes. This agrees with both the header and the file length. For each of the 1,025 output pixels, the stored word matched the selected input word with its reserved bit cleared.

## 12. Bonus 5 - Precomputing the Source Columns

In Table 2, the seven output columns use source columns `[0, 1, 1, 2, 3, 3, 4]`. The second output row uses exactly the same list as the first row. This is because the source column depends on the output column and the two widths. It is independent of the row number.

The original version calculates the source column in the inner loop.

*Listing 11a. Calculating the source column for each output pixel.*

```cpp
const int sx = nearest(x, scaleX, input.width);
copyPixel(input.pixels.data() + pixelOffset(input, sx, sy),
          output.pixels.data() + pixelOffset(output, x, y), input.channels);
```

The optimized version first calls `sourceColumns`. It calculates the source indices once, before the loop over the output rows.

*Listing 11b. Building the column table in `src/resize.cpp`.*

```cpp
const double scale = double(sourceWidth) / width;
vector<int> columns(width);
for (int x = 0; x < width; ++x){
    columns[x] = nearest(x, scale, sourceWidth);
}
```

For each output row, `resizeRows` finds its source row once. The entry `columns[x]` counts pixels, so multiplying it by `input.channels` gives the byte offset from the start of that row.

*Listing 11c. Reusing the column table for each row.*

```cpp
for (int x = 0; x < output.width; ++x){
    copyPixel(row + size_t(columns[x]) * input.channels, dest, input.channels);
    dest += input.channels;
}
```

For an output of size $2048\times1536$, the original version calculates the source column $2048\times1536=3{,}145{,}728$ times. With the table, it only needs 2,048 calculations and space for 2,048 integers.

The two versions run on one thread with identical input data, output sizes and compiler options. Running `make bench` calls `./build/bench compare` for the comparison in Tables 5 and 6. The benchmark runs one warm-up and five measured rounds. Each method goes first once in the five measured rounds. The clock starts before method selection and stops when the output is ready. This includes allocation and table construction.

*Listing 11d. Comparing the pixel vectors after timing in `experiments/bench.cpp`.*

```cpp
const auto finish = chrono::steady_clock::now();
if (output.pixels != reference.pixels){
    throw runtime_error("Pixel mismatch in performance comparison.");
}
```

Before timing, `compareMethods` creates `reference` by calling `resizeNearestBaseline` on the same input. Vector comparison checks the length and every byte. A mismatch stops the benchmark before it writes that measurement.

*Table 5. Median time per call, including the cost of building the column table in the cached version. A match means the entire output buffer agreed with the reference.*

| Case in Table 3 | Original (ms) | Cached (ms) | Speedup | Cached runs matched |
| --- | ---: | ---: | ---: | ---: |
| S2, grayscale | 1.129 | 0.237 | 4.76× | 5/5 |
| M2c, color | 17.494 | 5.563 | 3.14× | 5/5 |

The speedup is the original time divided by the optimized time. For the medium color image, we get

$$
\frac{17.494148}{5.562875}\approx 3.14.
$$

All five measured outputs matched in each case. For M2c, each comparison covered $2048\times1536\times3=9{,}437{,}184$ bytes. Tables 5 and 6 use the medians from `experiments/speedups.csv`. Table 4 uses a separate set of three runs from `experiments/timings.csv`. All speedups use the unrounded medians.

## 13. Bonus 7 - Multithreaded Resizing

Suppose the output has 7 rows and we use 4 threads. Number the rows from 0 to 6. The four threads start at rows 0, 1, 3 and 5, respectively. So the first thread writes row 0, the second writes rows 1 and 2, the third writes rows 3 and 4, and the last writes rows 5 and 6.

The program uses `std::thread` and accepts a positive integer for the requested thread count. Let $H$ be the output height and $T_{\mathrm{req}}$ be the requested number of threads. Each thread needs at least one row, so $T=\min(T_{\mathrm{req}},H)$. For thread $i$, where $0\leq i<T$, the starting and ending row indices are

$$
s_i=\left\lfloor\frac{iH}{T}\right\rfloor,\qquad
e_i=\left\lfloor\frac{(i+1)H}{T}\right\rfloor.
$$

Thread $i$ writes rows $s_i$ through $e_i-1$. Since $e_i=s_{i+1}$, two consecutive threads have no gap or overlap. All threads read the same input image and column table. Each output row belongs to exactly one thread, so the writes need no lock.

*Listing 12. Assigning rows and waiting for the threads in `src/resize.cpp`.*

```cpp
const int count = min(height, threads);
vector<thread> workers;
workers.reserve(count);
exception_ptr launchError;
try{
    for (int i = 0; i < count; ++i){
        const int first = static_cast<int>(int64_t(i) * height / count);
        const int end = static_cast<int>(int64_t(i + 1) * height / count);
        workers.emplace_back([&, first, end]{
            resizeRows(input, output, columns, first, end);
        });
    }
}catch (...){
    launchError = current_exception();
}
for (thread& worker : workers){
    worker.join();
}
if (launchError){
    rethrow_exception(launchError);
}
```

The lambda copies `first` and `end` by value, so a worker keeps its own range even after the loop advances. The main thread calls `join()` on every thread it started. If a later thread fails to start, the program saves the exception, waits for the earlier threads to finish and then reports the error. This keeps the input, output and column table valid while the threads are using them.

The benchmark compares all pixel buffers with the original single-thread result in Listing 11d. To measure the effect of threading alone, the speedup in Table 6 divides the cached serial time by the parallel time. Both use the same column table. The parallel time includes thread creation and `join()`, even with one worker.

*Table 6. Median resize time in milliseconds and speedup over the cached single-thread version. The last input is a $1024\times8$ color image resized to $2048\times2$.*

| Requested workers | S2 (ms) | Speedup | M2c (ms) | Speedup | Two rows (ms) | Speedup |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Serial, no worker | 0.237 | 1.00× | 5.563 | 1.00× | 0.0152 | 1.00× |
| 1 | 0.435 | 0.55× | 5.867 | 0.95× | 0.0598 | 0.25× |
| 2 | 0.281 | 0.85× | 3.438 | 1.62× | 0.0788 | 0.19× |
| 4 | 0.233 | 1.02× | 2.269 | 2.45× | 0.0747 | 0.20× |

For the medium color image, four workers reduced the median time from 5.563 ms to 2.269 ms. The speedup was $5.562875/2.268591\approx2.45$. For the small grayscale image, four workers took 0.233 ms, close to the serial time of 0.237 ms.

For the two-row output, requesting four workers still starts only two. Each writes one row. Requesting two workers also starts two, so the last two entries use the same thread count in separate runs. With four requested, the median was 0.0747 ms, compared with 0.0152 ms for the serial version. For just two rows, the overhead of starting and joining the workers outweighed the time saved by splitting the work.

For each of the three images, the benchmark tested three worker counts five times each. All $3\times3\times5=45$ measured parallel outputs matched the serial reference byte for byte. The following commands give a smaller file-level check using the same image as in Figure 2.

```sh
./build/resize tests/inputs/color5.bmp build/one.bmp 240 144
./build/resize tests/inputs/color5.bmp build/four.bmp 240 144 parallel 4
cmp build/one.bmp build/four.bmp
```

The two files matched, including the header and all 103,680 pixel bytes. The 16-bit test with eight requested workers and two output rows also passed.

## 14. Bonus 8 - Automated Tests

For nearest neighbor, the test script calculates the expected source row and column for each output position. It then looks up the pixel in the original test data. For a 16-bit image, it packs the three expected five-bit values into a two-byte word before comparing the bytes.

The C++ program uses `lround`. The Python script uses `math.modf` to separate the fractional part from the integer part. If the absolute value of the fractional part is at least 0.5, the script rounds away from zero.

*Listing 13a. Calculating the expected index in `tests/bonus.py`.*

```python
fraction, whole = math.modf((x + 0.5) * scale - 0.5)
index = int(whole)
if abs(fraction) >= 0.5:
    index += 1 if fraction > 0 else -1
indices.append(max(0, min(source - 1, index)))
```

For example, when the height changes from 2 to 49, the middle output row has index 24. In exact arithmetic, its source coordinate is

$$
(24+0.5)\frac{2}{49}-0.5=0.5.
$$

The program first stores $2/49$ in double precision. Multiplying by 24.5 and subtracting 0.5 then gives `0.4999999999999999`, so the selected row is 0. In the $2$ to $1$ case in Section 5, the computed value is exactly 0.5 and the selected row is 1. These two tests check the values just below and exactly at the rounding boundary.

The nearest-neighbor and parallel tests use these indices to look up the original pixels. The bilinear and area tests use six fixed matrices calculated from the weights. For example, the expected values for the row in Section 10 are `[29, 119, 216]`. The script never uses the program's own output to generate the expected values.

*Listing 13b. Checking each output pixel in `compare_rows` in `tests/bonus.py`.*

```python
for y, row in enumerate(expected):
    for x, pixel in enumerate(row):
        pos = offset + (height - 1 - y) * stride + x * step
        if depth == 16:
            r, g, b = pixel
            want = struct.pack("<H", r << 10 | g << 5 | b)
        else:
            want = bytes([pixel]) if depth == 8 else bytes(reversed(pixel))
        if data[pos:pos + step] != want:
            raise ValueError("pixel ({}, {}): expected {}, got {}".format(
                x, y, want.hex(), data[pos:pos + step].hex()))
```

Here, `step` is the number of bytes in one stored pixel. The expression `height - 1 - y` accounts for the bottom-up row order. For 16-bit images, `<H` packs a two-byte unsigned value in little-endian order. The other nearest-neighbor and parallel cases use `verify_bmp` in `tests/basic.py`, which also checks the header and grayscale palette.

*Table 7. The 23 additional groups in `tests/bonus.py`. Both columns give the number passed out of the number run.*

| Test | Example or check | Normal build | Memory check |
| --- | --- | ---: | ---: |
| Nearest neighbor | $1\times1$, $1\times23$, $21\times1$, odd widths, $3\times2$ to $12\times8$ and $5\times7$ | 12/12 | 12/12 |
| Parallel | Gray, color and RGB555 with 1, 2, 4 and 8 workers requested | 4/4 | 4/4 |
| Bilinear | Grayscale, color and a single row | 3/3 | 3/3 |
| Area average | Fractional overlap in one and two dimensions | 3/3 | 3/3 |
| Direct boundary checks | Seven indices across lengths 5 and 1 | 1/1 | 1/1 |

Run `make test` for the normal build and `make asan` for the memory check. The second target uses separate builds of the resizer and the boundary test with `-fsanitize=address -fno-omit-frame-pointer`. AddressSanitizer checks memory accesses during execution. The test scripts treat a memory error as a failure even for an input that should be rejected.

*Selected lines from `evidence/asan.txt`. Each test command ran with `ASAN_OPTIONS=detect_leaks=1:halt_on_error=1`.*

```text
25 passed, 0 failed.
PASS  gray3 nearest 5x49
PASS  rgb555 parallel 6x2 threads=8
PASS  color5 bilinear 2x2
PASS  row area 3x1
PASS  direct clamp bounds and singleton
Bonus 8: 23 passed, 0 failed, 100.0% pass rate.
```

The basic suite passed all 25 cases. The additional suite passed 22 image comparisons and one group of direct boundary checks. AddressSanitizer reported no memory errors or leaks in either suite. On a mismatch, the script reports the case, the pixel coordinates and both byte values before continuing to the next case. The complete results are in `evidence/tests.txt` and `evidence/asan.txt`.

### Summary

Nearest neighbor preserved the input pixels in the twofold round trip. Bilinear interpolation smoothed the color transitions in Figure 2, and area averaging reduced the false stripes in Figure 3. For the medium color image, caching the columns gave a $3.14\times$ speedup over the original loop. Using four threads gave a further $2.45\times$ speedup over the cached loop. For the two-row output, the serial loop was faster. One possible improvement is to use the serial loop for small outputs and measure where threading starts to help.

### Sources and Academic Conduct

The CS219 project specification defines the file format, sampling rules and thread ranges. OpenAI Codex was used to implement the C++ functions in `src/`, write the checks in `tests/`, prepare the timing and plotting code in `experiments/` and draft this report. The measurements and sample images came from the submitted program running on Linux.
