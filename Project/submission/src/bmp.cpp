#include "image.h"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <limits>
#include <stdexcept>

using namespace std;

namespace {

// Decode little-endian fields without struct padding
uint32_t getLE(const unsigned char* bytes, int count){
    uint32_t value = 0;
    for (int i = 0; i < count; ++i){
        value |= static_cast<uint32_t>(bytes[i]) << (8 * i);  // Widen before shifting
    }
    return value;
}

// Write least significant byte first
void putLE(unsigned char* bytes, uint32_t value, int count){
    for (int i = 0; i < count; ++i){
        bytes[i] = static_cast<unsigned char>(value & 255);  // Low eight bits
        value >>= 8;  // Advance to the next byte
    }
}

void readBytes(istream& in, unsigned char* bytes, size_t count){
    // Reject short reads, including partial rows
    if (!in.read(reinterpret_cast<char*>(bytes), static_cast<streamsize>(count))){
        throw runtime_error("Incomplete BMP header, palette or pixel data.");
    }
}

// Track disk and memory sizes separately
struct Layout{
    uint64_t stride, rowBytes, pixelBytes, diskBytes;
    Layout(uint32_t width, uint32_t height, uint32_t depth){
        // Negative signed values appear above INT32_MAX
        if (!width || !height || width > INT32_MAX || height > INT32_MAX){
            throw runtime_error("BMP width and height must be positive signed 32-bit values.");
        }
        if (depth != 8 && depth != 16 && depth != 24){  // Gray, RGB555 or BGR
            throw runtime_error("Expected an 8-, 16-, or 24-bit BMP.");
        }
        // Widen before multiplying dimensions
        stride = (uint64_t(width) * (depth / 8) + 3) / 4 * 4;  // Padded disk row
        rowBytes = uint64_t(width) * (depth == 8 ? 1 : 3);  // Packed row, RGB555 expanded
        diskBytes = stride * height;  // Includes all row padding
        pixelBytes = rowBytes * height;  // Decoded image bytes
        // Check both allocation sizes and stream limits
        const uint64_t maxBuffer = vector<unsigned char>().max_size();
        if (pixelBytes > maxBuffer || stride > maxBuffer ||
            stride > uint64_t(numeric_limits<streamsize>::max())){
            throw runtime_error("BMP dimensions exceed the supported buffer size.");
        }
    }
};

// Only identity palettes represent raw gray levels
void readPalette(istream& in){
    unsigned char palette[1024];  // 256 four-byte entries
    readBytes(in, palette, sizeof palette);
    for (int i = 0; i < 256; ++i){
        const unsigned char* entry = palette + 4 * i;  // Blue, green, red, reserved
        // Ignore the reserved byte
        if (entry[0] != i || entry[1] != i || entry[2] != i){
            throw runtime_error("Expected a 256-entry identity grayscale palette.");
        }
    }
}

// Expand two packed bytes to three channels
void unpack555(const unsigned char* row, unsigned char* dest, int width){
    for (int x = 0; x < width; ++x, row += 2, dest += 3){
        const uint32_t word = getLE(row, 2);  // Bits 0-14 hold color
        for (int c = 0; c < 3; ++c){  // Blue, green, then red
            const uint32_t channel = (word >> (5 * c)) & 31;  // Five bits per channel
            dest[c] = static_cast<unsigned char>((channel * 255 + 15) / 31);  // Round to 0-255
        }
    }
}

// Quantize BGR samples into a 16-bit word
void pack555(const unsigned char* src, unsigned char* row, int width){
    for (int x = 0; x < width; ++x, src += 3, row += 2){
        uint32_t word = 0;  // Keep bit 15 clear
        for (int c = 0; c < 3; ++c){
            const uint32_t channel = (src[c] * 31 + 127) / 255;  // Round to 0-31
            word |= channel << (5 * c);  // Offsets 0, 5 and 10
        }
        putLE(row, word, 2);  // Low byte first
    }
}

} // namespace

