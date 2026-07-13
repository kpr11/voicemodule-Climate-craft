ClimateVoice V1 - Relay Test Firmware

Purpose:
- This is the first easy working firmware for ClimateCraft recliner control.
- It does not include voice yet.
- It lets you test UP / DOWN / STOP relay logic safely before adding speech recognition.

How to use:
1. Extract this folder to C:\ClimateCraft\ClimateVoice_V1
2. Open ESP-IDF terminal in that folder.
3. Run:
   idf.py set-target esp32s3
   idf.py build
   idf.py -p COM7 flash monitor
4. In monitor, type:
   UP
   DOWN
   STOP

Relay GPIOs:
- UP relay: GPIO16
- DOWN relay: GPIO17
Change these in main/relay.c if needed.

Important:
- Do not connect 29V motor directly to ESP32.
- ESP32 GPIO only controls relay/module input.
