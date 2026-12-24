#include "image.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <exception>
#include <limits>
#include <stdexcept>
#include <thread>

using namespace std;

// Map every index into [0, length - 1]
int clampIndex(long index, int length){
    if (length <= 0){  // Empty axes have no valid index
        throw invalid_argument("Cannot map an index into an empty dimension.");
    }
    if (index < 0){
        return 0;  // Left or top edge
    }
    return index >= length ? length - 1 : static_cast<int>(index);  // Cap at the last valid index
}

namespace {

// Shared size checks for every method
Image makeOutput(const Image& input, int width, int height){
    // Reject empty axes before division
    if (input.width <= 0 || input.height <= 0 || width <= 0 || height <= 0){
        throw invalid_argument("Image dimensions must be positive.");
    }
    if (input.channels != 1 && input.channels != 3){  // One gray or three color samples
        throw invalid_argument("Expected one or three channels.");
    }
    // Synthetic inputs can omit the file depth
    const int depth = input.bitDepth == 0 ? input.channels * 8 : input.bitDepth;
    // RGB555 still uses three decoded channels
    if (depth != input.channels * 8 && !(depth == 16 && input.channels == 3)){
        throw invalid_argument("Unsupported bit depth for this channel count.");
    }
    // Widen before multiplying dimensions
    const uint64_t inputBytes = uint64_t(input.width) * input.height * input.channels;
    if (inputBytes != input.pixels.size()){  // Check storage before indexing
        throw invalid_argument("Input buffer size does not match its dimensions.");
    }
    // Check encoded size before allocating pixels
    const uint64_t fileRow = uint64_t(width) * (depth / 8);
    const uint64_t stride = ((fileRow + 3) / 4) * 4;  // Four-byte disk alignment
    const uint64_t header = depth == 8 ? 1078 : 54;  // Include the grayscale palette
    if (header + stride * height > numeric_limits<uint32_t>::max()){  // 32-bit file size limit
        throw length_error("Target image exceeds the BMP file size limit.");
    }

    // Allocate a separate, tightly packed destination
    Image output;
    output.width = width;
    output.height = height;
    output.channels = input.channels;  // Keep the channel layout
    output.bitDepth = input.bitDepth;  // Preserve RGB555 on output
    // Buffer size uses decoded channels
    const uint64_t outputBytes = uint64_t(width) * height * input.channels;
    if (outputBytes > output.pixels.max_size()){  // Check vector size limit
        throw length_error("Target pixel buffer is too large.");
    }
    output.pixels.resize(static_cast<size_t>(outputBytes));  // Owned by the returned image
    return output;
}

// Map target pixel centers to source coordinates
double sourceCenter(int destination, double scale){
    return (destination + 0.5) * scale - 0.5;  // Half-pixel shift on each grid
}

int nearest(int destination, double scale, int length){
    return clampIndex(lround(sourceCenter(destination, scale)), length);  // Round first, then clamp
}

size_t pixelOffset(const Image& image, int x, int y){
    return (size_t(y) * image.width + x) * image.channels;  // Packed byte offset
}

void copyPixel(const unsigned char* src, unsigned char* dst, int channels){
    dst[0] = src[0];  // Gray or blue
    if (channels == 3){  // Copy the remaining color channels
        dst[1] = src[1];  // Green
        dst[2] = src[2];  // Red
    }
}

// One source column per destination column
vector<int> sourceColumns(int width, int sourceWidth){
    const double scale = double(sourceWidth) / width;  // Source pixels per output pixel
    vector<int> columns(width);  // Shared across all rows
    for (int x = 0; x < width; ++x){
        columns[x] = nearest(x, scale, sourceWidth);  // Round and clamp once
    }
    return columns;
}

// Write only the assigned rows [first, end)
void resizeRows(const Image& input, Image& output, const vector<int>& columns, int first, int end){
    const double scaleY = double(input.height) / output.height;  // Vertical scale is independent
    for (int y = first; y < end; ++y){
        const int sy = nearest(y, scaleY, input.height);  // One mapping per row
        const unsigned char* row = input.pixels.data() + pixelOffset(input, 0, sy);  // Source row start
        unsigned char* dest = output.pixels.data() + pixelOffset(output, 0, y);  // First output pixel
        for (int x = 0; x < output.width; ++x){
            // Look up the column, then step in bytes
            copyPixel(row + size_t(columns[x]) * input.channels, dest, input.channels);
            dest += input.channels;  // Advance one packed pixel
        }
    }
}

unsigned char roundedByte(long double value){
    // Round once before narrowing to a byte
    return static_cast<unsigned char>(max(0L, min(255L, lround(value))));
}

// Exact fractions avoid drift at half ties
struct LinearSample{
    int first, second;  // Clamped sample indices
    int64_t fraction;  // Weight numerator for the second sample

