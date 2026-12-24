#include "image.h"

#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <stdexcept>

using namespace std;

// Shared check for dimensions and workers
static int positiveInteger(const char* text){
    if (*text < '0' || *text > '9'){  // Reject signs and leading whitespace
        throw invalid_argument("Dimensions and thread count must be positive decimal integers.");
    }
    char* end = nullptr;  // First unparsed character
    errno = 0;  // Clear errors from earlier calls
    const long value = strtol(text, &end, 10);  // Base 10, even with leading zeros
    // Check overflow, trailing text and int range
    if (errno == ERANGE || *end != '\0' || value < 1 || value > INT_MAX){
        throw invalid_argument("Number outside the supported positive integer range.");
    }
    return static_cast<int>(value);  // Safe after range check
}

int main(int argc, char* argv[]){
    if (argc < 5 || argc > 7){  // Two paths, two sizes, optional mode and count
        fprintf(stderr, "Usage: %s INPUT.bmp OUTPUT.bmp WIDTH HEIGHT [nearest|bilinear|area|parallel THREADS]\n", argv[0]);
        return 2;  // Invalid argument count
    }
    try{
        // Validate arguments before opening files
        const int width = positiveInteger(argv[3]);
        const int height = positiveInteger(argv[4]);
        const string method = argc >= 6 ? argv[5] : "nearest";  // Default sampling mode
        // Only parallel requires a sixth argument
        if ((method == "parallel" && argc != 7) || (method != "parallel" && argc == 7)){
            throw invalid_argument("Supply a thread count only for the parallel method.");
        }
        // Reject unknown methods before dispatch
        if (method != "nearest" && method != "bilinear" && method != "area" && method != "parallel"){
            throw invalid_argument("Unknown method. Choose nearest, bilinear, area, or parallel.");
        }
        // Parse the count for parallel mode
        const int threads = method == "parallel" ? positiveInteger(argv[6]) : 1;
        const Image input = readBmp(argv[1]);  // Decode file rows into packed pixels
        Image output;  // Separate buffer for the result
        if (method == "bilinear"){  // Mix four neighboring samples
            output = resizeBilinear(input, width, height);
        }else if (method == "area"){  // Weight pixels by covered area
            output = resizeArea(input, width, height);
        }else if (method == "parallel"){  // Split nearest-neighbor work by row
            output = resizeParallel(input, width, height, threads);
        }else{  // Reuse one column map across rows
            output = resizeNearest(input, width, height);
        }
        writeBmp(argv[2], output);  // Restore file depth and row padding
        // Report the completed conversion
        printf("%s: %d x %d -> %d x %d, %d-bit BMP\n",
               method.c_str(), input.width, input.height, width, height, input.bitDepth);
        return 0;
    }catch (const exception& error){  // One error path for all stages
        fprintf(stderr, "Error: %s\n", error.what());
        return 1;  // Conversion failed
    }
}
