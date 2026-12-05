# Smart Payment Announcement Speaker (Bluetooth Edition)

![Dashboard](docs/screenshot.png)

> Live dashboard — Tamil UI, reading real transactions from Supabase.

## Project Description

A completely wireless, robust smart speaker system that reads BharatPe app notifications, sends them to Supabase, displays them on a beautiful web dashboard, and streams the spoken amount over **Bluetooth A2DP** from an ESP32 to a ROCK LIGHT Bluetooth speaker.

## Features

- **100% Wireless:** No physical connection needed to the speaker.
- **Bluetooth A2DP Streaming:** High-quality audio transmission directly from ESP32 to the Bluetooth speaker.
- **Automated Interception:** Uses MacroDroid to capture BharatPe notifications automatically.
- **Cloud Database:** Supabase PostgreSQL backend for robust transaction logging.
- **Real-Time Web Dashboard:** A responsive HTML/JS dashboard hosted on Netlify.
- **Duplicate Guard:** Remembers last announcements in ESP32 NVRAM to avoid double-speaking.
- **Seamless Coexistence:** Automatically pauses WiFi polling while speaking over Bluetooth.

## Architecture

```
 BharatPe App
      │  payment notification
      ▼
 Android (MacroDroid)
      │  HTTP POST  /rest/v1/transactions
      ▼
 Supabase (Postgres + REST)
      │  polled every few seconds
      ▼
 ESP32 DevKit V1 ── Bluetooth A2DP ──▶ ROCK LIGHT S208 Speaker
      │
      └──▶ Web dashboard (frontend/) reads the same rows
```

One detail worth knowing: the ESP32 has a single antenna shared by WiFi and
Bluetooth, so polling is paused while audio plays and resumes afterwards. Last
announced transactions are kept in NVRAM so a reboot does not re-speak them.

## Folder Structure



- `/frontend`: Web dashboard (HTML/CSS/JS).
- `/supabase`: SQL schema for the database.
- `/macrodroid`: Android automation setup.
- `/esp32`: Arduino code for the ESP32.
- `/audio_tools`: Scripts for Bluetooth A2DP audio formatting.

## Tech Stack

- **Hardware:** ESP32 DevKit V1, ROCK LIGHT S208 Bluetooth Speaker
- **Firmware:** Arduino (C++)
- **Backend:** Supabase (PostgreSQL, REST API)
- **Frontend:** HTML5, CSS3, JavaScript (Vanilla)
- **Automation:** MacroDroid (Android)

## Installation

### 1. Database Setup
1. Create an account on [Supabase.com](https://supabase.com/).
2. Execute the contents of `supabase/schema.sql` in the SQL Editor.
3. Note your **Project URL** and **anon public key**.

### 2. Frontend Dashboard Setup
1. Edit `frontend/app.js` and replace `YOUR_SUPABASE_URL` and `YOUR_SUPABASE_ANON_KEY`.
2. Host the `frontend` folder using [Netlify Drop](https://app.netlify.com/drop).

### 3. Audio File Setup
1. Record numbers and words as per `audio_tools/README.md`.
2. Run `python convert_wavs.py` to format them into 44.1kHz, 16-bit, Stereo PCM WAV.
3. Transfer them to `esp32/data/`.

### 4. ESP32 Code Setup
1. Open `esp32/esp32_payment_speaker.ino` in Arduino IDE.
2. Install libraries: `ESP32-A2DP` and `ArduinoJson`.
3. Update `esp32/config.h` with your credentials.
4. Upload `data` folder using ESP32 LittleFS Data Upload.
5. Upload the `.ino` sketch.

## Configuration & Environment Variables

Make sure to configure the `esp32/config.h` file:

```cpp
#define WIFI_SSID "Your_SSID"
#define WIFI_PASSWORD "Your_PASSWORD"
#define SUPABASE_URL "https://your-project.supabase.co"
#define SUPABASE_KEY "your-anon-key"
#define BT_SPEAKER_NAME "ROCK LIGHT"
```

## Running Locally

To run the web dashboard locally, use any basic HTTP server:
```bash
python -m http.server 8000
```
Then navigate to `http://localhost:8000/frontend/` in your browser.

## API Documentation

Transactions are added to Supabase via REST POST to `/rest/v1/transactions`.
Ensure your headers include `apikey` and `Authorization: Bearer [apikey]`.

## Security Notes
- Keep your Supabase anon key safe.
- Configure Row Level Security (RLS) on your Supabase tables to prevent unauthorized inserts.

## Performance Notes
- The ESP32 handles WiFi and Bluetooth via a single antenna; polling is paused during audio playback to prevent stutter.
- Use a dedicated 5V power supply to maintain stable Bluetooth connections.

## Contributing
Please read [CONTRIBUTING.md](CONTRIBUTING.md) for details on our code of conduct, and the process for submitting pull requests.

## License
This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## Author
Issac Moses

## Contact Information
GitHub: [@Issac-Moses](https://github.com/Issac-Moses)
