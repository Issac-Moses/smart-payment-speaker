#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include <vector>
#include "BluetoothA2DPSource.h" // ESP32-A2DP library by pschatzmann
#include "config.h"

BluetoothA2DPSource a2dp_source;
File currentFile;
std::vector<String> audioQueue;
int queueIndex = 0;
bool isSequencePlaying = false;

// Custom callback to feed PCM data from LittleFS to A2DP
int32_t get_sound_data(Frame *data, int32_t len) {
    if (!isSequencePlaying || audioQueue.empty() || queueIndex >= audioQueue.size()) {
        // KEEP-ALIVE FIX: Send an inaudible, very low amplitude high-frequency signal
        // instead of pure digital zeros (0). Some Bluetooth speakers detect absolute 
        // 0 as "no audio" and enter sleep mode anyway. 
        // Amplitude of 2 out of 32767 is completely inaudible.
        static bool toggle = false;
        for (int i = 0; i < len; i++) {
            toggle = !toggle;
            int16_t noise = toggle ? 2 : -2;
            data[i].channel1 = noise;
            data[i].channel2 = noise;
        }
        return len;
    }

    // If file is not open, open it and skip WAV header
    if (!currentFile) {
        String path = "/" + audioQueue[queueIndex] + ".wav";
        currentFile = LittleFS.open(path.c_str(), "r");
        if (!currentFile) {
            Serial.printf("[AUDIO] File missing: %s\n", path.c_str());
            queueIndex++;
            return 0;
        }
        Serial.printf("[AUDIO] Playing: %s\n", path.c_str());
        currentFile.seek(44); // Skip standard 44-byte RIFF WAV header
    }

    // A2DP expects 44100Hz Stereo (len frames).
    // Our files are 22050Hz Mono to save space (1.3MB total fits in flash).
    // So we read len/2 mono samples, and output each sample twice to double frequency,
    // and write it to both left and right channels for stereo.
    
    int32_t samplesToRead = len / 2;
    if (samplesToRead > 1024) samplesToRead = 1024; // safety bound
    
    static int16_t monoBuffer[1024];
    size_t bytesRead = currentFile.read((uint8_t*)monoBuffer, samplesToRead * sizeof(int16_t));
    int32_t samplesRead = bytesRead / sizeof(int16_t);

    if (samplesRead == 0) {
        // End of file reached
        currentFile.close();
        queueIndex++; // Move to next word in sequence
        
        if (queueIndex >= audioQueue.size()) {
            isSequencePlaying = false; // Sequence finished
        }
        return 0;
    }

    // Software Amplifier (Boost Volume 4x)
    const float GAIN = 4.0;

    // Upsample and duplicate to stereo with Gain
    int outIdx = 0;
    for (int i = 0; i < samplesRead; i++) {
        int16_t originalSample = monoBuffer[i];
        
        // Apply gain and clamp to 16-bit limits to prevent distortion
        int32_t amplified = (int32_t)(originalSample * GAIN);
        if (amplified > 32767) amplified = 32767;
        if (amplified < -32768) amplified = -32768;
        
        int16_t finalSample = (int16_t)amplified;
        
        // Frame 1 (Left & Right)
        data[outIdx].channel1 = finalSample;
        data[outIdx].channel2 = finalSample;
        outIdx++;
        
        // Frame 2 (Left & Right) - duplicates to double the speed
        data[outIdx].channel1 = finalSample;
        data[outIdx].channel2 = finalSample;
        outIdx++;
    }

    // Return the number of A2DP FRAMES we generated
    return outIdx;
}

// ============================================================
//  AudioPlayer — Handles sequential WAV playback via Bluetooth
// ============================================================
class AudioPlayer {
public:
    AudioPlayer() {}

    bool begin() {
        if (!LittleFS.begin(true)) {
            Serial.println("[AUDIO] LittleFS Mount Failed!");
            return false;
        }
        Serial.println("[AUDIO] LittleFS Mounted.");

        // Start Bluetooth A2DP Source
        Serial.println("[AUDIO] Starting Bluetooth A2DP Source...");
        a2dp_source.set_auto_reconnect(true);
        a2dp_source.set_volume(AUDIO_VOLUME);
        a2dp_source.start(BT_SPEAKER_NAME, get_sound_data);
        return true;
    }

    void playSequence(const std::vector<String>& files) {
        if (files.empty()) return;
        
        audioQueue = files;
        queueIndex = 0;
        if (currentFile) currentFile.close();
        isSequencePlaying = true;
    }

    bool isPlaying() {
        return isSequencePlaying;
    }
    
    bool isConnected() {
        return a2dp_source.is_connected();
    }

    void loop() {
        // Keeps the ESP32 watchdog happy and handles internal BT state if needed
        // The actual audio feeding happens asynchronously in get_sound_data
    }
};
