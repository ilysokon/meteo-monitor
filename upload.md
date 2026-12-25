# living room and outdoor
pio run -e combined -t upload

# living room 
pio run -e livingroom -t upload

# Check ESP32 serial output
pio device monitor -e combined -b 115200