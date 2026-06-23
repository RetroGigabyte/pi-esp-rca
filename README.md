# Pi-ESP32-RCA Video Bridge

**Goal:** Stream video from Raspberry Pi 4B to ESP32 via GPIO, output to RCA composite.

## Architecture

- **Raspberry Pi 4B**: GPIO output driver, converts image to indexed color, sends palette indices
- **ESP32**: GPIO input receiver (5-bit color index), palette lookup, RCA composite output

## Pin Configuration

### GPIO Data Lines (5-bit indexed color)
- `COLOR[4:0]` = Pi GPIO 27, 26, 25, 24, 23 → ESP32 GPIO 15, 14, 13, 12, 11

### Control Signals
- `VSYNC` = Pi GPIO 10 → ESP32 GPIO 35 (input only)
- `HSYNC` = Pi GPIO 9 → ESP32 GPIO 36 (input only)
- `PCLK` = Pi GPIO 8 → ESP32 GPIO 37 (input only)
- `GND` = Common ground

## Data Format

**Resolution:** 320×240  
**Color Format:** Indexed palette (5 bits = 32 colors max, using 17 NTSC colors)  
**Frame Size:** 320 × 240 bytes = 76,800 bytes (half of RGB565!)  
**Framebuffer Size:** ~78KB (tight but fits in ESP32 RAM)  
**Data Rate:** ~30 FPS = 2.3 MB/sec  
**Total GPIO Pins:** 8 (5 data + 3 sync)

## Timing

- PCLK: Rising edge latches 16-bit color value
- HSYNC: Goes low during line retrace, high during active line
- VSYNC: Goes low during frame retrace, high during active frame

## Files

- `esp32_receiver.ino` - ESP32 firmware (GPIO input + RCA output)
- `pi_sender.py` - Raspberry Pi GPIO driver (send test pattern)
- `protocol.md` - Timing and protocol details

## Status

- [ ] ESP32 GPIO interrupt handler
- [ ] Framebuffer allocation
- [ ] Composite video output integration
- [ ] Pi GPIO sender (test pattern)
- [ ] Cross-system testing
