# Hardware Setup Guide

## Components Required

- **Raspberry Pi 4B** (or Pi Zero/Pi 5 with GPIO)
- **ESP32-DevKit-V1** (or compatible)
- **RCA Composite Cable** (or HDMI-to-composite converter)
- **Jumper wires** (20× female-to-female or male-to-male with adapters)
- **Breadboard** (or GPIO header connectors)
- **USB cables** (for Pi and ESP32 power/serial)
- **100 nF capacitors** (optional: for noise filtering, 1 per GPIO line)

## Pin Wiring Guide

### Color Data Lines (16 GPIO pins)

| Signal | Pi GPIO | ESP32 GPIO | Wire Color |
|--------|---------|------------|-----------|
| R4     | 27      | 15         | Red       |
| R3     | 26      | 14         | Red       |
| R2     | 25      | 13         | Red       |
| R1     | 24      | 12         | Red       |
| R0     | 23      | 11         | Red       |
| G5     | 22      | 10         | Green     |
| G4     | 21      | 9          | Green     |
| G3     | 20      | 8          | Green     |
| G2     | 19      | 7          | Green     |
| G1     | 18      | 6          | Green     |
| G0     | 17      | 5          | Green     |
| B4     | 16      | 4          | Blue      |
| B3     | 15      | 3          | Blue      |
| B2     | 14      | 2          | Blue      |
| B1     | 13      | 1          | Blue      |
| B0     | 12      | 0          | Blue      |

### Control Signals (3 GPIO pins + GND)

| Signal | Pi GPIO | ESP32 GPIO | Wire Color |
|--------|---------|------------|-----------|
| PCLK   | 8       | 37         | Yellow    |
| HSYNC  | 9       | 36         | Orange    |
| VSYNC  | 10      | 35         | Purple    |
| GND    | GND     | GND        | Black     |

## Physical Layout

### Raspberry Pi 4B GPIO Header

```
     +-----+
  3V3| ●   |5V
 SDA |●    |5V
 SCL |●    |GND
GPIO4|●    |GPIO14
 GND |●    |GPIO15
GPIO17●    |GPIO18
GPIO27●    |GND
GPIO22●    |GPIO23
 3V3 |●    |GPIO24
GPIO10●    |GPIO25
GPIO9 ●    |GPIO26
GPIO11●    |GPIO27
GPIO8 ●    |GND
GPIO7 ●    |GPIO28
GPIO5 ●    |GPIO29
GND   |●   |GPIO30
GPIO6 ●    |GPIO31
GPIO12●    |GND
GPIO13●    |GPIO19
GPIO19●    |GPIO16
GPIO20●    |GPIO26
GPIO21●    |GPIO12
GPIO5 ●    |GND
GPIO6 ●    |GPIO13
GPIO12●    |GPIO19
GPIO13●    |GPIO16
GPIO26●    |GPIO20
GND   |●   |GPIO21
     +-----+
```

**Note:** Most GPIO pins are on rows marked with ● on the left side of the header.

### Wiring Steps

1. **Power connections:**
   - Connect Pi 3.3V to both Pi and ESP32 (optional shared supply)
   - Connect Pi GND to ESP32 GND (CRITICAL for data integrity)
   - Ensure both boards have independent USB power supplies

2. **Data lines (16 wires):**
   - Pi GPIO 27→23 (Red) → ESP32 GPIO 15→11
   - Pi GPIO 22→17 (Green) → ESP32 GPIO 10→5
   - Pi GPIO 16→12 (Blue) → ESP32 GPIO 4→0

3. **Control signals (3 wires):**
   - Pi GPIO 8 (PCLK) → ESP32 GPIO 37
   - Pi GPIO 9 (HSYNC) → ESP32 GPIO 36
   - Pi GPIO 10 (VSYNC) → ESP32 GPIO 35

4. **Ground (1 wire, or multiple):**
   - Pi GND → ESP32 GND (use multiple connections for low impedance)

## Voltage Considerations

| Device      | GPIO Voltage | Safe to Connect? |
|-------------|--------------|------------------|
| Raspberry Pi| 3.3V         | Yes              |
| ESP32       | 3.3V         | Yes              |
| 5V Arduino  | 5V           | **NO** - will damage ESP32 |

Both Pi and ESP32 use 3.3V GPIO, so no level shifters needed. However, Pi outputs can source ~16 mA and ESP32 inputs are 5V tolerant, so connection is safe.

## Testing the Hardware

### Visual Inspection
```
- All 20 data/control lines connected
- No loose wires or crossed connections
- GND connections secure (low resistance path)
```

### Multimeter Check
```
Measure Pi 3.3V output: 3.3V ± 0.1V ✓
Measure ESP32 voltage: 3.3V ± 0.1V ✓
Measure Pi GPIO to GND with no signals:
  - Should read ~0.1V ✓
```

### First Power-Up
```
1. Connect Pi power (USB-C)
2. Connect ESP32 power (USB-C or 5V pin)
3. Open two terminal windows

Terminal 1 (Pi):
  $ sudo python3 pi_sender.py bars 1

Terminal 2 (ESP32 serial):
  $ screen /dev/ttyUSB0 115200
  Watch for "GPIO receivers configured"
  Then should see pixel counts increasing
```

## Noise Mitigation

### Optional: Add Bypass Capacitors

If you see data corruption or missed pixels, add 100 nF capacitors:

```
                     ___
Pi GPIO pin ---------|___|------ ESP32 GPIO pin
                   100 nF
                      |
                     GND
```

Place capacitor as close to ESP32 GPIO pin as possible. This filters high-frequency noise that could cause bit errors.

### Cable Management

- Keep GPIO wires short (< 12 inches preferred)
- Twist pairs or use ribbon cable for run length
- Avoid running near high-current paths (power supply)
- Use ground plane if on PCB (future versions)

## Future Hardware Improvements

1. **Dedicated PCB:** Route 20 GPIO lines on compact board
2. **Level shifters:** For longer cable runs (future 5V expansion)
3. **Differential signaling:** LVDS for noise immunity
4. **HDMI capture:** Use actual HDMI input instead of GPIO workaround
5. **DMA acceleration:** Add GPIO-to-RAM transfer controller

## Troubleshooting

**Symptom:** ESP32 shows no pixel counts increasing

**Check:**
- [ ] Is Pi GPIO sender running? (check Terminal 1 output)
- [ ] Are all 20 wires connected? (count wires on both boards)
- [ ] Is common GND connected? (critical for signal reference)
- [ ] Are HSYNC/VSYNC toggling? (use logic analyzer if available)

**Symptom:** Pixels received but with bit errors (color noise)

**Check:**
- [ ] Add bypass capacitors to noisy GPIO lines
- [ ] Reduce clock frequency in pi_sender.py (change PIXEL_CLOCK_US)
- [ ] Measure signal integrity with scope if available
- [ ] Shorten GPIO wire runs if possible

**Symptom:** RCA output shows garbage or no video

**Check:**
- [ ] Has CompositeGraphics library been integrated in ESP32 code?
- [ ] Is framebuffer data being transferred to graphics output?
- [ ] Try test pattern generator first (see esp32_receiver.ino)
- [ ] Check RCA cable and TV input source
