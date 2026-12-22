# Third-party software and references

The repository's original files are provided under the MIT license. It uses upstream software at build time:

- [ESPHome](https://github.com/esphome/esphome/blob/dev/LICENSE) licenses its C/C++ runtime under GPLv3 and the Python code and other files under MIT.
- [ESP-IDF and its bundled components](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/COPYRIGHT.html) carry their respective upstream terms.

This repository does not redistribute upstream firmware, vendor binaries, or generated images. When redistributing a compiled image, check the terms for its actual linked components, preserve notices, and provide corresponding source as required by GPLv3.

Hardware pinout references: [ESPHome BASIC R4](https://devices.esphome.io/devices/sonoff-basic-r4-v10/), [ESPHome S60TPF](https://devices.esphome.io/devices/sonoff-s60tpf/), and [Firmware Liberator device documentation](https://github.com/adamsthws/firmware-liberator). Firmware Liberator was used for the original bench devices and is maintained separately.
