# Offline Audio Setup for Bluetooth A2DP

To play your own recorded voice through the ESP32 via Bluetooth A2DP, your audio files MUST be perfectly formatted. 
Bluetooth A2DP natively expects **44.1 kHz, 16-bit, Stereo PCM** audio.

If your audio is in the wrong format (like MP3, Mono, or 16kHz), the Bluetooth stream will play it distorted, too fast, or like static.

## How to prepare your audio files

We have provided a handy Python script `convert_wavs.py` that will automatically batch-convert your raw voice recordings into the exact format required by the ESP32.

### Step 1: Record your voice
Record yourself saying the 30 required words. You can use your phone's voice memo app. 
The files can be `.mp3`, `.m4a`, or raw `.wav`.
Name them exactly:
- `one`, `two`, `three` ... `nineteen`
- `twenty`, `thirty`, `forty`, `fifty`, `sixty`, `seventy`, `eighty`, `ninety`
- `hundred`, `thousand`
- `rupees`, `received`

### Step 2: Run the converter script
1. Place all your raw recordings into the `audio_tools/raw_recordings/` folder (run the script once to create this folder if it doesn't exist).
2. Ensure you have `ffmpeg` installed on your computer.
3. Open a terminal in the `audio_tools` folder.
4. Run: `python convert_wavs.py`

The script will instantly process all your files and place perfectly formatted `.wav` files directly into your `esp32/data/` folder!

### Step 3: Flash to ESP32
Open your Arduino IDE, make sure your ESP32 is connected, and go to **Tools > ESP32 LittleFS Data Upload**. This will permanently save your audio files into the ESP32's flash memory so it works completely offline.
