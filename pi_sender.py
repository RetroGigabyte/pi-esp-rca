#!/usr/bin/env python3
"""
Raspberry Pi 4B GPIO driver for parallel RGB565 video output
Sends 16-bit color data + sync signals to ESP32

Pin assignments:
- R[4:0] = GPIO 27, 26, 25, 24, 23
- G[5:0] = GPIO 22, 21, 20, 19, 18, 17
- B[4:0] = GPIO 16, 15, 14, 13, 12
- VSYNC = GPIO 10
- HSYNC = GPIO 9
- PCLK = GPIO 8 (pixel clock)
"""

import RPi.GPIO as GPIO
import time
from PIL import Image, ImageDraw
import sys

# GPIO pin definitions
GPIO_R = [27, 26, 25, 24, 23]        # R4-R0
GPIO_G = [22, 21, 20, 19, 18, 17]    # G5-G0
GPIO_B = [16, 15, 14, 13, 12]        # B4-B0
GPIO_VSYNC = 10
GPIO_HSYNC = 9
GPIO_PCLK = 8

# Display parameters
SCREEN_WIDTH = 320
SCREEN_HEIGHT = 240
PIXEL_CLOCK_US = 1.0  # Pixel clock period in microseconds (~1 MHz)
FRAME_RATE = 30      # Target 30 FPS

class RGBSender:
    def __init__(self):
        GPIO.setmode(GPIO.BCM)
        self.setupPins()
        self.frameCount = 0
        self.pixelCount = 0

    def setupPins(self):
        """Configure GPIO pins as outputs"""
        allPins = GPIO_R + GPIO_G + GPIO_B + [GPIO_VSYNC, GPIO_HSYNC, GPIO_PCLK]
        for pin in allPins:
            GPIO.setup(pin, GPIO.OUT)
            GPIO.output(pin, GPIO.LOW)
        print(f"Configured {len(allPins)} GPIO pins for output")

    def setRGB565(self, color):
        """Set GPIO pins to represent an RGB565 color value"""
        # Extract components
        r = (color >> 11) & 0x1F   # 5 bits
        g = (color >> 5) & 0x3F    # 6 bits
        b = color & 0x1F           # 5 bits

        # Set R pins (GPIO 27, 26, 25, 24, 23 = R4, R3, R2, R1, R0)
        for i in range(5):
            bit = (r >> (4 - i)) & 1
            GPIO.output(GPIO_R[i], GPIO.HIGH if bit else GPIO.LOW)

        # Set G pins (GPIO 22, 21, 20, 19, 18, 17 = G5, G4, G3, G2, G1, G0)
        for i in range(6):
            bit = (g >> (5 - i)) & 1
            GPIO.output(GPIO_G[i], GPIO.HIGH if bit else GPIO.LOW)

        # Set B pins (GPIO 16, 15, 14, 13, 12 = B4, B3, B2, B1, B0)
        for i in range(5):
            bit = (b >> (4 - i)) & 1
            GPIO.output(GPIO_B[i], GPIO.HIGH if bit else GPIO.LOW)

    def pulsePixelClock(self):
        """Send a pixel clock pulse (rising edge latches data)"""
        GPIO.output(GPIO_PCLK, GPIO.HIGH)
        time.sleep(PIXEL_CLOCK_US * 0.1e-6)  # Hold high briefly
        GPIO.output(GPIO_PCLK, GPIO.LOW)
        time.sleep(PIXEL_CLOCK_US * 0.1e-6)  # Hold low briefly
        self.pixelCount += 1

    def sendLine(self, pixels):
        """Send a single scanline of pixels"""
        # HSYNC active (high)
        GPIO.output(GPIO_HSYNC, GPIO.HIGH)

        # Send all pixels in this line
        for color in pixels:
            self.setRGB565(color)
            self.pulsePixelClock()
            time.sleep(PIXEL_CLOCK_US * 1e-6)

        # HSYNC inactive (low) during retrace
        GPIO.output(GPIO_HSYNC, GPIO.LOW)
        time.sleep(10e-6)  # Retrace time

    def sendFrame(self, frameBuffer):
        """Send a complete frame"""
        # VSYNC active (high)
        GPIO.output(GPIO_VSYNC, GPIO.HIGH)

        # Send all scanlines
        for y in range(SCREEN_HEIGHT):
            line = frameBuffer[y]
            self.sendLine(line)

        # VSYNC inactive (low) during retrace
        GPIO.output(GPIO_VSYNC, GPIO.LOW)
        time.sleep(100e-6)  # Frame retrace time

        self.frameCount += 1

    def generateTestPattern(self):
        """Generate a test frame with color gradient"""
        frameBuffer = []
        for y in range(SCREEN_HEIGHT):
            line = []
            for x in range(SCREEN_WIDTH):
                # Color gradient
                r = int((x / SCREEN_WIDTH) * 31)      # 5 bits
                g = int((y / SCREEN_HEIGHT) * 63)     # 6 bits
                b = int(((x + y) / (SCREEN_WIDTH + SCREEN_HEIGHT)) * 31)  # 5 bits

                # Pack into RGB565
                color = (r << 11) | (g << 5) | b
                line.append(color)
            frameBuffer.append(line)
        return frameBuffer

    def generateColorBars(self):
        """Generate color bar test pattern"""
        frameBuffer = []
        colors = [
            0xF800,  # Red
            0xFC00,  # Orange
            0xFFE0,  # Yellow
            0x07E0,  # Green
            0x001F,  # Blue
            0xF81F,  # Magenta
            0xFFFF,  # White
            0x0000,  # Black
        ]
        barWidth = SCREEN_WIDTH // len(colors)

        for y in range(SCREEN_HEIGHT):
            line = []
            for x in range(SCREEN_WIDTH):
                colorIdx = (x // barWidth) % len(colors)
                line.append(colors[colorIdx])
            frameBuffer.append(line)
        return frameBuffer

    def sendTestFrames(self, count=30, pattern="gradient"):
        """Send test frames continuously"""
        print(f"Sending {count} test frames ({pattern} pattern)...")

        if pattern == "gradient":
            testFrame = self.generateTestPattern()
        elif pattern == "bars":
            testFrame = self.generateColorBars()
        else:
            testFrame = self.generateTestPattern()

        startTime = time.time()
        for i in range(count):
            self.sendFrame(testFrame)
            elapsed = time.time() - startTime
            fps = (i + 1) / elapsed if elapsed > 0 else 0
            print(f"Frame {i+1}/{count} | FPS: {fps:.1f} | Pixels: {self.pixelCount}")

    def cleanup(self):
        """Clean up GPIO"""
        GPIO.cleanup()
        print("GPIO cleaned up")

def main():
    if len(sys.argv) < 2:
        print("Usage: python3 pi_sender.py <pattern> [count]")
        print("  pattern: gradient, bars")
        print("  count: number of frames to send (default: 30)")
        sys.exit(1)

    pattern = sys.argv[1]
    count = int(sys.argv[2]) if len(sys.argv) > 2 else 30

    try:
        sender = RGBSender()
        sender.sendTestFrames(count, pattern)
    except KeyboardInterrupt:
        print("\nInterrupted")
    except Exception as e:
        print(f"Error: {e}")
    finally:
        sender.cleanup()

if __name__ == "__main__":
    main()
