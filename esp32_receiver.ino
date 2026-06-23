/*
  Pi-ESP32-RCA Video Bridge
  ESP32 firmware: Receive RGB565 pixels via GPIO from Raspberry Pi
  Output to RCA composite video

  Pin assignments (16-bit RGB565 + sync signals):
  - Data lines: GPIO 0-15 (R4-0 on 15,14,13,12,11; G5-0 on 10,9,8,7,6,5; B4-0 on 4,3,2,1,0)
  - VSYNC: GPIO 35 (input, interrupt)
  - HSYNC: GPIO 36 (input, interrupt)
  - PCLK: GPIO 37 (input, interrupt - pixel clock)
*/

#include <stdint.h>
#include <string.h>

// Resolution
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240
#define FRAME_BUFFER_SIZE (SCREEN_WIDTH * SCREEN_HEIGHT * 2)  // RGB565 = 2 bytes/pixel

// GPIO pin definitions
#define GPIO_DATA_PORT_REG GPIOA_IDR  // Port to read 16-bit color data
#define GPIO_PCLK 37   // Pixel clock input (rising edge = latch pixel)
#define GPIO_HSYNC 36  // Horizontal sync (active high)
#define GPIO_VSYNC 35  // Vertical sync (active high)

// Framebuffer - stores current frame being displayed + next frame being received
uint16_t frameBuffer[SCREEN_HEIGHT][SCREEN_WIDTH];
uint16_t nextFrameBuffer[SCREEN_HEIGHT][SCREEN_WIDTH];

// Reception state
volatile uint16_t pixelX = 0;
volatile uint16_t pixelY = 0;
volatile bool frameComplete = false;
volatile bool vsyncActive = false;
volatile bool hsyncActive = false;
volatile uint32_t pixelCount = 0;

// Composite graphics output (using library from previous project)
// Would integrate CompositeGraphics library here for RCA output
HardwareSerial debugSerial(0);

// ISR for pixel clock - latches color data on rising edge
void IRAM_ATTR onPixelClock() {
    // Read 16-bit color from GPIO pins
    uint16_t color = 0;

    // Read R4-0 from GPIO 15,14,13,12,11
    color |= ((gpio_get(15) ? 1 : 0) << 15);
    color |= ((gpio_get(14) ? 1 : 0) << 14);
    color |= ((gpio_get(13) ? 1 : 0) << 13);
    color |= ((gpio_get(12) ? 1 : 0) << 12);
    color |= ((gpio_get(11) ? 1 : 0) << 11);

    // Read G5-0 from GPIO 10,9,8,7,6,5
    color |= ((gpio_get(10) ? 1 : 0) << 10);
    color |= ((gpio_get(9) ? 1 : 0) << 9);
    color |= ((gpio_get(8) ? 1 : 0) << 8);
    color |= ((gpio_get(7) ? 1 : 0) << 7);
    color |= ((gpio_get(6) ? 1 : 0) << 6);
    color |= ((gpio_get(5) ? 1 : 0) << 5);

    // Read B4-0 from GPIO 4,3,2,1,0
    color |= ((gpio_get(4) ? 1 : 0) << 4);
    color |= ((gpio_get(3) ? 1 : 0) << 3);
    color |= ((gpio_get(2) ? 1 : 0) << 2);
    color |= ((gpio_get(1) ? 1 : 0) << 1);
    color |= ((gpio_get(0) ? 1 : 0) << 0);

    // Store pixel if within active frame bounds
    if (hsyncActive && vsyncActive && pixelX < SCREEN_WIDTH && pixelY < SCREEN_HEIGHT) {
        nextFrameBuffer[pixelY][pixelX] = color;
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
    Serial.println("\n\nPi-ESP32-RCA Receiver starting...");

    // Initialize framebuffers
    memset(frameBuffer, 0, FRAME_BUFFER_SIZE);
    memset(nextFrameBuffer, 0, FRAME_BUFFER_SIZE);

    // Configure data GPIO pins as inputs
    for (int i = 0; i < 16; i++) {
        pinMode(i, INPUT);
    }

    // Configure sync pins as inputs
    pinMode(GPIO_PCLK, INPUT);
    pinMode(GPIO_HSYNC, INPUT);
    pinMode(GPIO_VSYNC, INPUT);

    // Attach interrupts
    attachInterrupt(GPIO_PCLK, onPixelClock, RISING);
    attachInterrupt(GPIO_HSYNC, onHsync, CHANGE);
    attachInterrupt(GPIO_VSYNC, onVsync, CHANGE);

    Serial.println("GPIO receivers configured");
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

// Test pattern generator for debugging (if no Pi signal)
void generateTestPattern() {
    for (int y = 0; y < SCREEN_HEIGHT; y++) {
        for (int x = 0; x < SCREEN_WIDTH; x++) {
            // Create color gradient
            uint8_t r = (x * 255) / SCREEN_WIDTH;
            uint8_t g = (y * 255) / SCREEN_HEIGHT;
            uint8_t b = ((x + y) * 255) / (SCREEN_WIDTH + SCREEN_HEIGHT);

            // Convert RGB888 to RGB565
            uint16_t color = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
            frameBuffer[y][x] = color;
        }
    }
}
