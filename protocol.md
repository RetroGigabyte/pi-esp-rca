# Pi-ESP32 Parallel Indexed Color Protocol

## Overview

Parallel indexed color (5-bit) video transfer via **8 GPIO pins** for minimum pin usage while maintaining full 30 FPS.

## Data Format

**Indexed Color:** 5 bits per pixel (32 colors max, using 17 NTSC colors)
- Color Index: Bits 4-0 → 0-31 (mapped to NTSC palette)

**Resolution:** 320×240 pixels  
**Frame Size:** 76,800 bytes (320 × 240 × 1) — **half of RGB565!**  
**Data Rate:** ~30 FPS ≈ 2.3 Mbps (slower than RGB565)  
**Total GPIO Pins:** **8** (vs 20 for RGB565 or 16 for raw RGB)

## Pin Assignments

### Color Data (5 GPIO pins)
```
COLOR[0] (LSB):  Pi GPIO 23 → ESP32 GPIO 11
COLOR[1]:        Pi GPIO 24 → ESP32 GPIO 12
COLOR[2]:        Pi GPIO 25 → ESP32 GPIO 13
COLOR[3]:        Pi GPIO 26 → ESP32 GPIO 14
COLOR[4] (MSB):  Pi GPIO 27 → ESP32 GPIO 15
```

### Control Signals (3 GPIO pins)
```
PCLK (Pixel Clock): Pi GPIO 8  → ESP32 GPIO 37 (Rising edge latches index)
HSYNC (H. Sync):    Pi GPIO 9  → ESP32 GPIO 36 (High = active line, Low = retrace)
VSYNC (V. Sync):    Pi GPIO 10 → ESP32 GPIO 35 (High = active frame, Low = retrace)
```

### Ground
```
GND: Pi GND → ESP32 GND (common reference)
```

## NTSC Color Palette

17 predefined colors (from previous RCA graphics project):

| Index | Color      | RGB      | Hue |
|-------|-----------|----------|-----|
| 0     | Black     | 000000   | —   |
| 1     | Red       | FF0000   | 0°  |
| 2     | Orange    | FF8000   | 30° |
| 3     | Yellow    | FFFF00   | 60° |
| 4     | Green     | 00FF00   | 120°|
| 5     | Cyan      | 00FFFF   | 180°|
| 6     | Blue      | 0000FF   | 240°|
| 7     | Magenta   | FF00FF   | 300°|
| 8     | White     | FFFFFF   | —   |
| 9-16  | Dark variants | —     | —   |

## Timing

### Pixel Clock (PCLK)
- **Frequency:** 1-2 MHz (1-0.5 µs period)
- **Rising edge:** ESP32 latches 16-bit color value from GPIO pins
- **Falling edge:** Can be used for setup time if needed

### Horizontal Sync (HSYNC)
- **Active state:** HIGH (during active pixels)
- **Inactive state:** LOW (during line retrace ~10-50 µs)
- **Timing:**
  - 320 pixels × 1 µs = 320 µs active line
  - 10 µs retrace
  - Total scanline = ~330 µs

### Vertical Sync (VSYNC)
- **Active state:** HIGH (during active frame)
- **Inactive state:** LOW (during frame retrace ~100-500 µs)
- **Timing:**
  - 240 lines × 330 µs = 79.2 ms active frame
  - 100 µs retrace
  - Total frame = ~79.3 ms @ 30 FPS

## Transfer Sequence

```
VSYNC HIGH (frame active)
  For Y = 0 to 239:
    HSYNC HIGH (line active)
      For X = 0 to 319:
        Set Color Data (R5 G6 B5)
        PCLK pulse (rising edge latches)
        Wait PCLK period (~1 µs)
    HSYNC LOW (line retrace)
    Wait retrace time (~10 µs)

VSYNC LOW (frame retrace)
Wait retrace time (~100 µs)
Repeat frame
```

## Data Setup

The Raspberry Pi must ensure valid color data on GPIO pins **before** PCLK rising edge:

```
|<-- Setup time (0.1 µs min) -->|<-- Hold time (0.1 µs min) -->|
    Color Data stable              PCLK pulse
                                   (rising edge latches)
```

## Performance Analysis

### Bandwidth Requirement
- **Pixel rate:** 320 × 240 × 30 FPS = 2.304 MPixels/sec
- **Data rate:** 2.304 M × 16 bits = 36.86 Mbps
- **GPIO toggle rate:** 1-2 MHz PCLK (feasible on Pi 4B)

### Frame Rate Calculation
- **Pixel clock:** 2 MHz (0.5 µs/pixel)
- **Active pixels:** 320 per line
- **Retrace time:** 10 µs per line
- **Total per line:** 320 × 0.5 + 10 = 170 µs
- **Total per frame:** 240 × 170 + 100 = 40.9 ms
- **Frame rate:** 24.4 FPS ✓

Alternative with 1 MHz clock:
- **Active pixels:** 320 × 1 = 320 µs
- **Retrace time:** 10 µs
- **Total per line:** 330 µs
- **Total per frame:** 240 × 330 + 100 = 79.3 ms
- **Frame rate:** 12.6 FPS (acceptable for low motion)

## Synchronization Strategy

### Sender (Pi) Approach
1. Use `time.sleep()` for coarse timing
2. Use GPIO.output() for all pin changes
3. Pre-generate full frame in memory
4. Calculate sleep times to maintain sync

### Receiver (ESP32) Approach
1. Use GPIO interrupts for PCLK (latch pixel)
2. Use GPIO interrupts for HSYNC (track line position)
3. Use GPIO interrupts for VSYNC (track frame boundary)
4. Double-buffer frames (receive in nextFrame, display from frame)

## Testing Sequence

1. **Hardware verification:**
   - Continuity check all GPIO connections
   - Measure voltages (Pi = 3.3V, ESP32 = 3.3V - compatible)

2. **Software verification:**
   - Enable serial debug output on both systems
   - Run color bar test pattern from Pi
   - Observe ESP32 pixel counter via serial
   - Verify pixelCount ≈ 320 × 240 per frame

3. **Video output:**
   - Integrate CompositeGraphics RCA output
   - Display received framebuffer
   - Verify colors on CRT display

4. **Live test:**
   - Send actual video from camera or HDMI capture
   - Measure latency (frame delay)
   - Optimize timing as needed

## Known Limitations

- **GPIO drive strength:** Pi outputs can only source/sink ~16 mA
  - Solution: May need level shifter or buffering if signal integrity poor
  
- **Real-time timing:** RPi OS is not real-time
  - Solution: Pre-buffer frame, use predictable timing, accept frame jitter
  
- **Noise immunity:** 3.3V signals with long wires
  - Solution: Keep GPIO runs short, use shielded cables, 100 nF bypass caps

- **Thermal:** ESP32 at full utilization + RCA output generation
  - Solution: Monitor temperature, may need thermal management

## Future Optimizations

1. **DMA transfer:** Use ESP32 DMA for faster pixel capture
2. **Hardware SPI:** Replace GPIO with parallel SPI (faster, cleaner)
3. **Compressed streams:** MJPEG or H.264 over WiFi instead of GPIO
4. **LVDS:** Use low-voltage differential signaling for longer runs
