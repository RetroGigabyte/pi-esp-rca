/*
  Pi-ESP32-RCA Video Bridge (Serial Framebuffer Mode)
  ESP32 firmware: Receive indexed color video via USB serial from Raspberry Pi
  Output to RCA composite video

  Serial protocol:
  - USB serial at 115200 baud
  - Receive raw frame data: 320×240 = 76,800 bytes per frame
  - Each byte = 4-bit color index (0-15)
  - Frame format: [0xAA] [76,800 indexed bytes]
  - Frame rate: 15 FPS

  No GPIO wiring needed — just USB serial cable!
*/

#include <stdint.h>
#include <string.h>
#include "CompositeGraphics.h"
#include "CompositeColorOutput.h"

// Resolution
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240
#define FRAME_BUFFER_SIZE (SCREEN_WIDTH * SCREEN_HEIGHT)

// Serial protocol
#define FRAME_START 0xAA
#define BAUD_RATE 115200

// NTSC palette (16 colors)
const uint16_t NTSCPalette[16] = {
    0x0000,  // 0: Black
    0xF800,  // 1: Red
    0xFC00,  // 2: Orange
    0xFFE0,  // 3: Yellow
    0x07E0,  // 4: Green
    0x07FF,  // 5: Cyan
    0x001F,  // 6: Blue
    0xF81F,  // 7: Magenta
    0xFFFF,  // 8: White
    0x8000,  // 9: Dark Red
    0x8400,  // 10: Dark Orange
    0x8FE0,  // 11: Dark Yellow
    0x0400,  // 12: Dark Green
    0x041F,  // 13: Dark Cyan
    0x0010,  // 14: Dark Blue
    0x8010,  // 15: Dark Magenta
};

// Graphics and RCA output (static allocation - no heap needed)
CompositeGraphics graphics(CompositeColorOutput::XRES, CompositeColorOutput::YRES);
CompositeColorOutput composite(CompositeColorOutput::NTSC);

// Framebuffer - single buffer (76.8KB)
uint8_t frameBuffer[SCREEN_HEIGHT * SCREEN_WIDTH];

// Reception state
volatile uint32_t bytesReceived = 0;
volatile bool frameComplete = false;
volatile uint32_t frameCount = 0;
volatile unsigned long lastFrameTime = 0;

void setup() {
    // Initialize serial at high speed
    Serial.begin(BAUD_RATE);
    delay(1000);

    // Ensure serial is flushed and ready
    while (!Serial.availableForWrite()) {
        delay(10);
    }

    Serial.println("\n\nPi-ESP32-RCA Bridge (Serial Mode) starting...");
    Serial.print("Baud rate: ");
    Serial.print(BAUD_RATE);
    Serial.println(" bps");
    Serial.println("Resolution: 320x240");
    Serial.println("Colors: 16 (4-bit indexed)");
    Serial.println("Frame rate: 15 FPS");
    Serial.println("Free DRAM: ");
    Serial.print(ESP.getFreeHeap());
    Serial.println(" bytes");
    Serial.println("Waiting for video stream from Raspberry Pi...\n");

    // Initialize framebuffer
    memset(frameBuffer, 0, FRAME_BUFFER_SIZE);

    // Allocate graphics buffer for RCA rendering
    graphics.allocate();
    if (!graphics.allocated) {
        Serial.println("ERROR: Failed to allocate graphics buffer!");
    }

    lastFrameTime = millis();
}

void loop() {
    // Check for incoming serial data
    while (Serial.available()) {
        uint8_t byte = Serial.read();

        // Look for frame start marker
        if (byte == FRAME_START) {
            bytesReceived = 0;
            continue;
        }

        // If we've seen frame start, receive frame data
        if (bytesReceived < FRAME_BUFFER_SIZE) {
            // Store 4-bit color index directly to framebuffer
            frameBuffer[bytesReceived] = byte & 0x0F;
            bytesReceived++;

            // Frame complete when we've received all pixels
            if (bytesReceived == FRAME_BUFFER_SIZE) {
                frameComplete = true;
                frameCount++;

                unsigned long currentTime = millis();
                unsigned long frameDelta = currentTime - lastFrameTime;
                lastFrameTime = currentTime;

                if (frameCount % 30 == 0) {
                    float fps = 1000.0f / frameDelta;
                    Serial.print("Frame ");
                    Serial.print(frameCount);
                    Serial.print(" | FPS: ");
                    Serial.print(fps, 1);
                    Serial.print(" | Bytes: ");
                    Serial.println(FRAME_BUFFER_SIZE);
                }
            }
        }
    }

    // Render frame to RCA if new frame received
    if (frameComplete) {
        frameComplete = false;
        renderFrameToRCA();
    }

    // Monitor reception
    static unsigned long lastStatus = 0;
    if (millis() - lastStatus > 5000) {
        lastStatus = millis();
        Serial.print("Status: ");
        Serial.print(frameCount);
        Serial.println(" frames received");
    }

    delay(10);
}

// Render indexed color framebuffer to RCA composite
void renderFrameToRCA() {
    if (!graphics.allocated || !graphics.pixels) {
        return;  // Graphics buffer not available
    }

    graphics.clear(0);  // Clear to black

    // Draw each pixel from indexed color to RGB
    for (int y = 0; y < SCREEN_HEIGHT; y++) {
        for (int x = 0; x < SCREEN_WIDTH; x++) {
            int index = y * SCREEN_WIDTH + x;
            uint8_t colorIndex = frameBuffer[index] & 0x0F;
            uint16_t rgb565 = NTSCPalette[colorIndex];

            // Extract RGB from RGB565
            uint8_t r = (rgb565 >> 11) << 3;      // 5 bits to 8 bits
            uint8_t g = ((rgb565 >> 5) & 0x3F) << 2;  // 6 bits to 8 bits
            uint8_t b = (rgb565 & 0x1F) << 3;     // 5 bits to 8 bits

            graphics.setPixel(x, y, r, g, b);
        }
    }

    // Render to composite output
    composite.render(graphics);
}
