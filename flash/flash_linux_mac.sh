#!/bin/sh
# usage: ./flash_linux_mac.sh /dev/ttyUSB0
PORT=${1:-/dev/ttyUSB0}
python3 -m pip install --quiet esptool
python3 -m esptool --chip esp32 --port "$PORT" --baud 460800 write_flash 0x0 "$(dirname "$0")/../firmware/CYD_Clock_FULL_0x0.bin"
