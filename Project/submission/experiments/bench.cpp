#include "image.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <exception>
#include <numeric>
#include <stdexcept>

using namespace std;

struct Case{
    const char* name;  // Stable key for the timing tables
    int width, height, channels;  // Input shape and channel count
    int targetWidth, targetHeight;  // Output size in pixels
};

// Six single-thread workloads
const Case cases[] = {
    {"small-gray-2x", 256, 192, 1, 512, 384},  // Small grayscale reference
    {"medium-gray-2x", 1024, 768, 1, 2048, 1536},  // Same scale, larger input
    {"medium-color-2x", 1024, 768, 3, 2048, 1536},  // Same geometry, three channels
    {"medium-gray-mixed", 1024, 768, 1, 1536, 960},  // 1.5x width, 1.25x height
    {"large-gray-half", 3072, 2304, 1, 1536, 1152},  // Half size on both axes
    {"large-gray-quarter", 3072, 2304, 1, 768, 576}  // Quarter size, same source
};

// Repeatable input without disk access
Image makeInput(const Case& test){
    Image input;
    input.width = test.width;
    input.height = test.height;
    input.channels = test.channels;  // One or three samples per pixel
    // Allocate the packed buffer before timing
    input.pixels.resize(static_cast<size_t>(test.width) * test.height * test.channels);
    for(int y = 0; y < test.height; ++y){
        for(int x = 0; x < test.width; ++x){
            // Byte index of the first channel
            const size_t offset = (static_cast<size_t>(y) * test.width + x) * test.channels;
            for(int c = 0; c < test.channels; ++c){
                // Distinct horizontal, vertical and channel steps
                input.pixels[offset + c] = static_cast<unsigned char>((13 * x + 17 * y + 31 * c) % 256);
            }
        }
    }
    return input;
}

void measure(const Case& test){
    const Image input = makeInput(test);  // Reuse the same input each round
    // Expected byte count for validation
    const size_t outputBytes = static_cast<size_t>(test.targetWidth) * test.targetHeight * test.channels;
    // Round zero warms the same resize path
    for(int run = 0; run <= 3; ++run){
        const auto start = chrono::steady_clock::now();  // Start before the resize call
        const Image output = resizeNearest(input, test.targetWidth, test.targetHeight);
        const auto finish = chrono::steady_clock::now();  // Stop immediately on return
        // Check shape after stopping the clock
        if(output.width != test.targetWidth || output.height != test.targetHeight ||
           output.channels != test.channels || output.pixels.size() != outputBytes){
            throw runtime_error("Unexpected output dimensions or channel count.");
        }
        if(run > 0){  // Exclude the warm-up
            // Elapsed milliseconds per call
            const double elapsed = chrono::duration<double, milli>(finish - start).count();
            // 64-bit checksum outside the timer
            const auto byteSum = accumulate(output.pixels.begin(), output.pixels.end(), 0ULL);
            // One raw measurement per row
            printf("%s,%d,%d,%d,%d,%d,%d,%.6f,%llu\n", test.name, test.channels * 8,
                   test.width, test.height, test.targetWidth, test.targetHeight, run, elapsed, byteSum);
        }
    }
}

void compareMethods(const Case& test){
    const Image input = makeInput(test);  // Shared input for all variants
    const int width = test.targetWidth, height = test.targetHeight;
    const Image reference = resizeNearestBaseline(input, width, height);  // Untimed pixel reference
    struct Method{ const char* name; int threads; };  // Zero means serial
    // Uncached, cached and threaded paths
    const Method methods[] = {{"baseline", 0}, {"cached", 0}, {"parallel", 1},
                              {"parallel", 2}, {"parallel", 4}};
    // Rotate order to balance first-run effects
    for (int run = 0; run <= 5; ++run){  // Warm-up plus five measured rounds
        for (int position = 0; position < 5; ++position){
            const Method& method = methods[(position + run) % 5];  // Rotate the first measured method
            const auto start = chrono::steady_clock::now();  // Start before dispatch
            Image output;
            if (method.threads > 0){  // Include worker startup and joins
                output = resizeParallel(input, width, height, method.threads);
            }else if (strcmp(method.name, "baseline") == 0){  // Recompute source columns
                output = resizeNearestBaseline(input, width, height);
            }else{  // Cache columns on one thread
                output = resizeNearest(input, width, height);
            }
            const auto finish = chrono::steady_clock::now();  // Stop before verification
            if (output.pixels != reference.pixels){  // Exact byte comparison
                throw runtime_error("Pixel mismatch in performance comparison.");
            }
            if (run > 0){  // Omit warm-up data
                const double duration = chrono::duration<double, milli>(finish - start).count();
                // Count serial execution as one thread
                printf("%s,%s,%d,%d,%.6f\n", test.name, method.name,
                       method.threads == 0 ? 1 : method.threads, run, duration);
            }
        }
    }
}

int main(int argc, char* argv[]){
    const bool compare = argc == 2 && strcmp(argv[1], "compare") == 0;  // Optional comparison mode
    if (argc != 1 && !compare){  // Reject extra arguments
        fprintf(stderr, "Usage: bench [compare]\n");
        return 2;
    }
    try{
        if (compare){  // Matched optimization trials
            printf("case,method,threads,run,time_ms\n");
            compareMethods(cases[0]);  // Small grayscale image
            compareMethods(cases[2]);  // Medium color image
            const Case shallow = {"two-output-rows", 1024, 8, 3, 2048, 2};  // Four workers requested, two rows
            compareMethods(shallow);
        }else{  // Single-thread timing matrix
            printf("case,bit_depth,input_width,input_height,output_width,output_height,run,time_ms,byte_sum\n");
            for(const Case& test : cases){
                measure(test);
            }
        }
    }catch(const exception& error){  // Stop on the first mismatch
        fprintf(stderr, "Benchmark failed: %s\n", error.what());
        return 1;
    }
    return 0;
}
