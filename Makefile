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
	@echo "GPIO Pin Configuration"
	@echo ""
	@echo "Data Lines (16 bits RGB565):"
	@echo "  R4-R0: GPIO 27, 26, 25, 24, 23"
	@echo "  G5-G0: GPIO 22, 21, 20, 19, 18, 17"
	@echo "  B4-B0: GPIO 16, 15, 14, 13, 12"
	@echo ""
	@echo "Control Lines:"
	@echo "  PCLK:  GPIO 8  (Pixel Clock)"
	@echo "  HSYNC: GPIO 9  (Horizontal Sync)"
	@echo "  VSYNC: GPIO 10 (Vertical Sync)"
	@echo "  GND:   Common ground"
	@echo ""
	@echo "Total: 20 GPIO pins required"