    LinearSample(int dst, int srcLength, int dstLength){
        const int64_t unit = 2LL * dstLength;  // Common denominator
        // Exact numerator of the mapped center
        const int64_t center = (2LL * dst + 1) * srcLength - dstLength;
        // Floor negative centers to -1
        const long base = center < 0 ? -1L : static_cast<long>(center / unit);
        first = clampIndex(base, srcLength);  // Lower neighbor
        second = clampIndex(base + 1, srcLength);  // Upper neighbor
        fraction = center - base * unit;  // Use the unclamped base
    }
};

// Scale coordinates to get integer overlaps
struct Footprint{
    int64_t start, stop;  // Half-open interval [start, stop)
    int unit;  // Width of one scaled source cell

    // One target cell spans srcLength scaled units
    Footprint(int dst, int srcLength, int dstLength)
        : start(int64_t(dst) * srcLength), stop(start + srcLength), unit(dstLength){}

    int first() const{ return static_cast<int>(start / unit); }  // First covered source cell
    int end() const{ return static_cast<int>((stop - 1) / unit + 1); }  // Exclusive upper bound

    int64_t overlap(int cell) const{
        const int64_t left = int64_t(cell) * unit;  // Scaled source boundary
        return min(stop, left + unit) - max(start, left);  // Length of intersection
    }
};

} // namespace

// Timing baseline without a column table
Image resizeNearestBaseline(const Image& input, int width, int height){
    Image output = makeOutput(input, width, height);
    const double scaleX = double(input.width) / width;  // Horizontal input step
    const double scaleY = double(input.height) / height;  // Vertical input step
    for (int y = 0; y < height; ++y){
        const int sy = nearest(y, scaleY, input.height);  // Same source row across x
        for (int x = 0; x < width; ++x){
            const int sx = nearest(x, scaleX, input.width);  // Recompute for every pixel
            // Copy every channel at the mapped position
            copyPixel(input.pixels.data() + pixelOffset(input, sx, sy),
                      output.pixels.data() + pixelOffset(output, x, y), input.channels);
        }
    }
    return output;
}

// Single-thread nearest neighbor with cached columns
Image resizeNearest(const Image& input, int width, int height){
    Image output = makeOutput(input, width, height);
    const vector<int> columns = sourceColumns(width, input.width);  // Build once per resize
    resizeRows(input, output, columns, 0, height);  // Process all output rows
    return output;
}

