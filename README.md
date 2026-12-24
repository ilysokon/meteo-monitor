# Meteo monitor — Guition JC3248W535

Arduino / PlatformIO firmware for the ESP32-S3 N16R8, AXS15231B QSPI LCD. Uses Arduino_GFX canvas directly (no LVGL needed). Full frame flush on updates. Hardware reference: https://github.com/moononournation/Arduino_GFX/blob/master/examples/PDQgraphicstest/Arduino_GFX_dev_device.h

## Quick start
1. Extract the ZIP. Open the meteo-monitor folder (containing platformio.ini) in VS Code with PlatformIO IDE installed.
2. Connect the board using a USB data cable. Back up factory firmware before first upload if desired.
3. In PlatformIO Project Tasks > livingroom > General, click Build then Upload. Or use the PlatformIO terminal:
   ```sh
   pio run -e livingroom
   pio device list
   pio run -e livingroom -t upload
   pio device monitor -e livingroom
   ```
4. Demo mode is enabled by default; no network needed. Select another environment (bedroom, babyroom, outdoor, combined) for a different screen.
5. If USB upload fails, hold BOOT while reconnecting USB, then retry. If necessary set upload_port to your actual /dev/cu.usbmodem... port in platformio.ini. Close the serial monitor before uploading.

## Live MQTT
Copy include/secrets.example.h to include/secrets.h, edit credentials and set DEMO_MODE=false in include/config.h. Use an MQTT broker reachable over Wi-Fi. Port 1883 is unencrypted; use only on a trusted isolated network. TLS is not implemented. Publish full JSON snapshots with retain enabled, QoS 1. Topic names are in src/measurements.cpp. The combined build subscribes to both livingroom and outdoor. Kafka-to-MQTT gateway is external to this firmware.

Example living room payload:
```json
{"temperature":19.8,"humidity":57,"pressure":775.9,"co2":2665,"noise":60,"airQuality":"Poor"}
```
Outdoor: {"temperature":0.5,"humidity":78,"pm25":76,"airQuality":"Moderate"}
Units: Celsius, percent, mmHg, ppm, dB. PM2.5 scale unspecified. Missing values display --. Bedroom title is English because built-in font is ASCII. STALE is based on receipt time, not source timestamp; retained old data can appear fresh. CO2 colors are configurable UI thresholds. No touchscreen navigation; combined is a separate build environment. The firmware is not compiled or hardware-tested here. Verify library version and board revision if build or display initialization fails.
