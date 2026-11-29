#!/usr/bin/env bash
# Merge a PlatformIO ESP32 build into one image you can flash at address 0x0:
#   tools/merge_esp32.sh firmware/esp32-hub esp32dev dist/sentinel-hub.bin
#   esptool.py write_flash 0x0 dist/sentinel-hub.bin
set -euo pipefail
proj=$1; env=$2; out=$3
build="$proj/.pio/build/$env"
boot_app0=$(ls ~/.platformio/packages/framework-arduinoespressif32*/tools/partitions/boot_app0.bin | head -n1)
mkdir -p "$(dirname "$out")"
python3 -m esptool --chip esp32 merge_bin -o "$out" \
    0x1000 "$build/bootloader.bin" 0x8000 "$build/partitions.bin" \
    0xe000 "$boot_app0" 0x10000 "$build/firmware.bin"
echo "wrote $out"
