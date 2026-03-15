//
// Created by divmone on 3/4/2026.
//

#ifndef LAB1_TEXTURE_H
#define LAB1_TEXTURE_H
#include <algorithm>
#include <cmath>
#include <memory>

#include "utils/stb_image.h"

struct Texture {
    Texture() = default;
    using stbPtr = std::unique_ptr<unsigned char, decltype(&stbi_image_free)>;

    Texture(unsigned char* data, int width, int height, int channels)
        : data(data, &stbi_image_free), width(width), height(height), channels(channels) {}

    stbPtr data;
    int width, height, channels;

    unsigned char* getPixel(int x, int y) const {
        x = std::clamp(x, 0, width  - 1);
        y = std::clamp(y, 0, height - 1);
        return data.get() + (y * width + x) * channels;
    }

    uint32_t sample(const float u, const float v) const {
        const int x = static_cast<int>(u * (width  - 1));
        const int y = static_cast<int>((1.0f - v) * (height - 1));

        const unsigned char* px = getPixel(x, y);

        const uint8_t r = px[0];
        const uint8_t g = px[1];
        const uint8_t b = px[2];

        return (r << 16) | (g << 8) | b;
    }
};

#endif //LAB1_TEXTURE_H