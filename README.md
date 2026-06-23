# Pi-ESP32-RCA Video Bridge

**Goal:** Stream video from Raspberry Pi 4B to ESP32 via GPIO, output to RCA composite.

## Architecture

- **Raspberry Pi 4B**: GPIO output driver sending RGB565 pixel data (16-bit/pixel)
- **ESP32**: GPIO input receiver, framebuffer, composite video output via RCA

## Pin Configuration

### GPIO Data Lines (16-bit RGB565)
- `R[4:0]` = Pi GPIO 27, 26, 25, 24, 23 → ESP32 GPIO 15, 14, 13, 12, 11
- `G[5:0]` = Pi GPIO 22, 21, 20, 19, 18, 17 → ESP32 GPIO 10, 9, 8, 7, 6, 5
- `B[4:0]` = Pi GPIO 16, 15, 14, 13, 12 → ESP32 GPIO 4, 3, 2, 1, 0

### Control Signals
- `VSYNC` = Pi GPIO 10 → ESP32 GPIO 35 (input only)
- `HSYNC` = Pi GPIO 9 → ESP32 GPIO 36 (input only)
- `PCLK` = Pi GPIO 8 → ESP32 GPIO 37 (input only)
- `GND` = Common ground

## Data Format

**Resolution:** 320×240  
**Color Format:** RGB565 (16 bits per pixel)  
**Frame Size:** 320 × 240 × 2 bytes = 153,600 bytes  
**Framebuffer Size:** ~156KB (fits in ESP32 RAM)  
**Data Rate:** ~30 FPS = 4.6 MB/sec (GPIO feasible)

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
