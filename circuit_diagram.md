# Hardware Setup (Bluetooth Edition)

This version of the project is **100% Wireless**. 

## Required Components
1. **ESP32 DevKit V1** (ESP32-WROOM-32)
2. **ROCK LIGHT S208 Bluetooth Speaker**
3. **5V Power Supply** (Recommended: A dedicated 5V USB power brick connected to the ESP32's MicroUSB port).

## Wiring Diagram

```text
       ESP32 DevKit                  ROCK LIGHT S208 Speaker
     ┌──────────────┐              ┌─────────────────────────┐
     │              │              │                         │
     │              │     ~ ~ ~    │      Wireless           │
     │              ├─────────────→│   Bluetooth A2DP        │
     │              │     ~ ~ ~    │      Streaming          │
     │              │              │                         │
     └──────────────┘              └─────────────────────────┘
```

## Important Notes:
1. **No External Modules Required:** You no longer need the MAX98357A I2S amplifier, DFPlayer Mini, or SD Card module. The ESP32 handles reading the WAV files from its internal LittleFS flash memory and streams them directly over the air via Bluetooth A2DP.
2. **Speaker Name Match:** Ensure your speaker broadcasts its name exactly as `"ROCK LIGHT"`. If it has a different name, open `esp32/config.h` and update the `BT_SPEAKER_NAME` definition to perfectly match your speaker.
3. **Power:** Streaming Bluetooth and pinging WiFi simultaneously draws significant power. Ensure your ESP32 is plugged into a good quality USB wall charger, not just a weak computer USB port.
