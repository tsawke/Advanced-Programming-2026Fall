#ifndef CS219_IMAGE_H
#define CS219_IMAGE_H

#include <string>
#include <vector>

// Shared representation for all bit depths
struct Image{
    int width;  // Pixels per row
    int height;  // Rows in display order
    int channels;  // 1 for gray, 3 for color
    // Top-down rows, no padding
    std::vector<unsigned char> pixels;  // Gray or interleaved B, G, R
    int bitDepth = 0;  // File depth, 0 infers 8 or 24
};

// File rows to packed pixels and back
Image readBmp(const std::string& path);
void writeBmp(const std::string& path, const Image& image);

// Clamp before computing a pixel address
int clampIndex(long index, int length);

// Each result owns its pixel buffer
Image resizeNearest(const Image& input, int width, int height);  // Cached columns
Image resizeNearestBaseline(const Image& input, int width, int height);  // Uncached control
Image resizeBilinear(const Image& input, int width, int height);  // Four neighbors
Image resizeArea(const Image& input, int width, int height);  // Shrink or keep size
Image resizeParallel(const Image& input, int width, int height, int threads);  // Disjoint row ranges

#endif