// Share source data and partition destination rows
Image resizeParallel(const Image& input, int width, int height, int threads){
    if (threads <= 0){  // Reject an empty worker set
        throw invalid_argument("Thread count must be positive.");
    }
    Image output = makeOutput(input, width, height);
    const vector<int> columns = sourceColumns(width, input.width);  // Read-only lookup table
    const int count = min(height, threads);  // At least one row per worker
    vector<thread> workers;
    workers.reserve(count);  // Reserve storage before launch
    exception_ptr launchError;  // Defer errors until after joins
    try{
        // Adjacent ranges share one boundary
        for (int i = 0; i < count; ++i){
            const int first = static_cast<int>(int64_t(i) * height / count);  // Inclusive lower bound
            const int end = static_cast<int>(int64_t(i + 1) * height / count);  // Exclusive upper bound
            workers.emplace_back([&, first, end]{  // Capture each range by value
                resizeRows(input, output, columns, first, end);  // Only this worker writes these rows
            });
        }
    }catch (...){
        launchError = current_exception();  // Preserve the launch failure
    }
    // Join even after a partial launch
    for (thread& worker : workers){
        worker.join();  // Wait before reading or freeing pixels
    }
    if (launchError){
        rethrow_exception(launchError);  // All workers have stopped
    }
    return output;
}

// Blend four neighbors, channel by channel
Image resizeBilinear(const Image& input, int width, int height){
    Image output = makeOutput(input, width, height);
    const int64_t unitX = 2LL * width, unitY = 2LL * height;  // Axis weight denominators
    const long double totalWeight = unitX * unitY;  // Sum of the four weights
    for (int y = 0; y < height; ++y){
        const LinearSample row(y, input.height, height);  // Reuse vertical weights across x
        for (int x = 0; x < width; ++x){
            const LinearSample col(x, input.width, width);  // Horizontal neighbors and weights
            const size_t tl = pixelOffset(input, col.first, row.first);  // Top left
            const size_t tr = pixelOffset(input, col.second, row.first);  // Top right
            const size_t bl = pixelOffset(input, col.first, row.second);  // Bottom left
            const size_t br = pixelOffset(input, col.second, row.second);  // Bottom right
            const size_t dst = pixelOffset(output, x, y);  // Target pixel start
            for (int c = 0; c < input.channels; ++c){  // Independent color channels
                // Blend each row without intermediate rounding
                const int64_t upper = (unitX - col.fraction) * input.pixels[tl + c] + col.fraction * input.pixels[tr + c];
                const int64_t lower = (unitX - col.fraction) * input.pixels[bl + c] + col.fraction * input.pixels[br + c];
                // Blend the two rows vertically
                const int64_t sum = (unitY - row.fraction) * upper + row.fraction * lower;
                output.pixels[dst + c] = roundedByte(sum / totalWeight);  // Normalize once
            }
        }
    }
    return output;
}

// Area average over the source footprint
Image resizeArea(const Image& input, int width, int height){
    if (width > input.width || height > input.height){  // Neither axis may grow
        throw invalid_argument("Area averaging requires shrinkage or equal size on both axes.");
    }
    Image output = makeOutput(input, width, height);
    // Each scaled rectangle covers the same total area
    const long double totalWeight = int64_t(input.width) * input.height;
    for (int y = 0; y < height; ++y){
        const Footprint rows(y, input.height, height);  // Overlapping source rows
        for (int x = 0; x < width; ++x){
            const Footprint cols(x, input.width, width);  // Overlapping source columns
            long double sums[3] = {};  // One sum per active channel
            // Visit cells with positive overlap
            for (int sy = rows.first(); sy < rows.end(); ++sy){
                const int64_t weightY = rows.overlap(sy);  // Vertical overlap length
                for (int sx = cols.first(); sx < cols.end(); ++sx){
                    const int64_t weight = weightY * cols.overlap(sx);  // Intersection area
                    const size_t src = pixelOffset(input, sx, sy);  // Packed sample address
                    for (int c = 0; c < input.channels; ++c){
                        // Weight each channel before accumulation
                        sums[c] += static_cast<long double>(weight) * input.pixels[src+c];
                    }
                }
            }
            const size_t dst = pixelOffset(output, x, y);
            // Divide by total area after all contributions
            for (int c = 0; c < input.channels; ++c){
                output.pixels[dst+c] = roundedByte(sums[c] / totalWeight);  // Round and clamp the mean
            }
        }
    }
    return output;
}
