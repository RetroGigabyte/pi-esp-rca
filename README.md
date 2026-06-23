# Pi-ESP32-RCA Video Bridge

**Goal:** Stream video from Raspberry Pi 4B to ESP32 via USB serial, output to RCA composite.

Perfect for displaying Netflix, local video, or any Pi video output on a vintage CRT!

## Architecture

```
Netflix (or any video) on Pi Chromium
        ↓
Pi framebuffer (/dev/fb0)
        ↓
Python captures + quantizes to 16 NTSC colors
        ↓
USB Serial (2 Mbps)
        ↓
ESP32 receives indexed frames
        ↓
RCA Composite output to CRT TV
```

## Hardware

- **Raspberry Pi 4B** (any OS with framebuffer access)
- **ESP32-DevKit-V1** (or compatible)
- **USB Cable** (Pi to ESP32)
- **RCA Composite Cable** (to TV)
- **Optional:** USB power for ESP32 (separate from Pi)

## Data Format

**Resolution:** 320×240  
**Color Format:** 4-bit indexed (16 NTSC colors)  
**Frame Size:** 320 × 240 = 76,800 bytes  
**Framebuffer Size:** ~77KB (comfortable fit in ESP32)  
**Data Rate @ 15 FPS:** ~1.15 Mbps  
**Baud Rate:** 2,000,000 bps (2 Mbps)  
**Latency:** ~100ms (acceptable for video)

## Quick Start

### 1. ESP32 Setup
```bash
# Upload esp32_serial.ino to ESP32 via Arduino IDE
# Select: Board = ESP32 Dev Module, Port = /dev/tty.usbserial-*
# Flash and verify serial output
```

### 2. Raspberry Pi Setup
```bash
# Install dependencies
sudo apt-get install python3-pil python3-numpy python3-serial

# Make script executable
chmod +x pi_framebuffer.py

# Run with Netflix or any fullscreen video
# First, start fullscreen video on Pi display
python3 pi_framebuffer.py /dev/ttyACM0

# For USB adapter, try:
python3 pi_framebuffer.py /dev/ttyUSB0
```

### 3. Watch on CRT
- Connect RCA cable from ESP32 to TV composite input
- Power ESP32 separately (USB or power supply)
- Open Netflix in Chromium on Pi
- Run pi_framebuffer.py
- Enjoy retro Netflix!

## Serial Protocol

**Frame format:**
```
[0xAA] [320×240 indexed bytes]
 ↑     ↑
 |     └─ One byte per pixel (4-bit color index 0-15)
 └─ Frame start marker
```

**Connection:**
- Pi USB → ESP32 USB (serial at 2,000,000 baud)
- Pi GND ← → ESP32 GND (common reference)

## Files

- `esp32_serial.ino` - ESP32 firmware (USB serial receiver + RCA output)
- `pi_framebuffer.py` - Raspberry Pi framebuffer capture + quantization
- `protocol.md` - Detailed serial protocol specification
- `HARDWARE.md` - Physical setup and wiring

## Status

- [x] Serial protocol design
- [x] ESP32 serial receiver
- [x] Pi framebuffer capture
- [x] Color quantization (16 NTSC)
- [ ] CompositeGraphics RCA integration
- [ ] End-to-end testing
