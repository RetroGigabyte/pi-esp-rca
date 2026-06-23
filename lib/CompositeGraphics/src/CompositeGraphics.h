#ifndef COMPOSITE_GRAPHICS_H
#define COMPOSITE_GRAPHICS_H

#include <cstring>
#include <cstdint>

class CompositeGraphics {
public:
    int width, height;
    uint8_t* pixels;
    bool allocated;

    CompositeGraphics(int w, int h) : width(w), height(h), pixels(nullptr), allocated(false) {
        // Don't allocate yet - do it in setup() to avoid startup memory issues
    }

    void allocate() {
        if (!allocated) {
            pixels = (uint8_t*)malloc(width * height * 3);
            allocated = (pixels != nullptr);
            if (allocated) {
                clear(0);
            }
        }
    }

    ~CompositeGraphics() {
        if (allocated && pixels) {
            free(pixels);
        }
    }

    void clear(uint32_t color) {
        uint8_t r = (color >> 16) & 0xFF;
        uint8_t g = (color >> 8) & 0xFF;
        uint8_t b = color & 0xFF;

        for (int i = 0; i < width * height; i++) {
            pixels[i*3] = r;
            pixels[i*3+1] = g;
            pixels[i*3+2] = b;
        }
    }

    void setPixel(int x, int y, uint8_t r, uint8_t g, uint8_t b) {
        if (x < 0 || x >= width || y < 0 || y >= height) return;
        int idx = (y * width + x) * 3;
        pixels[idx] = r;
        pixels[idx+1] = g;
        pixels[idx+2] = b;
    }

    void dot(int x, int y, uint8_t r, uint8_t g, uint8_t b) {
        setPixel(x, y, r, g, b);
    }
};

#endif
