SKETCH   := UNO_LCD1602_BIKE
FQBN     := arduino:avr:uno
PORT     := /dev/ttyUSB0
BAUD     := 9600

.PHONY: all build upload monitor clean

all: build

build:
	arduino-cli compile --fqbn $(FQBN) --output-dir build .

upload: build
	arduino-cli upload -p $(PORT) --fqbn $(FQBN) --input-dir build .

monitor:
	arduino-cli monitor -p $(PORT) --fqbn $(FQBN) -c baudrate=$(BAUD)

clean:
	rm -rf build
