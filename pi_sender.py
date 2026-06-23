#!/usr/bin/env python3
"""
Raspberry Pi 4B GPIO driver for indexed color video output
Sends 5-bit color indices + sync signals to ESP32
Total: 8 GPIO pins (vs 20 for RGB565!)

Pin assignments:
- COLOR[0:4] = GPIO 23, 24, 25, 26, 27 (LSB to MSB)
- HSYNC = GPIO 9
- VSYNC = GPIO 10
- PCLK = GPIO 8 (pixel clock)
"""

import RPi.GPIO as GPIO
import time
from PIL import Image, ImageDraw
import sys

# GPIO pin definitions
GPIO_COLOR = [23, 24, 25, 26, 27]   # COLOR[0:4] - 5-bit color index
GPIO_VSYNC = 10
GPIO_HSYNC = 9
GPIO_PCLK = 8

# Display parameters
SCREEN_WIDTH = 320
SCREEN_HEIGHT = 240
PIXEL_CLOCK_US = 1.0  # Pixel clock period (~1 MHz)
FRAME_RATE = 30      # Target 30 FPS

# NTSC palette (17 colors from previous RCA project)
NTSC_PALETTE = [
    (0x00, 0x00, 0x00),  # 0: Black
    (0xFF, 0x00, 0x00),  # 1: Red
    (0xFF, 0x80, 0x00),  # 2: Orange
    (0xFF, 0xFF, 0x00),  # 3: Yellow
    (0x00, 0xFF, 0x00),  # 4: Green
    (0x00, 0xFF, 0xFF),  # 5: Cyan
    (0x00, 0x00, 0xFF),  # 6: Blue
    (0xFF, 0x00, 0xFF),  # 7: Magenta
    (0xFF, 0xFF, 0xFF),  # 8: White
    (0x80, 0x00, 0x00),  # 9: Dark Red
    (0x80, 0x40, 0x00),  # 10: Dark Orange
    (0x80, 0xFF, 0x00),  # 11: Dark Yellow
    (0x00, 0x40, 0x00),  # 12: Dark Green
    (0x00, 0x40, 0xFF),  # 13: Dark Cyan
    (0x00, 0x00, 0x80),  # 14: Dark Blue
    (0x80, 0x00, 0x80),  # 15: Dark Magenta
    (0xC0, 0xC0, 0xC0),  # 16: Gray
]

class IndexedColorSender:
    def __init__(self):
        GPIO.setmode(GPIO.BCM)
        self.setupPins()
        self.frameCount = 0
        self.pixelCount = 0

    def setupPins(self):
        """Configure GPIO pins as outputs"""
        allPins = GPIO_COLOR + [GPIO_VSYNC, GPIO_HSYNC, GPIO_PCLK]
        for pin in allPins:
            GPIO.setup(pin, GPIO.OUT)
            GPIO.output(pin, GPIO.LOW)
        print(f"Configured {len(allPins)} GPIO pins for output (8 pins total)")

    def setColorIndex(self, colorIndex):
        """Set GPIO pins to represent a 5-bit color index"""
        colorIndex = colorIndex & 0x1F  # 5-bit mask

        # Set COLOR[0:4] pins (GPIO 23-27 = bits 0-4)
        for i in range(5):
            bit = (colorIndex >> i) & 1
            GPIO.output(GPIO_COLOR[i], GPIO.HIGH if bit else GPIO.LOW)

    def rgbToColorIndex(self, r, g, b):
        """Find closest color index in NTSC palette for given RGB"""
        minDist = float('inf')
        bestIndex = 0

        for idx, (pr, pg, pb) in enumerate(NTSC_PALETTE):
            # Euclidean distance in RGB space
            dist = (r - pr) ** 2 + (g - pg) ** 2 + (b - pb) ** 2
            if dist < minDist:
                minDist = dist
                bestIndex = idx

        return bestIndex

    def pulsePixelClock(self):
        """Send a pixel clock pulse (rising edge latches data)"""
        GPIO.output(GPIO_PCLK, GPIO.HIGH)
        time.sleep(PIXEL_CLOCK_US * 0.1e-6)  # Hold high briefly
        GPIO.output(GPIO_PCLK, GPIO.LOW)
        time.sleep(PIXEL_CLOCK_US * 0.1e-6)  # Hold low briefly
        self.pixelCount += 1

    def sendLine(self, colorIndices):
        """Send a single scanline of color indices"""
        # HSYNC active (high)
        GPIO.output(GPIO_HSYNC, GPIO.HIGH)

        # Send all pixels in this line
        for colorIndex in colorIndices:
            self.setColorIndex(colorIndex)
            self.pulsePixelClock()
            time.sleep(PIXEL_CLOCK_US * 1e-6)

        # HSYNC inactive (low) during retrace
        GPIO.output(GPIO_HSYNC, GPIO.LOW)
        time.sleep(10e-6)  # Retrace time

    def sendFrame(self, frameBuffer):
        """Send a complete frame (array of color indices)"""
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
        """Generate a test frame with color gradient using indexed colors"""
        frameBuffer = []
        for y in range(SCREEN_HEIGHT):
            line = []
            for x in range(SCREEN_WIDTH):
                # Cycle through palette colors based on position
                colorIndex = ((x + y) // 30) % len(NTSC_PALETTE)
                line.append(colorIndex)
            frameBuffer.append(line)
        return frameBuffer

    def generateColorBars(self):
        """Generate color bar test pattern"""
        frameBuffer = []
        # Use first 8 colors from palette
        numBars = 8
        barWidth = SCREEN_WIDTH // numBars

        for y in range(SCREEN_HEIGHT):
            line = []
            for x in range(SCREEN_WIDTH):
                colorIndex = (x // barWidth) % numBars
                line.append(colorIndex)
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
        print("Usage: sudo python3 pi_sender.py <pattern> [count]")
        print("  pattern: gradient, bars")
        print("  count: number of frames to send (default: 30)")
        sys.exit(1)

    pattern = sys.argv[1]
    count = int(sys.argv[2]) if len(sys.argv) > 2 else 30

    try:
        sender = IndexedColorSender()
        print(f"Using {len(NTSC_PALETTE)} color palette (NTSC)")
        sender.sendTestFrames(count, pattern)
    except KeyboardInterrupt:
        print("\nInterrupted")
    except Exception as e:
        print(f"Error: {e}")
    finally:
        sender.cleanup()

if __name__ == "__main__":
    main()