Image readBmp(const string& path){
    ifstream in(path, ios::binary | ios::ate);  // Start at end for length check
    if (!in) throw runtime_error("Cannot open input BMP: " + path);
    const streamoff length = in.tellg();  // Actual file length
    in.seekg(0);  // Rewind to the signature
    unsigned char header[54];  // 14-byte file header + 40-byte info header
    readBytes(in, header, sizeof header);
    // Require BM, a 40-byte header, one plane and no compression
    if (header[0] != 'B' || header[1] != 'M' || getLE(header + 14, 4) != 40 ||
        getLE(header + 26, 2) != 1 || getLE(header + 30, 4) != 0){
        throw runtime_error("Expected an uncompressed BMP with one plane and a 40-byte info header.");
    }
    // Read dimensions, bit depth and palette count
    const uint32_t width = getLE(header + 18, 4), height = getLE(header + 22, 4);
    const uint32_t depth = getLE(header + 28, 2), used = getLE(header + 46, 4);
    const Layout layout(width, height, depth);  // Validate sizes before allocation
    // Read the actual pixel offset and declared sizes
    const uint32_t offset = getLE(header + 10, 4), size = getLE(header + 2, 4);
    const uint32_t imageSize = getLE(header + 34, 4);
    if (depth == 8 && used != 0 && used != 256){  // Zero means all 256 entries
        throw runtime_error("An 8-bit BMP must declare 0 or 256 palette entries.");
    }
    const uint64_t entries = depth == 8 ? 256 : used;  // Account for optional color tables
    const uint64_t end = offset + layout.diskBytes;  // First byte past all scanlines
    // Check header overlap, truncation and conflicting sizes
    if (offset < 54 + 4 * entries || length < 0 || end > uint64_t(length) ||
        (size && (size < end || size > uint64_t(length))) ||
        (imageSize && imageSize != layout.diskBytes)){
        throw runtime_error("Invalid BMP offset, file size or pixel data length.");
    }
    if (depth == 8) readPalette(in);  // Check every gray value
    in.seekg(offset);  // Skip any gap before pixel data
    // Allocate only after file validation
    Image image;
    image.width = static_cast<int>(width);
    image.height = static_cast<int>(height);
    image.channels = depth == 8 ? 1 : 3;  // RGB555 expands to three channels
    image.bitDepth = static_cast<int>(depth);  // Remember the original file depth
    image.pixels.resize(static_cast<size_t>(layout.pixelBytes));  // Packed rows only
    vector<unsigned char> row(static_cast<size_t>(layout.stride));  // Reusable padded row
    for (int y = image.height - 1; y >= 0; --y){  // File starts at the bottom
        readBytes(in, row.data(), row.size());  // Read through the padding
        unsigned char* dest = image.pixels.data() + y * layout.rowBytes;  // Top-down row in memory
        if (depth == 16) unpack555(row.data(), dest, image.width);  // Unpack five-bit channels
        else copy_n(row.data(), static_cast<size_t>(layout.rowBytes), dest);  // Drop row padding
    }
    return image;
}

void writeBmp(const string& path, const Image& image){
    // Validate the caller's buffer before opening output
    if (image.channels != 1 && image.channels != 3){
        throw runtime_error("Expected one or three image channels.");
    }
    // Infer depth for images created in memory
    const int depth = image.bitDepth ? image.bitDepth : image.channels * 8;
    const Layout layout(image.width, image.height, depth);
    // Reject mismatched format or storage
    if (image.channels != (depth == 8 ? 1 : 3) || image.pixels.size() != layout.pixelBytes){
        throw runtime_error("Image buffer does not match its dimensions or format.");
    }
    const uint32_t offset = depth == 8 ? 1078 : 54;  // Only grayscale needs a palette
    const uint64_t total = offset + layout.diskBytes;  // Headers, palette and padded rows
    // File size field holds 32 bits
    if (total > UINT32_MAX) throw runtime_error("Output exceeds the BMP file size limit.");

    vector<unsigned char> row(static_cast<size_t>(layout.stride), 0);  // Zero all padding once
    ofstream out(path, ios::binary);
    if (!out) throw runtime_error("Cannot open output BMP: " + path);
    unsigned char header[54] = {'B', 'M'};  // Unused fields default to zero
    putLE(header + 2, static_cast<uint32_t>(total), 4);  // Total file size
    putLE(header + 10, offset, 4);  // First pixel offset
    putLE(header + 14, 40, 4);  // Information header size
    putLE(header + 18, image.width, 4);  // Pixels per row
    putLE(header + 22, image.height, 4);  // Positive for bottom-up storage
    putLE(header + 26, 1, 2);  // One color plane
    putLE(header + 28, depth, 2);  // Bits per stored pixel
    putLE(header + 34, static_cast<uint32_t>(layout.diskBytes), 4);  // Padded pixel bytes
    putLE(header + 46, depth == 8 ? 256 : 0, 4);  // Explicit palette length
    out.write(reinterpret_cast<const char*>(header), sizeof header);
    // Build the identity palette for grayscale output
    if (depth == 8){
        unsigned char palette[1024] = {};  // Reserved bytes stay zero
        for (int i = 0; i < 256; ++i){
            fill_n(palette + 4 * i, 3, static_cast<unsigned char>(i));  // B = G = R = index
        }
        out.write(reinterpret_cast<const char*>(palette), sizeof palette);
    }
    // Emit the last display row first
    for (int y = image.height - 1; y >= 0; --y){
        const unsigned char* src = image.pixels.data() + y * layout.rowBytes;  // Packed source row
        if (depth == 16) pack555(src, row.data(), image.width);  // Repack 16-bit color
        else copy_n(src, static_cast<size_t>(layout.rowBytes), row.data());  // Leave padding zero
        // Write the full aligned scanline
        out.write(reinterpret_cast<const char*>(row.data()), static_cast<streamsize>(row.size()));
        if (!out) throw runtime_error("Failed to write BMP pixel data: " + path);
    }
    out.close();  // Flush any buffered data
    // Catch deferred write errors
    if (!out) throw runtime_error("Failed to finish output BMP: " + path);
}
