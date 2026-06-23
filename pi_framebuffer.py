#!/usr/bin/env python3
"""
Raspberry Pi 4B framebuffer capture and transmission
Captures /dev/fb0, quantizes to 16 NTSC colors, sends over serial to ESP32

Usage:
    python3 pi_framebuffer.py /dev/ttyUSB0
    (for ESP32 plugged into USB)
"""

import sys
import struct
import time
from PIL import Image
import serial
import numpy as np

# NTSC color palette (16 colors)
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
]

# Resolution
SCREEN_WIDTH = 320
SCREEN_HEIGHT = 240
FRAMEBUFFER_DEVICE = "/dev/fb0"
FRAME_START = 0xAA

class FramebufferCapture:
    def __init__(self, serial_port, baud_rate=2000000):
        self.serial_port = serial.Serial(serial_port, baud_rate, timeout=1)
        self.frameCount = 0
        self.startTime = time.time()
        print(f"Connected to {serial_port} at {baud_rate} bps")

    def capture_framebuffer(self):
        """Capture raw framebuffer from /dev/fb0"""
        try:
            with open(FRAMEBUFFER_DEVICE, 'rb') as fb:
                # Read first SCREEN_WIDTH * SCREEN_HEIGHT * 4 bytes (RGBA)
                frameData = fb.read(SCREEN_WIDTH * SCREEN_HEIGHT * 4)

                # Convert to RGB image
                image = Image.frombytes('RGBA', (SCREEN_WIDTH, SCREEN_HEIGHT), frameData)
                return image.convert('RGB')
        except Exception as e:
            print(f"Error reading framebuffer: {e}")
            return None

    def quantize_to_palette(self, image):
        """Quantize image to 16 NTSC colors using nearest neighbor"""
        imageArray = np.array(image)
        paletteArray = np.array(NTSC_PALETTE, dtype=np.uint8)

        # Reshape for broadcasting
        pixels = imageArray.reshape(-1, 3)

        # Find nearest color in palette for each pixel
        distances = np.zeros((len(pixels), len(NTSC_PALETTE)))
        for i, color in enumerate(NTSC_PALETTE):
            distances[:, i] = np.sum((pixels - np.array(color)) ** 2, axis=1)

        quantized = np.argmin(distances, axis=1)
        quantized = quantized.reshape(SCREEN_HEIGHT, SCREEN_WIDTH)

        return quantized.astype(np.uint8)

    def send_frame(self, quantizedFrame):
        """Send indexed color frame over serial"""
        try:
            # Send frame start marker
            self.serial_port.write(bytes([FRAME_START]))

            # Send frame data (row by row)
            for y in range(SCREEN_HEIGHT):
                for x in range(SCREEN_WIDTH):
                    colorIndex = quantizedFrame[y, x] & 0x0F
                    self.serial_port.write(bytes([colorIndex]))

            self.frameCount += 1
            return True
        except Exception as e:
            print(f"Serial write error: {e}")
            return False

    def run(self, target_fps=15):
        """Continuously capture and send frames"""
        frame_interval = 1.0 / target_fps

        print(f"Starting capture loop at {target_fps} FPS")
        print("Press Ctrl+C to stop\n")

        try:
            while True:
                frameStart = time.time()

                # Capture framebuffer
                image = self.capture_framebuffer()
                if image is None:
                    continue

                # Quantize to 16 colors
                quantized = self.quantize_to_palette(image)

                # Send over serial
                if self.send_frame(quantized):
                    elapsed = time.time() - self.startTime
                    fps = self.frameCount / elapsed if elapsed > 0 else 0

                    if self.frameCount % 30 == 0:
                        print(f"Frame {self.frameCount} | FPS: {fps:.1f} | "
                              f"Elapsed: {elapsed:.1f}s")

                # Maintain target frame rate
                frameTime = time.time() - frameStart
                if frameTime < frame_interval:
                    time.sleep(frame_interval - frameTime)

        except KeyboardInterrupt:
            print("\n\nCapture stopped")
            elapsed = time.time() - self.startTime
            fps = self.frameCount / elapsed if elapsed > 0 else 0
            print(f"Total frames: {self.frameCount} | Average FPS: {fps:.1f}")
        finally:
            self.serial_port.close()
            print("Serial port closed")

def main():
    if len(sys.argv) < 2:
        print("Usage: python3 pi_framebuffer.py <serial_port>")
        print("Example: python3 pi_framebuffer.py /dev/ttyUSB0")
        print("\nCommon serial ports:")
        print("  /dev/ttyUSB0 - USB to serial adapter")
        print("  /dev/ttyACM0 - ESP32 via USB")
        sys.exit(1)

    serial_port = sys.argv[1]

    try:
        capture = FramebufferCapture(serial_port)
        capture.run(target_fps=15)
    except FileNotFoundError as e:
        print(f"Error: {e}")
        print(f"Serial port {serial_port} not found")
    except Exception as e:
        print(f"Error: {e}")

if __name__ == "__main__":
    main()
