.PHONY: help upload-esp32 test-pi clean

help:
	@echo "Pi-ESP32-RCA Build Commands"
	@echo ""
	@echo "make upload-esp32   - Upload ESP32 firmware (requires PlatformIO)"
	@echo "make test-pi        - Test Pi GPIO sender (requires RPi.GPIO)"
	@echo "make clean          - Clean build artifacts"

upload-esp32:
	@echo "Uploading ESP32 firmware..."
	@echo "Method 1: Using Arduino IDE"
	@echo "  1. Open Arduino IDE"
	@echo "  2. File > Open > esp32_receiver.ino"
	@echo "  3. Select Board: ESP32-DevKit-V1 or similar"
	@echo "  4. Select Port: /dev/tty.usbserial-*"
	@echo "  5. Sketch > Upload"
	@echo ""
	@echo "Method 2: Using PlatformIO"
	@echo "  pio run -t upload"

test-pi:
	@echo "Testing Pi GPIO sender (requires root on Raspberry Pi)"
	@echo "Usage: sudo python3 pi_sender.py [pattern] [count]"
	@echo "  sudo python3 pi_sender.py gradient 30"
	@echo "  sudo python3 pi_sender.py bars 10"

clean:
	@echo "Cleaning build artifacts..."
	find . -name "*.o" -delete
	find . -name "*.pyc" -delete
	find . -name "__pycache__" -type d -delete
	echo "Clean complete"

.PHONY: pins
pins:
	@echo "GPIO Pin Configuration (Indexed Color Mode)"
	@echo ""
	@echo "Color Index (5 bits):"
	@echo "  COLOR[0-4]: GPIO 23, 24, 25, 26, 27"
	@echo ""
	@echo "Sync/Clock Signals:"
	@echo "  PCLK:  GPIO 8  (Pixel Clock - rising edge latches)"
	@echo "  HSYNC: GPIO 9  (Horizontal Sync - high = active line)"
	@echo "  VSYNC: GPIO 10 (Vertical Sync - high = active frame)"
	@echo "  GND:   Common ground"
	@echo ""
	@echo "Total: 8 GPIO pins required (vs 20 for RGB565)"
	@echo "Frame size: 76.8 KB/frame (vs 153.6 KB for RGB565)"
