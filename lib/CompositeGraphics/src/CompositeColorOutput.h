#ifndef COMPOSITE_COLOR_OUTPUT_H
#define COMPOSITE_COLOR_OUTPUT_H

#include "CompositeGraphics.h"
// Note: video_out.h included separately when full RCA output is enabled

class CompositeColorOutput {
public:
    enum ColorMode {
        NTSC = 0,
        PAL = 1
    };

    static const int XRES = 320;
    static const int YRES = 240;

    int mode;

    CompositeColorOutput(int colorMode = NTSC) : mode(colorMode) {
        initializeVideo();
    }

    void initializeVideo() {
        // video_out.h handles hardware initialization
        // This is called when CompositeColorOutput is constructed
    }

    void render(CompositeGraphics& graphics) {
        // Convert RGB24 framebuffer to NTSC composite video
        // This would interface with the DMA/I2S hardware in video_out.h

        // For now, just store the pixel data
        // The actual video output is handled by the interrupt in video_out.h

        // TODO: Map RGB24 pixels to NTSC hue/brightness and update framebuffer
        for (int y = 0; y < graphics.height; y++) {
            for (int x = 0; x < graphics.width; x++) {
                int idx = (y * graphics.width + x) * 3;
                uint8_t r = graphics.pixels[idx];
                uint8_t g = graphics.pixels[idx+1];
                uint8_t b = graphics.pixels[idx+2];

                // Convert RGB to NTSC (simplified - full conversion in video_out.h)
                // This just stores the color for now
            }
        }
    }
};

#endif
