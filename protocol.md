# Pi-ESP32 Parallel RGB565 Protocol

## Overview

Parallel RGB565 video transfer via GPIO with synchronization signals for proper frame/line timing.

## Data Format

**RGB565:** 16 bits per pixel
- R (Red): Bits 15-11 (5 bits) → 0-31
- G (Green): Bits 10-5 (6 bits) → 0-63  
- B (Blue): Bits 4-0 (5 bits) → 0-31

**Resolution:** 320×240 pixels  
**Frame Size:** 153,600 bytes (320 × 240 × 2)  
**Data Rate:** ~30 FPS = 2.4 MHz pixel clock nominal

## Pin Assignments

### Color Data (16 GPIO pins)
```
Red (5 bits):       GPIO 27, 26, 25, 24, 23  (MSB to LSB)
Green (6 bits):     GPIO 22, 21, 20, 19, 18, 17  (MSB to LSB)
Blue (5 bits):      GPIO 16, 15, 14, 13, 12  (MSB to LSB)
```

### Control Signals (3 GPIO pins)
```
PCLK (Pixel Clock): GPIO 8  (Rising edge latches color)
HSYNC (H. Sync):    GPIO 9  (High = active line, Low = retrace)
VSYNC (V. Sync):    GPIO 10 (High = active frame, Low = retrace)
```

### Ground
```
GND: Common ground between Pi and ESP32
```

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
