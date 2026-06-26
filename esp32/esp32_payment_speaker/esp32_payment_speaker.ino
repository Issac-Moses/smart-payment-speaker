// ==============================================================================
//  Smart Payment Announcement Speaker (Bluetooth A2DP Edition)
//  Board: ESP32 Dev Module
//  Role: BLUETOOTH ONLY - Receives payment amount via UART
// ==============================================================================

#include <Arduino.h>
#include "config.h"
#include "audio_player.h"
#include "number_to_words.h"

AudioPlayer audioPlayer;

// Hardware Serial 2 for receiving from ESP8266
// Connect ESP8266 D7 -> ESP32 GPIO16
#define RX_PIN 16
#define TX_PIN 17

unsigned long lastLedBlink = 0;
bool ledState = false;
unsigned long lastConnectionCheck = 0;

void setup() {
    Serial.begin(115200);
    
    // Initialize UART to talk with ESP8266
    Serial2.begin(9600, SERIAL_8N1, RX_PIN, TX_PIN);
    
    delay(1000);
    Serial.println("\n\n===============================");
    Serial.println("  Smart Speaker Boot (BT ONLY)");
    Serial.println("===============================");

    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);

    // 1. Init Audio (LittleFS & Bluetooth A2DP)
    // No WiFi init at all!
    if (!audioPlayer.begin()) {
        Serial.println("[ERROR] Audio/Bluetooth init failed. Restarting ESP in 3 seconds...");
        delay(3000);
        ESP.restart();
    }

    Serial.println("[SYSTEM] BT Audio Engine Started.");
    Serial.println("[SYSTEM] Listening for UART commands from ESP8266...");
}

void loop() {
    audioPlayer.loop();
    unsigned long currentMillis = millis();

    // LED status indication
    if (audioPlayer.isPlaying()) {
        if (currentMillis - lastLedBlink > 200) { 
            lastLedBlink = currentMillis;
            ledState = !ledState;
            digitalWrite(LED_PIN, ledState);
        }
    } else {
        if (audioPlayer.isConnected()) {
            digitalWrite(LED_PIN, HIGH); // Solid ON when connected and ready
        } else {
            // Slow blink when searching for speaker
            if (currentMillis - lastLedBlink > 1000) { 
                lastLedBlink = currentMillis;
                ledState = !ledState;
                digitalWrite(LED_PIN, ledState);
            }
        }
    }

    // Read commands from ESP8266
    if (Serial2.available()) {
        String msg = Serial2.readStringUntil('\n');
        msg.trim();
        
        if (msg.length() > 0) {
            Serial.printf("[UART] Received: '%s'\n", msg.c_str());
            
            if (msg.startsWith("PAY:")) {
                String amountStr = msg.substring(4);
                int amount = amountStr.toInt();
                
                if (amount > 0) {
                    Serial.printf("--> Triggering Audio for Rs. %d\n", amount);
                    
                    if (audioPlayer.isConnected()) {
                        std::vector<String> seq = amountToWordSequence(amount);
                        if (!seq.empty()) {
                            audioPlayer.playSequence(seq);
                            
                            // Wait for audio to finish playing
                            while (audioPlayer.isPlaying()) {
                                audioPlayer.loop();
                                delay(10);
                            }
                        }
                    } else {
                        Serial.println("[WARN] Cannot play, Bluetooth speaker not connected.");
                    }
                }
            }
        }
    }
}
