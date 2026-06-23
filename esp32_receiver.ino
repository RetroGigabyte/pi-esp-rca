/*
  Pi-ESP32-RCA Video Bridge
  ESP32 firmware: Receive 5-bit indexed color pixels via GPIO from Raspberry Pi
  Output to RCA composite video

  Pin assignments (5-bit indexed color + sync signals):
  - Data lines: GPIO 11,12,13,14,15 (COLOR[0:4] from Pi GPIO 23,24,25,26,27)
  - VSYNC: GPIO 35 (input, interrupt)
  - HSYNC: GPIO 36 (input, interrupt)
  - PCLK: GPIO 37 (input, interrupt - pixel clock)

  Total: 8 GPIO pins (vs 20 for RGB565!)
*/

#include <stdint.h>
#include <string.h>

// Resolution
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240
#define FRAME_BUFFER_SIZE (SCREEN_WIDTH * SCREEN_HEIGHT)  // 1 byte/pixel (indexed)

// GPIO pin definitions for 5-bit color index
#define GPIO_COLOR_0 11  // LSB
#define GPIO_COLOR_1 12
#define GPIO_COLOR_2 13
#define GPIO_COLOR_3 14
#define GPIO_COLOR_4 15  // MSB
#define GPIO_PCLK 37     // Pixel clock (rising edge = latch)
#define GPIO_HSYNC 36    // Horizontal sync
#define GPIO_VSYNC 35    // Vertical sync

// NTSC palette (17 colors from previous RCA project)
const uint16_t NTSCPalette[32] = {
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
    0xC618,  // 16: Gray
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000  // Padding
};

// Framebuffer - stores current frame being displayed + next frame being received
uint8_t frameBuffer[SCREEN_HEIGHT][SCREEN_WIDTH];
uint8_t nextFrameBuffer[SCREEN_HEIGHT][SCREEN_WIDTH];

// Reception state
volatile uint16_t pixelX = 0;
volatile uint16_t pixelY = 0;
volatile bool frameComplete = false;
volatile bool vsyncActive = false;
volatile bool hsyncActive = false;
volatile uint32_t pixelCount = 0;

// ISR for pixel clock - latches 5-bit color index on rising edge
void IRAM_ATTR onPixelClock() {
    // Read 5-bit color index from GPIO pins
    uint8_t colorIndex = 0;

    // Read COLOR[0:4] from GPIO 11-15
    colorIndex |= ((digitalRead(GPIO_COLOR_0) ? 1 : 0) << 0);
    colorIndex |= ((digitalRead(GPIO_COLOR_1) ? 1 : 0) << 1);
    colorIndex |= ((digitalRead(GPIO_COLOR_2) ? 1 : 0) << 2);
    colorIndex |= ((digitalRead(GPIO_COLOR_3) ? 1 : 0) << 3);
    colorIndex |= ((digitalRead(GPIO_COLOR_4) ? 1 : 0) << 4);

    // Store pixel index if within active frame bounds
    if (hsyncActive && vsyncActive && pixelX < SCREEN_WIDTH && pixelY < SCREEN_HEIGHT) {
        nextFrameBuffer[pixelY][pixelX] = colorIndex & 0x1F;  // 5-bit mask
    }

    pixelX++;
    if (pixelX >= SCREEN_WIDTH) {
        pixelX = 0;
        pixelY++;
    }
    pixelCount++;
}

// ISR for HSYNC - signals end of line
void IRAM_ATTR onHsync() {
    hsyncActive = gpio_get(GPIO_HSYNC) ? true : false;
    if (!hsyncActive) {
        // Line retrace - reset X position
        pixelX = 0;
    }
}

// ISR for VSYNC - signals frame boundary
void IRAM_ATTR onVsync() {
    vsyncActive = gpio_get(GPIO_VSYNC) ? true : false;
    if (!vsyncActive) {
        // Frame retrace - swap buffers and signal frame complete
        memcpy(frameBuffer, nextFrameBuffer, FRAME_BUFFER_SIZE);
        frameComplete = true;
        pixelY = 0;
        pixelX = 0;
    }
}

void setup() {
    // Initialize serial for debug output
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n\nPi-ESP32-RCA Receiver (Indexed Color) starting...");

    // Initialize framebuffers
    memset(frameBuffer, 0, FRAME_BUFFER_SIZE);
    memset(nextFrameBuffer, 0, FRAME_BUFFER_SIZE);

    // Configure 5-bit color index input pins
    pinMode(GPIO_COLOR_0, INPUT);
    pinMode(GPIO_COLOR_1, INPUT);
    pinMode(GPIO_COLOR_2, INPUT);
    pinMode(GPIO_COLOR_3, INPUT);
    pinMode(GPIO_COLOR_4, INPUT);

    // Configure sync pins as inputs
    pinMode(GPIO_PCLK, INPUT);
    pinMode(GPIO_HSYNC, INPUT);
    pinMode(GPIO_VSYNC, INPUT);

    // Attach interrupts
    attachInterrupt(GPIO_PCLK, onPixelClock, RISING);
    attachInterrupt(GPIO_HSYNC, onHsync, CHANGE);
    attachInterrupt(GPIO_VSYNC, onVsync, CHANGE);

    Serial.println("GPIO receivers configured (8 pins: 5 data + 3 sync)");
    Serial.println("Color palette: 17 NTSC colors (32 max)");
    Serial.println("Waiting for video signal from Raspberry Pi...");
}

void loop() {
    // Monitor frame reception
    static uint32_t lastPixelCount = 0;
    static unsigned long lastPrint = 0;

    if (millis() - lastPrint > 1000) {
        lastPrint = millis();

        uint32_t pixelsThisSecond = pixelCount - lastPixelCount;
        lastPixelCount = pixelCount;

        Serial.print("Pixels/sec: ");
        Serial.print(pixelsThisSecond);
        Serial.print(" | X=");
        Serial.print(pixelX);
        Serial.print(" Y=");
        Serial.print(pixelY);
        Serial.print(" | Frame complete: ");
        Serial.println(frameComplete ? "YES" : "NO");

        if (frameComplete) {
            frameComplete = false;
            Serial.println("Frame received!");

            // TODO: Output frame to RCA composite video
            // Would call graphics.drawFrame(frameBuffer) here
        }
    }

    delay(100);
}

// Convert indexed color framebuffer to RGB565 for graphics output
uint16_t getFramePixelRGB565(int x, int y) {
    if (x < 0 || x >= SCREEN_WIDTH || y < 0 || y >= SCREEN_HEIGHT) {
        return 0;
    }
    uint8_t colorIndex = frameBuffer[y][x];
    return NTSCPalette[colorIndex & 0x1F];
}

// Test pattern generator for debugging (if no Pi signal)
void generateTestPattern() {
    // Generate color bar pattern with palette indices
    uint8_t barWidth = SCREEN_WIDTH / 8;
    for (int y = 0; y < SCREEN_HEIGHT; y++) {
        for (int x = 0; x < SCREEN_WIDTH; x++) {
            uint8_t colorIndex = (x / barWidth) % 8;  // Cycle through first 8 colors
            frameBuffer[y][x] = colorIndex;
        }
    }
    Serial.println("Test pattern generated (color bars)");
}
